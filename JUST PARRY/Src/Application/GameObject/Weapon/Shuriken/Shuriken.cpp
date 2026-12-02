#include "Shuriken.h"
#include"../../../Scene/SceneManager.h"
#include"../../Chara/Player/Player.h"
#include"../../Chara/Enemy/EnemyBase.h"
#include"../../../Common/GameColor.h"

void Shuriken::Init()
{
	// 調整値をJSONで上書きする。ファイルが無ければ既定値のまま動く
	ParamIO::Load(m_p, "Shuriken");

	m_pDebugWire = std::make_unique<KdDebugWireFrame>();
	m_model = KdAssets::Instance().m_modeldatas.GetData("Asset/Models/Weapon/Shuriken/Shuriken.gltf");

	m_life = m_p.lifespan;   // 残りフレームを設定値から初期化

	//トレイルポリゴン初期化
	m_tPoly = std::make_shared<KdTrailPolygon>();
	m_tPoly->SetMaterial("Asset/Textures/Trail/TrailBullet.png");
	//トレイルポリゴンをビルボード（面をカメラに向ける）化
	m_tPoly->SetPattern(KdTrailPolygon::Trail_Pattern::eBillboard);
}

void Shuriken::Update()
{
	// 操作説明を読ませている間は止まる。
	if (SceneManager::Instance().IsReadPause()) { return; }

	if (m_life > 0)
	{
		m_life--;
	}
	else
	{
		Destroy();
		return;
	}
	m_pos += m_dir * kSpeed;
	m_angle += m_p.rotSpeed;

	Math::Matrix rotateYMat = Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(m_angle));
	Math::Matrix baseMat = Math::Matrix::CreateWorld(m_pos, m_dir, Math::Vector3::Up);
	m_mWorld = rotateYMat* baseMat;

	Math::Matrix mTrail = Math::Matrix::Identity;

	mTrail.Right({0.2f,0,0});
	mTrail.Translation(m_pos);

	m_tPoly->AddPoint(mTrail);
}

// 弾き返す方向を決める
// 本人が既に居ない(先に倒された等)場合だけ、単純な反転に戻す
Math::Vector3 Shuriken::CalcReflectDir(const Math::Vector3& backDir) const
{
	std::shared_ptr<KdGameObject> spThrower = m_wpThrower.lock();
	if (!spThrower) { return backDir; }

	if (std::shared_ptr<EnemyBase> spEnemy = std::dynamic_pointer_cast<EnemyBase>(spThrower);
		spEnemy && spEnemy->IsDefeated()) { return backDir; }

	//胴の高さを狙う
	Math::Vector3 to = spThrower->GetPos() + Math::Vector3(0.0f, 0.9f, 0.0f) - m_pos;
	const float distSqr = to.LengthSquared();
	if (distSqr < 0.0001f) { return backDir; }

	to /= sqrtf(distSqr);
	return to;
}

void Shuriken::PostUpdate()
{
	//球判定用の変数を用意
	KdCollider::SphereInfo sphere;
	//球の中心座標
	sphere.m_sphere.Center = m_pos;
	//球の半径を設定
	sphere.m_sphere.Radius = 0.2f;
	//当たり判定をしたいタイプを設定
	sphere.m_type = KdCollider::TypeDamage;
	//デバック
	if (SceneManager::Instance().IsDebugDraw(DebugDraw::Weapon))
	{
		m_pDebugWire->AddDebugSphere(sphere.m_sphere.Center, sphere.m_sphere.Radius);
	}

	for (auto& obj : SceneManager::Instance().GetObjList())
	{
		if (m_owner == Owner::Enemy)
		{
			std::shared_ptr<Player> spPlayer=std::dynamic_pointer_cast<Player>(obj);
			if (!spPlayer)continue;
			std::list<KdCollider::CollisionResult>results;
			if (!spPlayer->Intersects(sphere, &results))continue;

			if (spPlayer->IsParrying())
			{
				m_dir = CalcReflectDir(-m_dir);
				m_owner = Owner::Player;
				spPlayer->OnParrySuccess(m_pos);
			}
			else
			{
				spPlayer->OnHit();
				Destroy();
			}
			return;
		}
		else if(m_owner==Owner::Player)
		{
			std::shared_ptr<EnemyBase> spEnemy = std::dynamic_pointer_cast<EnemyBase>(obj);
			if (!spEnemy)continue;
			if (!spEnemy->IsAwake())continue;      // 姿を見せていない敵には当たらない
			std::list<KdCollider::CollisionResult>results;
			if (spEnemy->Intersects(sphere, &results))
			{
				spEnemy->OnDefeated(m_pos - m_dir * 2);
				Destroy();
				return;
			}
		}
	}
}

void Shuriken::DrawLit()
{
	KdShaderManager::Instance().m_StandardShader.DrawModel(*m_model, m_mWorld);
}

void Shuriken::DrawBright()
{
	const Math::Color color = (m_owner == Owner::Enemy) ? EnemyAttackColor : ParriedColor;

	KdShaderManager::Instance().m_StandardShader.DrawModel(*m_model, m_mWorld, color);

	KdShaderManager::Instance().m_StandardShader.DrawPolygon(*m_tPoly, Math::Matrix::Identity, color);
}

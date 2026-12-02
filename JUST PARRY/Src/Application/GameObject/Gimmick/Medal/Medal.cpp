#include "Medal.h"
#include"../../../Scene/SceneManager.h"
#include"../../../Common/GameSound.h"

void Medal::Init()
{
	// 調整値をJSONで上書きする。ファイルが無ければ既定値のまま動く
	ParamIO::Load(m_p, "Medal");

	m_pDebugWire = std::make_unique<KdDebugWireFrame>();
	m_model = KdAssets::Instance().m_modeldatas.GetData("Asset/Models/Item/Medal/Medal.gltf");

	// エディタのクリック選択用。
	m_pCollider = std::make_unique<KdCollider>();
	m_pCollider->RegisterCollisionShape("MedalPick", Math::Vector3::Zero, 0.6f, KdCollider::TypeDebug);

	if (SceneManager::Instance().IsMedalTaken(m_pos))
	{
		Destroy();
	}

	m_mWorld = Math::Matrix::CreateTranslation(m_pos);
}

void Medal::Update()
{
	if (SceneManager::Instance().IsEditMode())
	{
		m_mWorld = Math::Matrix::CreateTranslation(m_pos);
		m_pDebugWire->AddDebugSphere(m_pos, m_p.pickRadius, kGreenColor);
		return;
	}

	m_angle += m_p.spinSpeed;
	m_time += 1.0f;

	// 上下にゆっくり揺らす。
	const float wave = sinf(m_time / m_p.bobCycle * 2.0f * DirectX::XM_PI);
	Math::Vector3 drawPos = m_pos;
	drawPos.y += wave * m_p.bobHeight;

	m_mWorld = Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(m_angle))
		* Math::Matrix::CreateTranslation(drawPos);

	if (SceneManager::Instance().IsDebugDraw(DebugDraw::Gimmick))
	{
		m_pDebugWire->AddDebugSphere(m_pos, m_p.pickRadius, kGreenColor);
	}

	// ---- 取得 ----
	std::shared_ptr<KdGameObject> spTarget = m_wpTarget.lock();
	if (!spTarget) { return; }

	// プレイヤーの当たり判定(全身を覆うボックス)に球をぶつける。
	KdCollider::SphereInfo sphere;
	sphere.m_sphere.Center = m_pos;
	sphere.m_sphere.Radius = m_p.pickRadius;
	sphere.m_type = KdCollider::TypeDamage;

	std::list<KdCollider::CollisionResult> results;
	if (!spTarget->Intersects(sphere, &results)) { return; }

	// 取った記録はシーンが持つ。死んで作り直されても残る
	SceneManager::Instance().TakeMedal(m_pos);

	PlayGetEffect();
	if (std::shared_ptr<KdSoundInstance> se = KdAudioManager::Instance().Play(GameSound::Medal))
	{
		se->SetVolume(GameSound::VolMedal);
	}

	Destroy();
}

void Medal::DrawLit()
{
	if (!m_model) { return; }
	KdShaderManager::Instance().m_StandardShader.DrawModel(*m_model, m_mWorld);
}

void Medal::PlayGetEffect()const
{
	KdEffekseerManager::GetInstance().Play(
		"Medal.efk",
		m_pos,   // 再生位置
		m_p.getEffectSize,
		m_p.getEffectSpeed,
		false               // ループ
	);
}

#include "EnemyBase.h"
#include"../Player/Player.h"
#include"../../../Scene/SceneManager.h"
#include"../../../Common/GameSound.h"

void EnemyBase::Init()
{
	/* 既定では何もしない */
}

void EnemyBase::Update()
{
	/* 既定では何もしない */
}

void EnemyBase::PostUpdate()
{
	/* 既定では何もしない */
}

void EnemyBase::DrawLit()
{
	// 眠っている間かつエディターモード中じゃない時は姿を見せない。
	if (!m_awake && !m_descending && !SceneManager::Instance().IsEditMode()) { return; }

	KdShaderManager::Instance().m_StandardShader.DrawModel(m_modelWork, m_mWorld);
}

// 眠っている間だけ呼ばれる。スポナーに起こされていれば遅延を数え、尽きたら起きる
void EnemyBase::UpdateSpawnWait()
{
	m_animator.AdvanceTime(m_modelWork.WorkNodes(), 1.0f);
	if (m_awake) { return; }

	// 空中に現れた後は、着地するまで落とす
	if (m_descending) { UpdateDescend(); return; }

	if (!m_triggered) { return; }   // まだエリアに入られていない

	if (m_delayTimer > 0)
	{
		m_delayTimer--;
		return;
	}
	// 降下。まだ起きていない
	m_descending = true;
	m_landY = m_pos.y;
	m_pos.y += m_ep.spawnDropHeight;
	m_dropVel = 0.0f;
	OnDescendStart();
	UpdateWorldMatrix();

	//スポーン演出を再生する。
	KdEffekseerManager::GetInstance().Play(
		"spawn.efk",
		m_pos,
		m_ep.spawnEffectSize,             // サイズ
		3.0f,                          // 再生速度
		false                          // ループしない（一発もの）
	);

	if (std::shared_ptr<KdSoundInstance3D> se = KdAudioManager::Instance().Play3D(GameSound::Summon, m_pos))
	{
		se->SetVolume(GameSound::VolSummon);
	}
}

// 空中に現れてから着地するまで。
void EnemyBase::UpdateDescend()
{
	m_dropVel += m_ep.spawnDropGravity;
	m_pos.y -= m_dropVel;

	// 配置された高さまで落ちたら着地。行き過ぎた分は切り捨てて合わせる
	if (m_pos.y <= m_landY)
	{
		m_pos.y = m_landY;
		m_descending = false;
		m_dropVel = 0.0f;

		m_awake = true;
		SetBodyColliderEnable(true);   // 降りきってから判定を有効にする
		OnDescendEnd();

		// 着地の土煙。足元(m_pos は接地した位置)で出す
		KdEffekseerManager::GetInstance().Play(
			"land.efk",
			m_pos,
			m_ep.landEffectSize,
			m_ep.landEffectSpeed,
			false);
	}

	UpdateWorldMatrix();
}

void EnemyBase::OutroUpdate()
{
	// ノックバック:上向き初速を重力で引っ張って山なりに飛ばす
	// 水平は等速のまま、垂直だけ毎フレーム重力で減速→反転させて放物線を描く
	// 着地後は位置固定(重力を止める)
	if (!m_landed)
	{
		m_knockbackVel.y -= m_ep.knockbackGravity;
		m_pos += m_knockbackVel;

		// 落下中のみ、真下へレイを撃って地面を探す
		if (m_knockbackVel.y <= 0.0f)
		{
			KdCollider::RayInfo ray;
			ray.m_pos = m_pos + Math::Vector3(0, 0.2f, 0);          // 少し上から
			ray.m_dir = { 0, -1, 0 };
			ray.m_range = 0.2f - m_knockbackVel.y + 0.05f;          // 上オフセット+今フレームの落下量+余裕
			ray.m_type = KdCollider::TypeGround;

			KdCollider::CollisionResult ret;
			if (PickDeepestHit(SceneManager::Instance().GetObjList(), ray, ret))
			{
				m_pos = ret.m_hitPos;   // 地面にぴったり着地
				m_landed = true;
			}
		}
	}

	UpdateWorldMatrix();

	// 吹っ飛ばされて海に落ちたらしぶき。プレイヤーと同じ仕掛けを使う
	m_splash.Update(m_pos);

	// 死亡アニメーションを進める。
	m_animator.AdvanceTime(m_modelWork.WorkNodes(), 3.0f);
	if (m_landed && m_animator.IsAnimationEnd() && IsPlayerPassed())
	{
		m_isExpired = true;
	}

	// 寿命
	m_deadTimer++;
	if (m_deadTimer > m_ep.deadLifeFrames)
	{
		m_isExpired = true;
	}
}

// プレイヤーが自分を通り過ぎたか。
bool EnemyBase::IsPlayerPassed()const
{
	std::shared_ptr<KdGameObject> spTarget = m_wpTarget.lock();
	if (!spTarget) { return true; }   

	return spTarget->GetPos().z < m_pos.z - m_ep.deadPassDist;
}

void EnemyBase::OnDefeated(const Math::Vector3& attackerPos)
{
	if (m_isDead)return;
	m_isDead = true;
	m_deadTimer = 0;
	Math::Vector3 dir = m_pos - attackerPos;
	dir.y = 0;
	dir.Normalize();
	m_knockbackVel = dir * m_ep.knockbackPower;
	m_knockbackVel.y = m_ep.knockbackUpPower;

	if (std::shared_ptr<KdSoundInstance3D> se = KdAudioManager::Instance().Play3D(GameSound::Hit, m_pos))
	{
		se->SetVolume(GameSound::VolEnemyDown);
	}
	if (m_pCollider) { m_pCollider->SetEnable("EnemyBump", false); }

	EnterDeadState();
}

// 倒された時の既定の処理。
void EnemyBase::EnterDeadState()
{
	StopSignEffect();

	m_animator.SetAnimation(m_modelWork.GetAnimation("Armature|Death01"), false);
}

// 予兆を出す。
void EnemyBase::PlaySignEffect(float size, float speed)
{
	const KdModelWork::Node* headNode = m_modelWork.FindNode("Head");
	if (!headNode) { return; }

	m_signPlayed = true;
	m_flareDone = false;   // この予兆ぶんの光はまだ出していない

	if (!m_ep.signUseRing)
	{
		m_wpSignEffect = KdEffekseerManager::GetInstance().Play(
			"sign.efk",
			(headNode->m_worldTransform * m_mWorld).Translation(),
			size,
			speed,
			false);
	}
}

// 予兆を消す。
void EnemyBase::StopSignEffect()
{
	if (std::shared_ptr<KdEffekseerObject> spSign = m_wpSignEffect.lock())
	{
		spSign->StopEffect();
	}
	m_wpSignEffect.reset();
	m_signPlayed = false;
	m_signT = -1.0f;
}

// リングが点になる直前に出す一発。
void EnemyBase::PlayFlareEffect()
{
	const KdModelWork::Node* headNode = m_modelWork.FindNode("Head");
	if (!headNode) { return; }

	KdEffekseerManager::GetInstance().Play(
		"flare.efk",
		(headNode->m_worldTransform * m_mWorld).Translation(),
		m_ep.flareSize,
		m_ep.flareSpeed,
		false);

	if (std::shared_ptr<KdSoundInstance3D> se =
		KdAudioManager::Instance().Play3D(GameSound::Sign, m_pos))
	{
		se->SetVolume(GameSound::VolSign);
	}
}

// 予兆のリングの進み具合。
void EnemyBase::UpdateSignRing(float remainFrames, float leadFrames)
{
	if (!m_signPlayed || !m_ep.signUseRing || leadFrames <= 0.0f)
	{
		m_signT = -1.0f;
		return;
	}

	// 光は攻撃の少し前に出す。
	if (!m_flareDone && m_ep.flareEnable && remainFrames <= m_ep.flareLeadFrames)
	{
		m_flareDone = true;
		PlayFlareEffect();
	}

	// 残りが尽きたらリングを消す。
	if (remainFrames <= 0.0f)
	{
		m_signT = -1.0f;
		return;
	}

	m_signT = std::clamp(1.0f - remainFrames / leadFrames, 0.0f, 1.0f);
}

// 予兆のリングと、点になった瞬間の光。
void EnemyBase::DrawBright()
{
	if (m_signT < 0.0f) { return; }

	const KdModelWork::Node* headNode = m_modelWork.FindNode("Head");
	if (!headNode) { return; }

	const Math::Vector3 pos = (headNode->m_worldTransform * m_mWorld).Translation();

	m_signRing.Draw(pos, m_signT,
		m_ep.signRingStart, m_ep.signRingEnd, m_ep.signRingColor);
}

bool EnemyBase::IsTargetAlive() const
{
	std::shared_ptr<KdGameObject> spTarget = m_wpTarget.lock();
	std::shared_ptr<Player> spPlayer = std::dynamic_pointer_cast<Player>(spTarget);
	return (spPlayer && spPlayer->GetAlive());
}

void EnemyBase::GetTargetInfo(Math::Vector3& outToTarget, float& outDistSqr) const
{
	outToTarget = Math::Vector3::Zero;
	outDistSqr = FLT_MAX;

	std::shared_ptr<KdGameObject> spTarget = m_wpTarget.lock();
	if (spTarget)
	{
		outToTarget = spTarget->GetPos() - m_pos;
		outToTarget.y = 0.0f;                     // 高さは無視して水平距離で判定
		outDistSqr = outToTarget.LengthSquared(); // 比較は2乗
	}
}

// 移動する前に行き先を調べるための判定。
bool EnemyBase::IsGroundAt(const Math::Vector3& pos) const
{
	KdCollider::RayInfo ray;
	ray.m_pos = pos;
	ray.m_pos.y += m_ep.groundCheckHigh;          // 少し上から
	ray.m_dir = { 0,-1,0 };
	ray.m_range = m_ep.groundCheckHigh * 2.0f;    // 足元の少し下まで
	ray.m_type = KdCollider::TypeGround;

	for (auto& obj : SceneManager::Instance().GetObjList())
	{
		std::list<KdCollider::CollisionResult> results;
		if (obj->Intersects(ray, &results)) { return true; }   // 1つ見つかれば十分
	}
	return false;
}

// 索敵範囲・攻撃範囲の可視化
void EnemyBase::DrawRangeDebug(bool showAttackRange)
{
	if (!SceneManager::Instance().IsDebugDraw(DebugDraw::Enemy)) { return; }
	if (!m_pDebugWire) { return; }

	const Math::Vector3 center = m_pos + Math::Vector3(0.0f, 1.0f, 0.0f);

	m_pDebugWire->AddDebugSphere(center, m_ep.detectRange);
	if (showAttackRange)
	{
		m_pDebugWire->AddDebugSphere(center, m_attackRange, kRedColor);
	}
}

// 横の壁判定。球を縦に3つ並べる
void EnemyBase::PushOutFromWalls()
{
	const float radius = 0.3f;
	const std::array heights = { 0.3f, 0.9f, 1.5f };   // 足元 / 胴 / 頭

	for (float h : heights)
	{
		KdCollider::SphereInfo sphere;
		sphere.m_sphere.Center = m_pos;
		sphere.m_sphere.Center.y += h;
		sphere.m_sphere.Radius = radius;
		sphere.m_type = KdCollider::TypeGround | KdCollider::TypeBump;

		// 一番深くめり込んだ相手へ押し戻す。自分自身は飛ばす
		KdCollider::CollisionResult ret;
		if (PickDeepestHit(SceneManager::Instance().GetObjList(), sphere, ret, this))
		{
			const float maxOverlap = ret.m_overlapDistance;
			Math::Vector3 hitDir = ret.m_hitDir;

			hitDir.y = 0;   // 横だけ押す(段差を登らせない)

			if (hitDir.LengthSquared() > 0.0001f)
			{
				hitDir.Normalize();
				m_pos += hitDir * maxOverlap;
			}
		}
	}
}

// 体の当たり判定(被弾・押し戻し)をまとめて切り替える。
void EnemyBase::SetBodyColliderEnable(bool enable)
{
	if (!m_pCollider) { return; }
	m_pCollider->SetEnable("EnemyDamage", enable);
	m_pCollider->SetEnable("EnemyBump", enable);
}

void EnemyBase::SetBumpEnable(bool enable)
{
	if (!m_pCollider) { return; }
	m_pCollider->SetEnable("EnemyBump", enable);
}

void EnemyBase::SetUpCollider()
{
	m_pCollider = std::make_unique<KdCollider>();

	// 全身を覆うボックスで被弾判定を登録
	DirectX::BoundingBox damageBox;
	damageBox.Center = m_ep.damageBoxCenter;
	damageBox.Extents = m_ep.damageBoxExtents;
	m_pCollider->RegisterCollisionShape("EnemyDamage", damageBox, KdCollider::TypeDamage);

	// エディタでクリックして選ぶための形(TypeDebug)。
	m_pCollider->RegisterCollisionShape("EnemyBody", damageBox, KdCollider::TypeDebug);

	// 体の当たり判定(TypeBump)。
	DirectX::BoundingBox bumpBox;
	bumpBox.Center = m_ep.bumpBoxCenter;
	bumpBox.Extents = m_ep.bumpBoxExtents;
	m_pCollider->RegisterCollisionShape("EnemyBump", bumpBox, KdCollider::TypeBump);

	// 眠っている間は姿を見せないので、体も無いものとして扱う。
	if (!m_awake) { SetBodyColliderEnable(false); }
}

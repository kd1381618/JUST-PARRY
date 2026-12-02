#include "Gunner.h"
#include"../../Player/Player.h"
#include"../../../../Scene/SceneManager.h"
#include"../../../Weapon/Bullet/Bullet.h"
#include"../../../../Common/GameSound.h"

void Gunner::Init()
{
	// 調整値をJSONで上書きする。ファイルが無ければ既定値のまま動く
	ParamIO::Load(m_ep, "EnemyBase");
	ParamIO::Load(m_p, "Gunner");

	m_pDebugWire = std::make_unique<KdDebugWireFrame>();

	m_modelWork.SetModelData("Asset/Models/Chara/GunnerV2/GunnerV2.gltf");

	//初期アニメーション
	m_animator.SetAnimation(m_modelWork.GetAnimation("Armature|Pistol_Idle_Loop"), true);

	m_animator.AdvanceTime(m_modelWork.WorkNodes(), 0.0f);

	SetUpCollider();

	m_ep.modelYawOffset = 180.0f;

	m_shotTimer = static_cast<int>(m_p.shotInterval);

	UpdateWorldMatrix();
}

void Gunner::Update()
{
	// 操作説明の間は止まる。
	if (SceneManager::Instance().IsReadPause()) { return; }

	// エリアに入られるまで眠る
	DrawRangeDebug(false);

	if (!IsAwake()) { UpdateSpawnWait(); return; }

	// 倒された後は吹き飛ぶ
	if (IsDefeated())
	{
		OutroUpdate();
		return;
	}

	// ---- 状態ごとの処理 ----
	switch (m_state)
	{
		using enum State;
	case Idle: UpdateIdle(); break;
	case Shot: UpdateShot(); break;
	}

	// ---- 全状態共通の後処理 ----
	// アニメーションを進める。
	m_animator.AdvanceTime(m_modelWork.WorkNodes(),
		(m_state == State::Shot) ? m_p.shotAnimSpeed : 1.0f);
	m_modelWork.CalcNodeMatrices();

	// 攻撃中は経過フレームを数える
	if (m_state == State::Shot) { m_attackTime += 1.0f; }

	PushOutFromWalls();    // 壁にめり込んでいたら押し戻す
	UpdateWorldMatrix();   // ワールド行列を作る
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 状態マシン
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////

// 状態の切り替え
void Gunner::ChangeState(State next)
{
	StopSignEffect();

	m_state = next;

	switch (next)
	{
		using enum State;
	case Idle:
		m_animator.SetAnimation(m_modelWork.GetAnimation("Armature|Pistol_Idle_Loop"), true, 6.0f);
		break;

	case Shot:
		m_animator.SetAnimation(m_modelWork.GetAnimation("Armature|Pistol_Shoot"), false, 4.0f);
		m_shot = false;
		m_attackTime = 0.0f;
		break;
	}
}

void Gunner::UpdateIdle()
{
	if (!IsTargetAlive() || SceneManager::Instance().IsEditMode()) return;

	Math::Vector3 toTarget;
	float distSqr;
	GetTargetInfo(toTarget, distSqr);

	m_angleY = DirectX::XMConvertToDegrees(atan2f(toTarget.x, toTarget.z));

	if (m_shotTimer > 0) { m_shotTimer--; }

	if (distSqr < m_ep.detectRange * m_ep.detectRange && m_shotTimer <= 0)
	{
		ChangeState(State::Shot);
	}
}

void Gunner::UpdateShot()
{
	// 予兆のリング。残り時間から半径を出す
	UpdateSignRing(m_p.releaseFrame - m_attackTime, m_p.signLeadFrames);

	// ---- 予兆 ----
	// 発射までの残りが指定フレームを切ったら出す。
	if (!IsSignPlayed() && m_p.releaseFrame - m_attackTime <= m_p.signLeadFrames)
	{
		PlaySignEffect(m_p.signSize, m_p.signSpeed);
	}

	// ---- 発射 ----
	if (m_attackTime >= m_p.releaseFrame && !m_shot)
	{
		m_shot = true;

		std::shared_ptr<KdGameObject> spTarget = m_wpTarget.lock();
		if (!spTarget) { return; }

		auto bullet = std::make_shared<Bullet>();

		// 銃口。
		const KdModelWork::Node* gunNode = m_modelWork.FindNode("Derringer");
		if (!gunNode) { return; }
		Math::Matrix gunMat = gunNode->m_worldTransform * m_mWorld;
		Math::Vector3 _pos = gunMat.Translation();
		bullet->SetPos(_pos);

		Math::Vector3 pPos = spTarget->GetPos();
		pPos.y += 0.9f;

		// ---- 偏差射撃 ----
		// 予測点→飛行時間→予測点、と3回まわして収束させる。
		Math::Vector3 aim = pPos;
		if (std::shared_ptr<Player>spPlayer = std::dynamic_pointer_cast<Player>(spTarget))
		{
			const Math::Vector3 vel = spPlayer->GetVelocity();
			for (int i = 0; i < 3; i++)
			{
				const float t = (aim - _pos).Length() / Bullet::kSpeed;
				aim = pPos + vel * t;
			}
		}
		Math::Vector3 _dir = aim - _pos;
		_dir.Normalize();
		bullet->SetDir(_dir);

		// 弾き返された時にここへ戻ってくる。
		//撃った本人を教えておく
		bullet->SetThrower(shared_from_this());
		bullet->Init();
		SceneManager::Instance().AddObject(bullet);

		if (std::shared_ptr<KdSoundInstance3D> se = KdAudioManager::Instance().Play3D(GameSound::Gun, m_pos))
		{
			se->SetVolume(GameSound::VolGun);
		}
	}

	if (m_animator.IsAnimationEnd())
	{
		ChangeState(State::Idle);
		m_shotTimer = static_cast<int>(m_p.shotInterval);
	}
}

// 空中に現れた時。落下モーションに切り替える。
void Gunner::OnDescendStart()
{
	m_animator.SetAnimation(m_modelWork.GetAnimation("Armature|Falling_Idle"), true);
}

// 着地した時。構えへ戻す。
void Gunner::OnDescendEnd()
{
	m_animator.SetAnimation(m_modelWork.GetAnimation("Armature|Pistol_Idle_Loop"), true, 6.0f);
}

#include "Ninja.h"
#include"../../Player/Player.h"
#include"../../../../Scene/SceneManager.h"
#include"../../../Weapon/Shuriken/Shuriken.h"
#include"../../../../Common/GameSound.h"

void Ninja::Init()
{
	// 調整値をJSONで上書きする。ファイルが無ければ既定値のまま動く
	ParamIO::Load(m_ep, "EnemyBase");
	ParamIO::Load(m_p, "Ninja");

	m_pDebugWire = std::make_unique<KdDebugWireFrame>();
	
	
	m_modelWork.SetModelData("Asset/Models/Chara/Ninja/ninjatest.gltf");

	//初期アニメーション
	m_animator.SetAnimation(m_modelWork.GetAnimation("Armature|Idle_Loop"), true);

	m_animator.AdvanceTime(m_modelWork.WorkNodes(), 0.0f);   

	SetUpCollider();

	m_ep.modelYawOffset = 180.0f;

	m_throwTimer = static_cast<int>(m_p.throwInterval);

	UpdateWorldMatrix();
}

void Ninja::Update()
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
	case Idle:   UpdateIdle();   break;
	case Throw: UpdateThrow(); break;
	}

	// ---- 全状態共通の後処理 ----
	// アニメーションを進める
	m_animator.AdvanceTime(m_modelWork.WorkNodes(), 1.0f);
	m_modelWork.CalcNodeMatrices();

	// 攻撃中は経過フレームを数える
	if (m_state == State::Throw) { m_attackTime += 1.0f; }

	PushOutFromWalls();    // 壁にめり込んでいたら押し戻す
	UpdateWorldMatrix();   // ワールド行列を作る
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 状態マシン
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////

// 状態の切り替え
void Ninja::ChangeState(State next)
{
	// 状態が変われば予兆は役目を終える。
	StopSignEffect();

	m_state = next;

	switch (next)
	{
		using enum State;
	case Idle:
		m_animator.SetAnimation(m_modelWork.GetAnimation("Armature|Idle_Loop"), true, 6.0f);
		break;

	case Throw:
		m_animator.SetAnimation(m_modelWork.GetAnimation("Armature|Throw"), false, 4.0f);
		m_thrown = false;
		m_attackTime = 0.0f;
		break;
	}
}


void Ninja::UpdateIdle()
{
	if (!IsTargetAlive() || SceneManager::Instance().IsEditMode()) return;
	Math::Vector3 toTarget;
	float distSqr;
	GetTargetInfo(toTarget, distSqr);

	m_angleY = DirectX::XMConvertToDegrees(atan2f(toTarget.x, toTarget.z));
	if (m_throwTimer > 0)
	{
		m_throwTimer--;
	}
	// 通り過ぎた相手には投げない。
	const bool passed = (toTarget.z < -m_p.throwBackMargin);

	if (!passed && distSqr < m_ep.detectRange*m_ep.detectRange && m_throwTimer <= 0)
	{
		ChangeState(State::Throw);
	}

}

void Ninja::UpdateThrow()
{
	// 予兆のリング。残り時間から半径を出す
	UpdateSignRing(m_p.releaseFrame - m_attackTime, m_p.signLeadFrames);

	// ---- 予兆 ----
	// 投げるまでの残りが指定フレームを切ったら出す。
	if (!IsSignPlayed() && m_p.releaseFrame - m_attackTime <= m_p.signLeadFrames)
	{
		PlaySignEffect(m_p.signSize, m_p.signSpeed);
	}

	if (m_attackTime >= m_p.releaseFrame && !m_thrown)
	{
		m_thrown = true;
		std::shared_ptr<KdGameObject> spTarget = m_wpTarget.lock();
		if (!spTarget) { return; }
		auto shuriken = std::make_shared<Shuriken>();
		const KdModelWork::Node* handNode = m_modelWork.FindNode("hand_r");
		if (!handNode) { return; }
		Math::Matrix handMat;
		handMat = handNode->m_worldTransform * m_mWorld; 
		Math::Vector3 _pos = handMat.Translation();
		shuriken->SetPos(_pos);
		Math::Vector3 pPos = spTarget->GetPos();
		pPos.y += 0.9f;
		// ---- 偏差射撃 ----
		// 予測点→飛行時間→予測点、と3回まわして収束させる
		Math::Vector3 aim = pPos;
		if (std::shared_ptr<Player>spPlayer = std::dynamic_pointer_cast<Player>(spTarget))
		{
			const Math::Vector3 vel = spPlayer->GetVelocity();
			for (int i = 0; i < 3; i++)
			{
				const float t = (aim - _pos).Length() / Shuriken::kSpeed;
				aim = pPos + vel * t;
			}
		}
		Math::Vector3 _dir = aim - _pos;
		_dir.Normalize();
		shuriken->SetDir(_dir);
		// 弾き返された時にここへ戻ってくる。
		// 発射位置(手)ではなく体を狙い直させるために、投げた本人を教えておく
		shuriken->SetThrower(shared_from_this());
		shuriken->Init();
		SceneManager::Instance().AddObject(shuriken);

		if (std::shared_ptr<KdSoundInstance3D> se = KdAudioManager::Instance().Play3D(GameSound::Throw, m_pos))
		{
			se->SetVolume(GameSound::VolThrow);
		}
		
	}
	if (m_animator.IsAnimationEnd())
	{
		ChangeState(State::Idle);
		m_throwTimer = static_cast<int>(m_p.throwInterval);
	}
}

// 空中に現れた時。落下モーションに切り替える。
void Ninja::OnDescendStart()
{
	m_animator.SetAnimation(m_modelWork.GetAnimation("Armature|Falling_Idle"), true);
}

// 着地した時。構えへ戻す。
void Ninja::OnDescendEnd()
{
	m_animator.SetAnimation(m_modelWork.GetAnimation("Armature|Idle_Loop"), true, 6.0f);
}



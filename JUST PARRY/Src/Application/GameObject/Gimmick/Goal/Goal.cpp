#include "Goal.h"
#include"../../../Scene/SceneManager.h"
#include"../../../Common/GameSound.h"
#include"../../../Common/GameData.h"

void Goal::Init()
{
	m_pDebugWire = std::make_unique<KdDebugWireFrame>();
	m_mWorld = Math::Matrix::CreateTranslation(m_pos);

	//エディタでクリック選択するための球を登録。
	m_pCollider = std::make_unique<KdCollider>();
	m_pCollider->RegisterCollisionShape("GoalPick", Math::Vector3::Zero, m_radius, KdCollider::TypeDebug);
}

void Goal::Update()
{
	m_mWorld = Math::Matrix::CreateTranslation(m_pos);

	// 範囲の可視化。
	if (SceneManager::Instance().IsEditMode() ||
		SceneManager::Instance().IsDebugDraw(DebugDraw::Gimmick))
	{
		m_pDebugWire->AddDebugSphere(m_pos, m_radius, kBlueColor);
	}

	if (SceneManager::Instance().IsEditMode())
	{
		// 編集中はエフェクトを消しておく。
		if (m_effectPlaying)
		{
			KdEffekseerManager::GetInstance().StopAllEffect();
			m_effectPlaying = false;   // 編集モードを抜けた時に今の位置で鳴らし直す
		}
		return;
	}

	// 目印のエフェクト。
	if (!m_effectPlaying)
	{
		KdEffekseerManager::GetInstance().Play(
			m_effectFile,
			m_pos + m_effectOffset,
			m_effectSize,
			1.0f,      // 再生速度
			true);     // ループする
		m_effectPlaying = true;
	}

	if (m_reached) { return; }

	std::shared_ptr<KdGameObject> spTarget = m_wpTarget.lock();
	if (!spTarget) { return; }

	// 球の中に入ったか。
	if (Math::Vector3 toTarget = spTarget->GetPos() - m_pos;
		toTarget.LengthSquared() > m_radius * m_radius) { return; }

	m_reached = true;

	if (std::shared_ptr<KdSoundInstance> se = KdAudioManager::Instance().Play(GameSound::Warp))
	{
		se->SetVolume(GameSound::VolGoal);
	}

	// 成績を記録する
	const int stage = SceneManager::Instance().GetStageNum();
	GameData::Instance().SetMedal(stage, SceneManager::Instance().GetMedalCount());
	GameData::Instance().SetCleared(stage);
	GameData::Instance().Save();

	SceneManager::Instance().OnGoalReached();
}

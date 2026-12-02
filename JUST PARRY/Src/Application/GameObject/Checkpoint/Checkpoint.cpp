#include "Checkpoint.h"
#include"../../GameSound.h"
#include "../../Scene/SceneManager.h"
#include "../../GameColor.h"

void Checkpoint::Init()
{
	// 調整値をJSONで上書きする。ファイルが無ければ既定値のまま動く
	ParamIO::Load(m_p, "Checkpoint");

	m_pDebugWire = std::make_unique<KdDebugWireFrame>();
	m_mWorld = Math::Matrix::CreateTranslation(m_pos);

	m_gate = std::make_shared<KdSquarePolygon>();
	m_gate->SetMaterial("Asset/Textures/Checkpoint/CheckpointGate.png");

	// エディタでクリック選択するための球
	m_pCollider = std::make_unique<KdCollider>();
	m_pCollider->RegisterCollisionShape("CheckpointPick", Math::Vector3::Zero, 0.5f, KdCollider::TypeDebug);
}

void Checkpoint::Update()
{
	// 位置はエディタから動かされるので毎フレーム作り直す
	m_mWorld = Math::Matrix::CreateTranslation(m_pos);

	// 判定の箱。膜だけでは奥行きが分からないので、編集中は枠も出す
	if (SceneManager::Instance().IsEditMode() || SceneManager::Instance().IsDebugDraw())
	{
		m_pDebugWire->AddDebugBox(m_mWorld, m_size, Math::Vector3::Zero, true,
			m_passed ? kGreenColor : kWhiteColor);
		m_pDebugWire->AddDebugSphere(m_pos, 0.5f, kGreenColor);
	}

	if (SceneManager::Instance().IsEditMode()) { return; }
	if (m_passed) { return; }

	std::shared_ptr<KdGameObject> spTarget = m_wpTarget.lock();
	if (!spTarget) { return; }

	// 箱の中に入ったか。
	Math::Vector3 toTarget = spTarget->GetPos() - m_pos;
	if (fabsf(toTarget.x) > m_size.x) { return; }
	if (fabsf(toTarget.y) > m_size.y) { return; }
	if (fabsf(toTarget.z) > m_size.z) { return; }

	m_passed = true;

	// 復帰位置は箱の底の中心。箱の底を床に合わせて置く前提
	SceneManager::Instance().SetRespawnPos({ m_pos.x, m_pos.y - m_size.y, m_pos.z });

	if (std::shared_ptr<KdSoundInstance> se = KdAudioManager::Instance().Play(GameSound::Checkpoint))
	{
		se->SetVolume(GameSound::VolCheckpoint);
	}
}

void Checkpoint::DrawBright()
{
	if (!m_gate) { return; }

	// 箱の正面と同じ大きさに伸ばす。模様は縦だけなので横に伸ばしても崩れない
	m_gate->SetScale({ m_size.x * 2.0f, m_size.y * 2.0f });

	// 加算で描くので、アルファがそのまま足される明るさの倍率になる
	Math::Color col = m_passed ? ParriedColor : kWhiteColor;
	col.A(m_p.strength);

	KdShaderManager::Instance().m_StandardShader.DrawPolygon(
		*m_gate, Math::Matrix::CreateTranslation(m_pos), col);
}

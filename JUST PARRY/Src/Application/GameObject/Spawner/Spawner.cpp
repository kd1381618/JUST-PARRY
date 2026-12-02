#include "Spawner.h"
#include"../../Scene/SceneManager.h"

void Spawner::Init()
{
	m_pDebugWire = std::make_unique<KdDebugWireFrame>();
	m_mWorld = Math::Matrix::CreateTranslation(m_pos);

	// 見た目を持たないので、エディタでクリック選択するための小さな球を登録しておく
	m_pCollider = std::make_unique<KdCollider>();
	m_pCollider->RegisterCollisionShape("SpawnerPick", Math::Vector3::Zero, 0.5f, KdCollider::TypeDebug);
}

void Spawner::Update()
{
	// 操作説明を読ませている間は止まる。
	if (SceneManager::Instance().IsReadPause()) { return; }

	// 位置はエディタから動かされるので毎フレーム行列を作り直す
	m_mWorld = Math::Matrix::CreateTranslation(m_pos);

	// 発動範囲の可視化。モデルが無いので、編集モード中は常に出さないと置いた場所が分からない
	if (SceneManager::Instance().IsEditMode() || SceneManager::Instance().IsDebugDraw())
	{
		// 発動範囲(発動済みは緑、未発動は赤)
		m_pDebugWire->AddDebugBox(m_mWorld, m_size, Math::Vector3::Zero, true,
			m_fired ? kGreenColor : kRedColor);
		// 本体の位置(クリックで掴む目印)
		m_pDebugWire->AddDebugSphere(m_pos, 0.5f, kGreenColor);
	}

	if (SceneManager::Instance().IsEditMode()) { return; }
	if (m_fired) { return; }

	std::shared_ptr<KdGameObject> spTarget = m_wpTarget.lock();
	if (!spTarget) { return; }

	// ボックスの中に入ったか。軸に平行なので、各軸を独立に見るだけで済む
	Math::Vector3 toTarget = spTarget->GetPos() - m_pos;
	if (fabsf(toTarget.x) > m_size.x) { return; }
	if (fabsf(toTarget.y) > m_size.y) { return; }
	if (fabsf(toTarget.z) > m_size.z) { return; }

	m_fired = true;

	// シーン全体に通知し、同じgroupの敵だけが反応する。
	for (auto& obj : SceneManager::Instance().GetObjList())
	{
		obj->OnSpawnTrigger(m_spawnGroup);
	}
}

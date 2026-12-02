#include "StageMesh.h"

void StageMesh::Init()
{
	//モデルの読み込み(共有データなのでKdAssets経由)
	m_model = KdAssets::Instance().m_modeldatas.GetData(m_assetPath);
	if (!m_model) { return; }

	m_pCollider = std::make_unique<KdCollider>();
	m_pCollider->RegisterCollisionShape("StageMesh", m_model, KdCollider::TypeGround);
}

void StageMesh::DrawLit()
{
	if (!m_model) { return; }

	KdShaderManager::Instance().m_StandardShader.DrawModel(*m_model, m_mWorld);
}

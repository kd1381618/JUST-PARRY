#include "SkyDome.h"
#include"../Fog/Fog.h"

void SkyDome::Init()
{
	m_model = KdAssets::Instance().m_modeldatas.GetData(m_assetPath);
}

void SkyDome::Update()
{
	m_angle += m_rotSpeed;
	if (m_angle >= 360.0f) { m_angle -= 360.0f; }   // 増え続けて精度が落ちるのを防ぐ

	// 空の中心をカメラに合わせる。
	Math::Vector3 center = Math::Vector3::Zero;
	if (std::shared_ptr<KdGameObject> spTarget = m_wpTarget.lock())
	{
		center = spTarget->GetPos();
	}

	m_mWorld = Math::Matrix::CreateScale(m_scale)
		* Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(m_angle))
		* Math::Matrix::CreateTranslation(center);
}

void SkyDome::DrawUnLit()
{
	if (!m_model) { return; }

	// 空はフォグの対象外。
	KdAmbientController& amb = KdShaderManager::Instance().WorkAmbientController();

	amb.SetFogEnable(false, false);

	KdShaderManager::Instance().m_StandardShader.DrawModel(*m_model, m_mWorld);

	// 今の設定へ戻す。
	amb.SetFogEnable(Fog::IsDistanceOn(), Fog::IsHeightOn());
}

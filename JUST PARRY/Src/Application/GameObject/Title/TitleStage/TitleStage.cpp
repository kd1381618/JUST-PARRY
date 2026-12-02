#include "TitleStage.h"

void TitleStage::Init()
{
	// 調整値をJSONで上書きする。ファイルが無ければ既定値のまま動く
	ParamIO::Load(m_p, "TitleStage");

	// 姿勢を焼き付けた静止モデル。アニメーションもリグも持っていない
	m_models[0] = KdAssets::Instance().m_modeldatas.GetData("Asset/Models/Chara/PlayerV2/TitlePlayer.gltf");
	m_models[1] = KdAssets::Instance().m_modeldatas.GetData("Asset/Models/Chara/SwordmanV2/TitleSwordman.gltf");
	m_models[2] = KdAssets::Instance().m_modeldatas.GetData("Asset/Models/Chara/GunnerV2/Titlegunner.gltf");

	Layout();

	ApplyLight();
}

// 調整値から行列を作り直す。ImGuiで動かした時もここを通る
void TitleStage::Layout()
{
	const Math::Vector3 pos[kCharaNum] = { m_p.playerPos, m_p.swordPos, m_p.gunnerPos };
	const float yaw[kCharaNum] = { m_p.playerYaw, m_p.swordYaw, m_p.gunnerYaw };

	for (int i = 0; i < kCharaNum; i++)
	{
		m_mats[i] = Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(yaw[i]))
			* Math::Matrix::CreateTranslation(pos[i]);
	}
}

void TitleStage::ApplyFloor()
{
	std::shared_ptr<KdGameObject> spFloor = m_wpFloor.lock();
	if (!spFloor) { return; }

	spFloor->SetPos(m_p.floorPos);

	// 大きさはメッシュを作り直すので、変わった時だけ渡す
	if (m_p.floorSize != m_lastFloorSize)
	{
		spFloor->SetBaseSize(m_p.floorSize);
		m_lastFloorSize = m_p.floorSize;
	}
}


void TitleStage::ApplyLight()const
{
	KdAmbientController& amb = KdShaderManager::Instance().WorkAmbientController();

	Math::Vector3 lightPos = m_p.center;
	lightPos.y += m_p.lightHeight;

	amb.SetConeLight(
		lightPos,
		Math::Vector3(0.0f, -1.0f, 0.0f),                     // 真下へ向ける
		DirectX::XMConvertToRadians(m_p.lightAngle),          // シェーダはラジアンで受ける
		m_p.lightRange,
		m_p.lightColor);
	amb.SetConeLightEnable(true);
}

void TitleStage::Update()
{
	// ImGuiで値を変えてもその場で反映されるように、毎フレーム作り直す
	Layout();
	ApplyFloor();
	ApplyLight();
}

void TitleStage::DrawLit()
{
	for (int i = 0; i < kCharaNum; i++)
	{
		if (!m_models[i]) { continue; }
		KdShaderManager::Instance().m_StandardShader.DrawModel(*m_models[i], m_mats[i]);
	}
}

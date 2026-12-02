#pragma once

// 背景の空。
class SkyDome :public KdGameObject
{
public:
	SkyDome() {}
	~SkyDome()override {}

	void Init()override;
	void Update()override;
	void DrawUnLit()override;

	// 空の中心に置き続ける対象(カメラ)。
	void SetTarget(const std::shared_ptr<KdGameObject>& t) { m_wpTarget = t; }

	// 読み込むモデル
	void SetAsset(const std::string& path)override { m_assetPath = path; }

private:

	std::shared_ptr<KdModelData> m_model = nullptr;
	std::weak_ptr<KdGameObject>  m_wpTarget;

	std::string m_assetPath;   

	float m_angle = 0.0f;         // 現在の回転角(度)
	// 1フレームあたりの回転量(度)
	float m_rotSpeed = 0.02f;
};

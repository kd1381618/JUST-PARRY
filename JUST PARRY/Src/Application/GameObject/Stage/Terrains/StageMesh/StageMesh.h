#pragma once

// ステージの地形(足場・壁)。
class StageMesh :public KdGameObject
{
public:
	StageMesh() = default;
	~StageMesh()override = default;

	void Init()override;
	void DrawLit()override;

	// 読み込むモデルのパス
	void SetAsset(const std::string& path)override { m_assetPath = path; }

private:

	//モデルやテクスチャはポインタで管理
	std::shared_ptr<KdModelData>m_model = nullptr;

	std::string m_assetPath;
};

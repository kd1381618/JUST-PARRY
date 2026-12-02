#pragma once

// 配置して使う地形ブロック。ObjectEditorで置く。
// 描画用のメッシュを実行時に組み立て、UVを実寸から計算する。
// 大きさが変わるたびにUVを作り直す
class TerrainBlock : public KdGameObject
{
public:
	TerrainBlock() = default;
	~TerrainBlock()override = default;

	void Init()override;
	void DrawLit()override;

	void SetPos(const Math::Vector3& pos)override { m_pos = pos; UpdateWorldMatrix(); }
	void SetBaseRot(const Math::Vector3& rot)override { m_rot = rot; UpdateWorldMatrix(); }
	void SetBaseSize(const Math::Vector3& half)override;

	// 移動・回転・拡大縮小すべて使う
	int GetEditParams()const override { return EditRot | EditSize; }

private:

	void UpdateWorldMatrix();
	void BuildMesh();   // 今の大きさでUVを焼き直す

	// テクスチャ1枚が何メートルぶんか。
	static constexpr float kTexMeters = 2.0f;

	std::shared_ptr<KdModelData> m_model = nullptr;   // マテリアルと当たり判定を借りる(1m立方)
	std::unique_ptr<KdMesh>      m_mesh = nullptr;    // 描画用。UVだけ大きさに追従する

	Math::Vector3 m_pos  = { 0, 0, 0 };
	Math::Vector3 m_rot  = { 0, 0, 0 };
	Math::Vector3 m_half = { 5.0f, 0.5f, 5.0f };      // 各軸の半分の大きさ(Spawnerと同じ持ち方)
};

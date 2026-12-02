#pragma once

// タイトル画面の立体。
// プレイヤーを剣士とガンナーが迎え撃つ構図で、姿勢を焼き付けた静止モデルを並べる。
class TitleStage : public KdGameObject
{
public:
	TitleStage() = default;
	~TitleStage()override = default;

	void Init()override;
	void Update()override;      // 照明を毎フレーム積む
	void DrawLit()override;

	// 床。シーンが作ったものを受け取り、調整値に合わせて動かす。
	void SetFloor(const std::shared_ptr<KdGameObject>& floor)
	{
		m_wpFloor = floor;
		ApplyFloor();
	}

	// 構図の中心。カメラがここを見る
	Math::Vector3 GetCenter()const { return m_p.center; }

	// ---- 調整値(ParamEditorから呼ばれる) ----
	const char* GetParamName()const override { return "TitleStage"; }
	bool ShowParamGui()override { return ParamIO::ShowGui(m_p, "TitleStage"); }
	void ReloadParams()override { ParamIO::Load(m_p, "TitleStage"); Layout(); }

private:

	void Layout();       // 調整値から3体の行列を作り直す
	void ApplyFloor();   // 床の位置と大きさを調整値に合わせる
	void ApplyLight()const;   // スポットライトを調整値どおりに点ける

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 調整値
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	struct Params
	{
		Math::Vector3 playerPos = { -1.05f, 0.0f,  0.00f };
		float playerYaw = -90.0f;
		Math::Vector3 swordPos = { 0.75f, 0.0f, -0.10f };
		float swordYaw = 90.0f;
		Math::Vector3 gunnerPos = { 1.85f, 0.0f, -1.30f };
		float gunnerYaw = 105.0f;

		// カメラが見る中心
		Math::Vector3 center = { 0.35f, 0.9f, -0.45f };

		// ---- 床 ----
		Math::Vector3 floorPos  = { 0.35f, -0.5f, -0.45f };   // 上面が y=0 に来る高さ
		Math::Vector3 floorSize = { 12.0f,  0.5f, 12.0f };    // 半分の大きさ

		// ---- 照明 ----
		Math::Vector3 lightColor = { 1.30f, 1.24f, 1.11f };
		float lightRange = 12.0f;   // 光が届く距離
		float lightAngle = 22.0f;   // 円錐の半頂角(度)。床にできる円の大きさを決める
		float lightHeight = 7.0f;   // 構図の中心の何m上から当てるか

		// 読み書きの対象。JSONもImGuiもこの一覧を通る
		template<class F> void Each(F f)
		{
			f("playerPos",    playerPos);
			f("playerYaw",    playerYaw);
			f("swordPos",     swordPos);
			f("swordYaw",     swordYaw);
			f("gunnerPos",    gunnerPos);
			f("gunnerYaw",    gunnerYaw);
			f("center",        center);
			f("floorPos",      floorPos);
			f("floorSize",     floorSize);
			f("lightColor",    lightColor);
			f("lightRange",    lightRange);
			f("lightAngle",    lightAngle);
			f("lightHeight",   lightHeight);
		}
	};
	Params m_p;

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 実行時の状態
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	static constexpr int kCharaNum = 3;

	std::shared_ptr<KdModelData> m_models[kCharaNum] = { nullptr, nullptr, nullptr };
	Math::Matrix m_mats[kCharaNum];         // 立ち位置

	std::weak_ptr<KdGameObject> m_wpFloor;
	// 前に渡した床の大きさ。変わった時だけ渡し直す(毎回渡すとメッシュを作り直してしまう)
	Math::Vector3 m_lastFloorSize = {};
};

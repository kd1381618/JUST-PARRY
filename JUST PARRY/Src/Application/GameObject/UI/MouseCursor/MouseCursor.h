#pragma once

// マウスカーソル
class MouseCursor : public KdGameObject
{
public:
	MouseCursor() = default;
	~MouseCursor()override = default;

	void Init()override;
	void DrawSprite()override;

	// ---- 調整値(ParamEditorから呼ばれる) ----
	const char* GetParamName()const override { return "MouseCursor"; }
	bool ShowParamGui()override { return ParamIO::ShowGui(m_p, "MouseCursor"); }
	void ReloadParams()override { ParamIO::Load(m_p, "MouseCursor"); }

private:

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 調整値
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	struct Params
	{
		float size = 40.0f;   // 画面に出す大きさ(px)。元絵は64x64

		// 絵のどこを「カーソルの先端」とみなすか(0～1、左上が原点)。
		Math::Vector2 hotspot = { 0.17f, 0.08f };

		// 影。
		Math::Vector2 shadowOffset = { 3.0f, -3.0f };
		Math::Color   shadowColor = { 0.0f, 0.0f, 0.0f, 0.45f };

		// 読み書きの対象。JSONもImGuiもこの一覧を通る
		template<class F> void Each(F f)
		{
			f("size",         size);
			f("hotspot",      hotspot);
			f("shadowOffset", shadowOffset);
			f("shadowColor",  shadowColor);
		}
	};
	Params m_p;

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 実行時の状態
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	std::shared_ptr<KdTexture> m_tex = nullptr;
};

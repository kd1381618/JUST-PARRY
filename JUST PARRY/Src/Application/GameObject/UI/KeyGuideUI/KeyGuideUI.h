#pragma once

// 操作キーの常時表示。
class KeyGuideUI : public KdGameObject
{
public:
	KeyGuideUI() = default;
	~KeyGuideUI()override = default;

	void Init()override;
	void DrawSprite()override;

	// ---- 調整値(ParamEditorから呼ばれる) ----
	const char* GetParamName()const override { return "KeyGuideUI"; }
	bool ShowParamGui()override { return ParamIO::ShowGui(m_p, "KeyGuideUI"); }
	void ReloadParams()override { ParamIO::Load(m_p, "KeyGuideUI"); }

private:

	static constexpr int kRowNum = 3;

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 調整値
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	struct Params
	{
		// 左下。1行目の中心が基準で、そこから下へ3行並ぶ
		Math::Vector2 pos = { -557.0f, -247.0f };

		// アイコンの表示サイズ。
		Math::Vector2 iconSize = { 98.0f, 36.0f };
		// 行の間隔。
		float lineSpan = 34.0f;

		// 右に並べる説明の文字
		float labelGap = 12.0f;       // アイコンの右端から文字まで
		float labelHeight = 20.0f;

		// 背景の板。
		Math::Vector2 panelPad = { 14.0f, 12.0f };
		Math::Color panelColor = { 0.0f, 0.0f, 0.0f, 0.45f };

		float alpha = 1.0f;           // 絵と文字。板があるので濃くてよい

		// 読み書きの対象。JSONもImGuiもこの一覧を通る
		template<class F> void Each(F f)
		{
			f("pos",         pos);
			f("iconSize",    iconSize);
			f("lineSpan",    lineSpan);
			f("labelGap",    labelGap);
			f("labelHeight", labelHeight);
			f("panelPad",    panelPad);
			f("panelColor",  panelColor);
			f("alpha",       alpha);
		}
	};
	Params m_p;

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 実行時の状態
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	std::array<std::shared_ptr<KdTexture>, kRowNum> m_icon = {};    // Move / Jump / Parry
	std::array<std::shared_ptr<KdTexture>, kRowNum> m_label = {};
	std::shared_ptr<KdTexture> m_panel = nullptr;
};

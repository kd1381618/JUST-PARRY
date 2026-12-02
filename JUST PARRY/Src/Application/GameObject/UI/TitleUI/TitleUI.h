#pragma once

// タイトル画面の表示。
class TitleUI :public KdGameObject
{
public:
	TitleUI() = default;
	~TitleUI()override = default;

	void Init()override;
	void Update()override;
	void DrawSprite()override;

	// 押されたボタン。行き先を決めるのは TitleScene
	enum class Result { None, Start, Exit };
	Result GetResult()const { return m_result; }

	// 出すかどうか。
	void SetActive(bool a)
	{
		m_active = a;
		if (a) { m_result = Result::None; }
	}

	// ---- 調整値(ParamEditorから呼ばれる) ----
	const char* GetParamName()const override { return "TitleUI"; }
	bool ShowParamGui()override { return ParamIO::ShowGui(m_p, "TitleUI"); }
	void ReloadParams()override { ParamIO::Load(m_p, "TitleUI"); }

private:

	// マウスがその矩形の上にあるか。中心原点の座標で見る
	bool IsHover(const Math::Vector2& center, const Math::Vector2& size)const;
	Result HoveredButton()const;

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 調整値
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	struct Params
	{
		// ---- 描画元の切り出し範囲(テクスチャの実寸) ----
		Math::Rectangle logoRc = { 0, 0, 1024, 340 };
		Math::Rectangle subRc = { 0, 0, 512, 200 };

		// ---- 画面上の配置(中心が原点) ----
		Math::Vector2 subPos = { -8.0f, 225.0f };
		Math::Vector2 logoPos = { 0.0f, 95.0f };

		// ---- 画面上での表示サイズ ----
		Math::Vector2 subSize = { 300.0f, 117.0f };
		Math::Vector2 logoSize = { 620.0f, 206.0f };

		// ---- ボタン ----
		Math::Vector2 btnSize = { 240.0f, 56.0f };
		// 元絵は START 270x72 / EXIT 191x72。高さ36なら比率が保てる
		Math::Vector2 startTextSize = { 135.0f, 36.0f };
		Math::Vector2 exitTextSize = { 96.0f, 36.0f };
		Math::Vector2 startPos = { -140.0f, -285.0f };
		Math::Vector2 exitPos = { +140.0f, -285.0f };
		// カーソルが乗っている時の色。乗っていない時は白のまま
		Math::Color btnHover = { 1.0f, 0.9f, 0.4f, 1.0f };

		// ---- 文字の影 ----
		Math::Vector2 shadowOffset = { 4.0f, -5.0f };
		Math::Color   shadowColor = { 0.0f, 0.0f, 0.0f, 0.65f };

		// 読み書きの対象。JSONもImGuiもこの一覧を通る。
		// フィールドを足したらここにも1行足す(並んでいない値は対象外)
		template<class F> void Each(F f)
		{
			f("logoRc", logoRc);
			f("subRc", subRc);
			f("subPos", subPos);
			f("logoPos", logoPos);
			f("subSize", subSize);
			f("logoSize", logoSize);
			f("btnSize", btnSize);
			f("startTextSize", startTextSize);
			f("exitTextSize", exitTextSize);
			f("startPos", startPos);
			f("exitPos", exitPos);
			f("btnHover", btnHover);
			f("shadowOffset", shadowOffset);
			f("shadowColor", shadowColor);
		}
	};
	Params m_p;

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 実行時の状態
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 影付きで文字を描く。影は同じ絵を少しずらして暗く描くだけ
	void DrawTextWithShadow(const std::shared_ptr<KdTexture>& tex,
		const Math::Vector2& pos, const Math::Vector2& size, const Math::Color& col)const;

	std::shared_ptr<KdTexture> m_logo = nullptr;
	std::shared_ptr<KdTexture> m_sub = nullptr;
	std::shared_ptr<KdTexture> m_btnPlate = nullptr;   // ボタンの板
	std::shared_ptr<KdTexture> m_btnStart = nullptr;
	std::shared_ptr<KdTexture> m_btnExit = nullptr;

	Result m_result = Result::None;
	bool   m_active = true;

	// 前フレームにカーソルが乗っていたボタン。
	Result m_hovered = Result::None;
};

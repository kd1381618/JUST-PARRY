#pragma once

// ステージセレクト画面の表示。
// カードを横に並べ、1枚に「ステージ名・メダル・クリア済みの印」を出す。
// 成績は GameData(セーブデータ)から、メダルの総数は配置データから取る。
class StageSelectUI : public KdGameObject
{
public:
	StageSelectUI() = default;
	~StageSelectUI()override = default;

	void Init()override;
	void Update()override;
	void DrawSprite()override;

	// 押された結果。シーンが見て行き先を決める
	enum class Result { None, Stage, Back };
	Result GetResult()const { return m_result; }

	// 出すかどうか。
	void SetActive(bool a)
	{
		m_active = a;
		if (a) { m_result = Result::None; m_time = 0.0f; }
	}
	// Result::Stage の時だけ意味がある(1始まり)
	int GetStage()const { return m_stage; }

	// ---- 調整値(ParamEditorから呼ばれる) ----
	const char* GetParamName()const override { return "StageSelectUI"; }
	bool ShowParamGui()override { return ParamIO::ShowGui(m_p, "StageSelectUI"); }
	void ReloadParams()override { ParamIO::Load(m_p, "StageSelectUI"); }

private:

	// 用意してあるステージの数。
	static constexpr int kStageMax = 4;

	// マウスがその矩形の上にあるか。中心原点の座標で見る
	bool IsHover(const Math::Vector2& center, const Math::Vector2& size)const;

	// ---- Update の中身 ----
	// カーソルが乗っているものの番号。0〜3がステージ、kStageMaxが「戻る」、
	// どれにも乗っていなければ -1
	int  FindHovered()const;
	void UpdateHover();   // 乗っているものが変わった瞬間に音を鳴らす
	void UpdateClick();   // クリックで決定する

	// ---- DrawSprite の中身 ----
	// scale と ease は出現アニメの進み具合。1で出きった状態
	static Math::Color Faded(Math::Color c, float ease);  // 色の濃さだけ進み具合を掛ける
	void DrawCard(int index, float scale, float ease);
	void DrawCardMedals(int index, const Math::Vector2& pos, float scale, float ease);
	void DrawBackButton(float scale, float ease);

	// n枚目のカードの中心座標。並べ方は調整値から決まる
	Math::Vector2 CardPos(int index)const;

	// 影付きで文字を描く。
	// alphaは出現中に全体を薄くするための倍率(1.0で通常)
	void DrawTextWithShadow(const std::shared_ptr<KdTexture>& tex,
		const Math::Vector2& pos, const Math::Vector2& size, const Math::Color& col,
		float alpha = 1.0f)const;

	// そのステージに置いてあるメダルの枚数を配置データから数える。
	static int CountMedals(int stage);

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 調整値
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	struct Params
	{
		// ---- 出現 ----
		float appearFrames = 12.0f;   // 出きるまでのフレーム数
		float appearScale = 0.92f;    // 出始めの大きさ(1.0で等倍)
		float overlayAlpha = 0.55f;   // 後ろの立体を暗くする濃さ

		// ---- 文字の影 ----
		Math::Vector2 shadowOffset = { 4.0f, -5.0f };
		Math::Color   shadowColor = { 0.0f, 0.0f, 0.0f, 0.65f };

		// ---- 見出し ----

		Math::Vector2 titleSize = { 560.0f, 71.0f };
		Math::Vector2 titlePos = { 0.0f, 255.0f };

		// ---- カード ----
		Math::Vector2 cardSize = { 280.0f, 340.0f };
		// カードの角として扱う幅(9スライス)。絵の角が横55px・縦44px
		Math::Vector2 cardMargin = { 55.0f, 44.0f };
		float cardSpan = 300.0f;      // 隣のカードまでの間隔
		float cardY = -10.0f;         // 並びの高さ
		// カーソルが乗った時の色。乗っていない時は白のまま
		Math::Color cardHover = { 1.35f, 1.35f, 1.45f, 1.0f };

		// ---- カードの中身(カード中心からの相対位置) ---

		Math::Vector2 stageTextSize = { 190.0f, 40.0f };
		float stageTextY = 108.0f;

		// 小さくしすぎると星の柄が潰れて、ただの点に見える
		float medalSize = 52.0f;      // メダル1枚の大きさ
		float medalSpan = 58.0f;      // 並べる間隔
		float medalY = 10.0f;
		// 取っていないメダルの色。暗く落として「空き枠」に見せる
		Math::Color medalEmpty = { 0.22f, 0.22f, 0.26f, 1.0f };

		Math::Vector2 clearSize = { 120.0f, 32.0f };
		float clearY = -105.0f;
		Math::Color clearColor = { 1.0f, 0.85f, 0.35f, 1.0f };

		// ---- 戻るボタン ----
		Math::Vector2 backSize = { 300.0f, 66.0f };
	
		Math::Vector2 backTextSize = { 160.0f, 50.0f };
		Math::Vector2 backPos = { 0.0f, -270.0f };
		Math::Color   backHover = { 1.0f, 0.9f, 0.4f, 1.0f };

		// 読み書きの対象。JSONもImGuiもこの一覧を通る
		template<class F> void Each(F f)
		{
			f("appearFrames",  appearFrames);
			f("appearScale",   appearScale);
			f("overlayAlpha",  overlayAlpha);
			f("shadowOffset",  shadowOffset);
			f("shadowColor",   shadowColor);
			f("titleSize",     titleSize);
			f("titlePos",      titlePos);
			f("cardSize",      cardSize);
			f("cardMargin",    cardMargin);
			f("cardSpan",      cardSpan);
			f("cardY",         cardY);
			f("cardHover",     cardHover);
			f("stageTextSize", stageTextSize);
			f("stageTextY",    stageTextY);
			f("medalSize",     medalSize);
			f("medalSpan",     medalSpan);
			f("medalY",        medalY);
			f("medalEmpty",    medalEmpty);
			f("clearSize",     clearSize);
			f("clearY",        clearY);
			f("clearColor",    clearColor);
			f("backSize",      backSize);
			f("backTextSize",  backTextSize);
			f("backPos",       backPos);
			f("backHover",     backHover);
		}
	};
	Params m_p;

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 実行時の状態
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	std::shared_ptr<KdTexture> m_black = nullptr;   // 後ろを暗くする幕
	std::shared_ptr<KdTexture> m_title = nullptr;
	std::shared_ptr<KdTexture> m_card = nullptr;
	std::shared_ptr<KdTexture> m_medal = nullptr;
	std::shared_ptr<KdTexture> m_cleared = nullptr;
	std::shared_ptr<KdTexture> m_btnPlate = nullptr;
	std::shared_ptr<KdTexture> m_btnBack = nullptr;
	std::array<std::shared_ptr<KdTexture>, kStageMax> m_stageText = {};

	// 配置データから数えた枚数。
	std::array<int, kStageMax> m_medalTotal = {};

	float m_time = 0.0f;       // 出てからの経過フレーム

	Result m_result = Result::None;
	bool   m_active = true;

	// 前フレームにカーソルが乗っていたもの。
	// 0〜3がカード、4が戻るボタン、-1はどれでもない
	int    m_hovered = -1;
	int    m_stage = 0;
};

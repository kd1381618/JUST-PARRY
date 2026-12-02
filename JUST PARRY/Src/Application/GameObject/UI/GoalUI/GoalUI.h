#pragma once

// ゴール画面。
class GoalUI : public KdGameObject
{
public:
	GoalUI() = default;
	~GoalUI()override = default;

	void Init()override;
	void Update()override;
	void DrawSprite()override;

	// 何枚中何枚取ったか。GameSceneが渡す
	void SetMedal(int taken, int total) { m_taken = taken; m_total = total; }

	// 押されたボタン。GameSceneが見て次の行き先を決める
	enum class Result { None, NextStage, StageSelect };
	Result GetResult()const { return m_result; }

	// ---- 調整値(ParamEditorから呼ばれる) ----
	const char* GetParamName()const override { return "GoalUI"; }
	bool ShowParamGui()override { return ParamIO::ShowGui(m_p, "GoalUI"); }
	void ReloadParams()override { ParamIO::Load(m_p, "GoalUI"); }

private:

	// マウスがその矩形の上にあるか。中心原点の座標で見る
	bool IsHover(const Math::Vector2& center, const Math::Vector2& size)const;

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 調整値
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	struct Params
	{
		// ---- 出現 ----
		float appearFrames = 12.0f;   // 板が出きるまでのフレーム数
		float appearScale = 0.90f;    // 出始めの大きさ(1.0で等倍)
		float medalDelay = 8.0f;      // メダルが1枚ずつ遅れて出る間隔
		float overlayAlpha = 0.60f;   // 後ろを暗くする濃さ

		// ---- 文字の影 ----
		Math::Vector2 shadowOffset = { 4.0f, -5.0f };
		Math::Color   shadowColor = { 0.0f, 0.0f, 0.0f, 0.65f };

		// ---- 板 ----
		Math::Vector2 panelSize = { 720.0f, 520.0f };
		// 板の角として扱う幅(9スライス)。
		Math::Vector2 panelMargin = { 90.0f, 72.0f };
		Math::Vector2 panelPos = { 0.0f, 0.0f };

		// ---- 見出し ----
		float clearHeight = 70.0f;      // 幅は元絵(1046x140)の比から出る
		Math::Vector2 clearPos = { 0.0f, 155.0f };

		// ---- メダル ----
		float medalSize = 120.0f;    // 1枚の大きさ
		float medalSpan = 135.0f;    // 並べる間隔
		float medalY = 35.0f;        // 高さ
		// 取っていないメダルの色。
		Math::Color medalEmpty = { 0.22f, 0.22f, 0.26f, 1.0f };

		// ---- ボタン ----
		// 板と文字で大きさが別。文字だけだと押せるものに見えない
		Math::Vector2 btnSize = { 360.0f, 66.0f };
		float btnTextHeight = 40.0f;    // ゲームオーバー画面と同じ高さ
		Math::Vector2 btnNextPos = { 0.0f, -75.0f };
		Math::Vector2 btnSelectPos = { 0.0f, -155.0f };
		// カーソルが乗っている時の色。乗っていない時は白のまま
		Math::Color btnHover = { 1.0f, 0.9f, 0.4f, 1.0f };

		// 読み書きの対象。JSONもImGuiもこの一覧を通る
		template<class F> void Each(F f)
		{
			f("appearFrames",  appearFrames);
			f("appearScale",   appearScale);
			f("medalDelay",    medalDelay);
			f("overlayAlpha",  overlayAlpha);
			f("shadowOffset",  shadowOffset);
			f("shadowColor",   shadowColor);
			f("panelSize",    panelSize);
			f("panelMargin",  panelMargin);
			f("panelPos",     panelPos);
			f("clearHeight",  clearHeight);
			f("clearPos",     clearPos);
			f("medalSize",    medalSize);
			f("medalSpan",    medalSpan);
			f("medalY",       medalY);
			f("medalEmpty",   medalEmpty);
			f("btnSize",      btnSize);
			f("btnTextHeight", btnTextHeight);
			f("btnNextPos",   btnNextPos);
			f("btnSelectPos", btnSelectPos);
			f("btnHover",     btnHover);
		}
	};
	Params m_p;

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 実行時の状態
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 影付きで文字を描く。影は同じ絵を少しずらして暗く描くだけ。
	void DrawTextWithShadow(const std::shared_ptr<KdTexture>& tex,
		const Math::Vector2& pos, float height, const Math::Color& col)const;

	std::shared_ptr<KdTexture> m_black = nullptr;   // 後ろを暗くする幕
	std::shared_ptr<KdTexture> m_panel = nullptr;
	std::shared_ptr<KdTexture> m_clear = nullptr;
	std::shared_ptr<KdTexture> m_medal = nullptr;
	std::shared_ptr<KdTexture> m_btnPlate = nullptr;   // ボタンの板
	std::shared_ptr<KdTexture> m_btnNext = nullptr;
	std::shared_ptr<KdTexture> m_btnSelect = nullptr;

	int m_taken = 0;
	int m_total = 0;

	float m_time = 0.0f;       // 出てからの経過フレーム
	int   m_shownMedal = 0;    // もう出したメダルの枚数(音を1回だけ鳴らすため)

	Result m_result = Result::None;
};

#pragma once

class GameOverUI :public KdGameObject
{
public:
	GameOverUI()= default;
	~GameOverUI()override { if (m_se) { m_se->Stop(); } };

	void Init()override;
	void Update()override;
	void DrawSprite()override;

	// 押されたボタン
	enum class Result { None, Retry, StageSelect };
	Result GetResult()const { return m_result; }

	enum class FailedKind { Slash, Shot,Sink };
	void SetKind(FailedKind k) { m_kind = k; }

	// 斬られる演出が終わってボタンが押せるようになったか。
	bool IsButtonReady()const { return m_animDone; }

	// カーソルを置く位置(スプライト座標)。
	Math::Vector2 GetCursorPos()const { return m_p.btnRetryPos + m_p.cursorOffset; }

	// ---- 調整値(ParamEditorから呼ばれる) ----
	const char* GetParamName()const override { return "GameOverUI"; }
	bool ShowParamGui()override { return ParamIO::ShowGui(m_p, "GameOverUI"); }
	void ReloadParams()override { ParamIO::Load(m_p, "GameOverUI"); }

private:

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 調整値
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	struct Params
	{
		// ---- 描画元の切り出し範囲(テクスチャの実寸) ----
		Math::Rectangle backRc = { 0,0,1280,720 };
		Math::Rectangle parryTextRc = { 0,0,640,260 };
		Math::Rectangle flashRc = { 0,0,512,512 };

		// ---- 色 ----
		Math::Color backColor = { 1, 1, 1, 0.8f };
		Math::Color flashColor = { 1,1,1,1 };

		// ---- ボタン ----
		Math::Vector2 btnSize = { 360.0f, 66.0f };

		// 文字は高さだけ決めて、幅は元絵の比から出す。
		float btnTextHeight = 40.0f;
		Math::Vector2 btnRetryPos = { 0.0f, -175.0f };
		Math::Vector2 btnSelectPos = { 0.0f, -255.0f };
		Math::Color btnHover = { 1.0f, 0.9f, 0.4f, 1.0f };
		Math::Vector2 shadowOffset = { 3.0f, -3.0f };
		Math::Color shadowColor = { 0.0f, 0.0f, 0.0f, 0.55f };

		// カーソルをRETRYボタンの中心からどれだけずらして置くか。
		Math::Vector2 cursorOffset = { 0.0f, 0.0f };

		//アニメーション速度
		float slashAnimSpeed = 1.0f;
		float shotAnimSpeed = 0.33f;
		float sinkAnimSpeed = 0.25f;

		Math::Color sinkParryColor = { 0.56f, 0.86f, 0.96f, 1.0f };

		float dustFlow = 0.7f;
		float bubbleFlow = 2.4f;

		int dustTile = 420;
		int bubbleTile = 430;

		Math::Color dustColor = { 1, 1, 1, 0.30f };
		Math::Color bubbleColor = { 1, 1, 1, 0.32f };

		// 読み書きの対象。JSONもImGuiもこの一覧を通る。
		// フィールドを足したらここにも1行足す(並んでいない値は対象外)
		template<class F> void Each(F f)
		{
			f("backRc", backRc);
			f("parryTextRc", parryTextRc);
			f("flashRc", flashRc);
			f("backColor", backColor);
			f("flashColor", flashColor);
			f("btnSize",      btnSize);
			f("btnTextHeight", btnTextHeight);
			f("btnRetryPos",  btnRetryPos);
			f("btnSelectPos", btnSelectPos);
			f("btnHover",     btnHover);
			f("shadowOffset", shadowOffset);
			f("shadowColor",  shadowColor);
			f("cursorOffset", cursorOffset);
			f("slashAnimSpeed", slashAnimSpeed);
			f("shotAnimSpeed", shotAnimSpeed);
			f("sinkAnimSpeed", sinkAnimSpeed);
			f("sinkParryColor", sinkParryColor);
			f("dustFlow", dustFlow);
			f("bubbleFlow", bubbleFlow);
			f("dustTile", dustTile);
			f("bubbleTile", bubbleTile);
			f("dustColor", dustColor);
			f("bubbleColor", bubbleColor);
		}
	};
	Params m_p;

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 実行時の状態
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	KdUVAnimationData m_uvData;   // コマ範囲の定義を貯める箱
	KdUVAnimator      m_uvAnim;   // 再生機(今どのコマか管理)

	std::shared_ptr<KdTexture> m_back = nullptr;
	std::shared_ptr<KdTexture> m_parryText = nullptr;
	std::shared_ptr<KdTexture> m_failedSlash = nullptr;
	std::shared_ptr<KdTexture> m_failedShot = nullptr;
	std::shared_ptr<KdTexture> m_flash = nullptr;
	//---- 水没 ----
	std::shared_ptr<KdTexture> m_failedSink = nullptr;
	std::shared_ptr<KdTexture> m_waterBack = nullptr;
	std::shared_ptr<KdTexture> m_waterDust = nullptr;
	std::shared_ptr<KdTexture> m_waterBubble = nullptr;

	// ---- ボタン ----
	std::shared_ptr<KdTexture> m_btnPlate = nullptr;    // ゴール画面と同じ板
	std::shared_ptr<KdTexture> m_btnRetry = nullptr;
	std::shared_ptr<KdTexture> m_btnSelect = nullptr;

	bool IsHover(const Math::Vector2& center, const Math::Vector2& size)const;
	// 高さだけ指定して描く。幅は元絵の縦横比から出す
	void DrawTextWithShadow(const std::shared_ptr<KdTexture>& tex,
		const Math::Vector2& pos, float height, const Math::Color& col)const;
	void DrawWater()const;
	void DrawTiled(const std::shared_ptr<KdTexture>& tex, int size,
		float ox, float oy, const Math::Color& col)const;

	const std::shared_ptr<KdTexture>& FailedTex()const;
	float AnimSpeed()const;

	// FAILEDのコマ位置。
	Math::Rectangle m_failedrc = {};

	enum class Phase{Parry,Failed};
	Phase m_phase = Phase::Parry;
	FailedKind m_kind = FailedKind::Slash;

	bool m_animDone = false;//アニメが終わったか
	bool m_sinkLooping = false;//ループへ切り替え済みか
	int m_prevFrame = -1;

	Result m_result = Result::None;
	float m_time = 0;
	float m_waterT = 0.0f;

	float m_flashAlpha = 0.0f;
	bool  m_flashFired = false;
	std::shared_ptr<KdSoundInstance> m_se = nullptr;
};

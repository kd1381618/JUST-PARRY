#pragma once

class Player;

// チュートリアルウィンドウ。
// 2種類ある。
class TutorialUI : public KdGameObject
{
public:
	TutorialUI() = default;
	~TutorialUI()override = default;

	void Init()override;
	void Update()override;
	void DrawSprite()override;

	void SetTarget(const std::shared_ptr<Player>& p) { m_wpPlayer = p; }

	// ---- 調整値(ParamEditorから呼ばれる) ----
	const char* GetParamName()const override { return "TutorialUI"; }
	bool ShowParamGui()override { return ParamIO::ShowGui(m_p, "TutorialUI"); }
	void ReloadParams()override { ParamIO::Load(m_p, "TutorialUI"); }

private:

	// 教える内容。
	enum Topic
	{
		Move, ParryInfo, Parry, Jump, MedalInfo,   // 1面
		NinjaInfo,                                 // 2面
		BladeInfo, GunnerInfo,                     // 3面
		RocketInfo,                               // 4面
		TopicNum
	};

	// 窓の種類
	enum Kind { KeyWindow, InfoWindow };

	// 話題ごとの決まりごと。enum Topic と同じ並びで持つ。
	struct TopicDef
	{
		Kind        kind;      // 操作窓か説明窓か
		const char* closeKey;  // これを押すと閉じる
		const char* closeKey2; // 2つ目(左右移動のみ)。無ければ nullptr
	};
	static constexpr TopicDef kTopics[TopicNum] =
	{
		// 押させるキーが無いものは説明窓。
		{ KeyWindow,  "Left",   "Right"  },   // Move
		{ InfoWindow, "MouseL", nullptr  },   // ParryInfo
		{ KeyWindow,  "MouseL", nullptr  },   // Parry
		{ KeyWindow,  "Space",  nullptr  },   // Jump
		{ InfoWindow, "MouseL", nullptr  },   // MedalInfo
		{ InfoWindow, "MouseL", nullptr  },   // NinjaInfo
		{ InfoWindow, "MouseL", nullptr  },   // BladeInfo
		{ InfoWindow, "MouseL", nullptr  },   // GunnerInfo
		{ InfoWindow, "MouseL", nullptr  },   // RocketInfo
	};

	static Kind KindOf(int topic) { return kTopics[topic].kind; }

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 調整値
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	struct Params
	{
		// どの面で出すか。話題ごとに持つ。
		int stage[TopicNum] =
		{
			1,   // Move
			1,   // ParryInfo
			1,   // Parry
			1,   // Jump
			1,   // MedalInfo
			2,   // NinjaInfo    
			3,   // BladeInfo    
			3,   // GunnerInfo   
			4,   // RocketInfo  
		};

		// 出す位置(進行方向の距離)。
		float at[TopicNum] =
		{
			 10.0f,   // Move         
			 16.0f,   // ParryInfo    
			 24.0f,   // Parry        
			 50.0f,   // Jump
			118.0f,   // MedalInfo    
			 50.0f,   // NinjaInfo    
			 24.0f,   // BladeInfo    
			114.0f,   // GunnerInfo   
			  8.0f,   // RocketInfo  
		};

		// ---- 操作窓 ----
		Math::Vector2 panelSize = { 460.0f, 300.0f };
		// 板の角として扱う幅(9スライス)。
		Math::Vector2 panelMargin = { 90.0f, 72.0f };

		// ---- 窓を出す位置 ----
		Math::Vector2 screenMargin = { 24.0f, 24.0f };
		// その中心からのずらし量。微調整用
		Math::Vector2 panelPos = { 0.0f, 0.0f };
		float appearFrames = 10.0f;   // 出きるまで
		float appearScale = 0.9f;

		// キーの絵。ドット絵なので整数倍が望ましい
		float keyScale = 3.0f;
		float mouseSize = 96.0f;
		float keyY = 35.0f;           // パネル中心からの高さ

		// 見出しの文字。
		Math::Vector2 textSize = { 200.0f, 59.0f };
		float textY = -40.0f;

		// 「押してみよう」
		float pressTextHeight = 24.0f;   // 元絵は 143x30
		float pressTextY = -96.0f;       // 見出しの下
		float pressDepth = 5.0f;         // キーが沈む深さ(px)。点滅と同じ周期で動く

		// ---- 説明窓 ----
		Math::Vector2 infoPanelSize = { 460.0f, 390.0f };
		float infoHeadY = 140.0f;        // 見出し
		float infoHeadHeight = 40.0f;
		Math::Vector2 shotSize = { 212.0f, 146.0f };   // 写真。元絵は488x336
		float shotY = 32.0f;
		float line1Y = -62.0f;           // 文章
		float line2Y = -96.0f;
		// 文章の高さ。
		float lineHeight = 24.0f;

		// 「クリックで閉じる」の合図。
		float clickHintSize = 28.0f;     // マウスの絵
		float clickTextHeight = 16.0f;   // 元絵は 194x30
		float clickHintGap = 10.0f;      // 絵と文字の間
		float clickHintY = -133.0f;      // パネル中心からの高さ

		// 入力待ちの点滅
		float hintBlink = 60.0f;      // 周期
		float hintMinAlpha = 0.45f;   // 一番薄くなった時の濃さ

		// 出てから入力を受け付けるまで。
		// 0だと、出た瞬間の押しっぱなしで即閉じてしまう
		float inputDelay = 20.0f;

		// 読み書きの対象。JSONもImGuiもこの一覧を通る
		template<class F> void Each(F f)
		{
			f("stageMove",      stage[Move]);
			f("stageParryInfo", stage[ParryInfo]);
			f("stageParry",     stage[Parry]);
			f("stageJump",      stage[Jump]);
			f("stageMedal",     stage[MedalInfo]);
			f("stageNinja",     stage[NinjaInfo]);
			f("stageBlade",     stage[BladeInfo]);
			f("stageGunner",    stage[GunnerInfo]);
			f("stageRocket",   stage[RocketInfo]);
			f("atMove",         at[Move]);
			f("atParryInfo",    at[ParryInfo]);
			f("atParry",        at[Parry]);
			f("atJump",         at[Jump]);
			f("atMedal",        at[MedalInfo]);
			f("atNinja",        at[NinjaInfo]);
			f("atBlade",        at[BladeInfo]);
			f("atGunner",       at[GunnerInfo]);
			f("atRocket",      at[RocketInfo]);
			f("panelSize",      panelSize);
			f("panelMargin",    panelMargin);
			f("screenMargin",   screenMargin);
			f("panelPos",       panelPos);
			f("appearFrames",   appearFrames);
			f("appearScale",    appearScale);
			f("keyScale",       keyScale);
			f("mouseSize",      mouseSize);
			f("keyY",           keyY);
			f("textSize",       textSize);
			f("textY",          textY);
			f("pressTextHeight", pressTextHeight);
			f("pressTextY",     pressTextY);
			f("pressDepth",     pressDepth);
			f("infoPanelSize",  infoPanelSize);
			f("infoHeadY",      infoHeadY);
			f("infoHeadHeight", infoHeadHeight);
			f("shotSize",       shotSize);
			f("shotY",          shotY);
			f("line1Y",         line1Y);
			f("line2Y",         line2Y);
			f("lineHeight",     lineHeight);
			f("clickHintSize",  clickHintSize);
			f("clickTextHeight", clickTextHeight);
			f("clickHintGap",   clickHintGap);
			f("clickHintY",     clickHintY);
			f("hintBlink",      hintBlink);
			f("hintMinAlpha",   hintMinAlpha);
			f("inputDelay",     inputDelay);
		}
	};
	Params m_p;

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 実行時の状態
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	float AtOf(int topic)const;      // その話題を出す距離
	int   StageOf(int topic)const;   // その話題を出す面
	bool  IsCloseInput(int topic)const;   // 閉じる入力が来たか

	// ---- Update の中身 ----
	bool  UpdateUnfreezeWait();           // 動かし直す待ち。trueならこのフレームは終わり
	void  UpdateShownWindow(int stage);   // 出ている窓を閉じるか見る
	void  TryOpenNext(const Player& player, int stage);  // 次に出すものを探す
	void  Open(int topic);
	void  Close();        // すぐ動かし直す
	void  CloseByClick(); // 1フレーム遅らせて動かし直す(クリックを食わせない)
	void  Unfreeze();     // 止めていたものを動かし直す

	// 出てからの経過に応じた点滅の濃さ
	float BlinkAlpha()const;

	// キーが沈む量(px)。点滅と同じ波を使うので、光りながら沈む
	float PressOffset()const;

	// 窓の中心。板の大きさから、画面の右上に寄せた位置を出す
	Math::Vector2 PanelCenter(const Math::Vector2& panelSize)const;

	// 見出しなど、元絵の比率を保ったまま高さだけ指定して描く
	void DrawFit(const std::shared_ptr<KdTexture>& tex, float cx, float cy,
		float height, const Math::Color& col)const;

	// ---- DrawSprite の中身 ----
	// 板を描くところまでは共通で、中身だけ窓の種類で分かれる。
	// 引数の c はどれも窓の中心
	void DrawInfoWindow(const Math::Vector2& c);   // 写真と文章の窓
	void DrawKeyWindow(const Math::Vector2& c);    // キーを押させる窓
	void DrawKeyIcon(const Math::Vector2& c, float ky, const Math::Color& col);
	void DrawClickHint(const Math::Vector2& c);    // 「クリックで閉じる」

	std::weak_ptr<Player> m_wpPlayer;

	std::shared_ptr<KdTexture> m_panel = nullptr;
	std::shared_ptr<KdTexture> m_text[TopicNum] = {};    // 見出し
	std::shared_ptr<KdTexture> m_line1[TopicNum] = {};   // 説明窓の文章
	std::shared_ptr<KdTexture> m_line2[TopicNum] = {};
	std::shared_ptr<KdTexture> m_shot[TopicNum] = {};    // 説明窓の写真
	std::shared_ptr<KdTexture> m_keyA = nullptr;
	std::shared_ptr<KdTexture> m_keyD = nullptr;
	std::shared_ptr<KdTexture> m_keySpace = nullptr;
	std::shared_ptr<KdTexture> m_mouse = nullptr;
	std::shared_ptr<KdTexture> m_pressText = nullptr;   // 「押してみよう」
	std::shared_ptr<KdTexture> m_clickText = nullptr;   // 「クリックで閉じる」

	int   m_unfreezeWait = 0;        // 動かし直すまでの残りフレーム
	int   m_topic = -1;              // 今出しているもの。-1なら出ていない
	float m_time = 0.0f;             // 出てからの経過
	bool  m_done[TopicNum] = {};     // もう見せたか。1ステージに1回だけ
};

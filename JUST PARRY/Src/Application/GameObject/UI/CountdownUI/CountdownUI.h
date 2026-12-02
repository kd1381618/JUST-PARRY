#pragma once

class Player;

// 開始前のカウント表示。3・2・1・GO を順に出す。
//
// 残り時間はプレイヤーが持っている(State::Wait)。
class CountdownUI : public KdGameObject
{
public:
	CountdownUI() = default;
	~CountdownUI()override = default;

	void Init()override;
	void Update()override;
	void DrawSprite()override;

	void SetTarget(const std::shared_ptr<Player>& p) { m_wpPlayer = p; }

	// ---- 調整値(ParamEditorから呼ばれる) ----
	const char* GetParamName()const override { return "CountdownUI"; }
	bool ShowParamGui()override { return ParamIO::ShowGui(m_p, "CountdownUI"); }
	void ReloadParams()override { ParamIO::Load(m_p, "CountdownUI"); }

private:

	static constexpr int kStepNum = 4;   // 3・2・1・GO

	// 待機が始まってからの経過フレーム。
	// プレイヤーからは「残り」が来るので、全体から引いて経過に直す。
	int Passed(int left)const { return m_p.stepFrames * kStepNum - left; }

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 調整値
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	struct Params
	{
		// 1つあたりのフレーム数。
		int   stepFrames = 30;

		float height = 150.0f;        // 画面に出す高さ(px)。幅は元絵の比率から決める
		Math::Vector2 pos = { 0.0f, 60.0f };

		// 出た直後だけ大きく見せて、縮みながら定位置に落ち着く
		float popScale = 1.6f;
		// 最後の方で薄くなり始める割合(0.6なら残り40%から消え始める)
		float fadeStart = 0.55f;

		// 文字の影
		Math::Vector2 shadowOffset = { 5.0f, -6.0f };
		Math::Color   shadowColor = { 0.0f, 0.0f, 0.0f, 0.7f };

		// 3・2・1 と GO! で音が別なので、音量も別に持つ
		float seVolume = 0.7f;      // 3・2・1
		float goVolume = 0.9f;      // GO!

		// 読み書きの対象。JSONもImGuiもこの一覧を通る
		template<class F> void Each(F f)
		{
			f("stepFrames",   stepFrames);
			f("height",       height);
			f("pos",          pos);
			f("popScale",     popScale);
			f("fadeStart",    fadeStart);
			f("shadowOffset", shadowOffset);
			f("shadowColor",  shadowColor);
			f("seVolume",     seVolume);
			f("goVolume",     goVolume);
		}
	};
	Params m_p;

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 実行時の状態
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	std::weak_ptr<Player> m_wpPlayer;

	// 0=「3」 1=「2」 2=「1」 3=「GO!」
	std::array<std::shared_ptr<KdTexture>, kStepNum> m_tex = {};
	// 今出している番号。変わった時だけ音を鳴らすために覚えておく
	int m_shownStep = -1;
};

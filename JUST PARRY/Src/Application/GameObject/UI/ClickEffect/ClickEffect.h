#pragma once

// クリックした場所に出る弾けるエフェクト。
class ClickEffect : public KdGameObject
{
public:
	ClickEffect() = default;
	~ClickEffect()override = default;

	void Init()override;
	void Update()override;
	void DrawSprite()override;

	// ---- 調整値(ParamEditorから呼ばれる) ----
	const char* GetParamName()const override { return "ClickEffect"; }
	bool ShowParamGui()override { return ParamIO::ShowGui(m_p, "ClickEffect"); }
	void ReloadParams()override { ParamIO::Load(m_p, "ClickEffect"); }

private:

	// 元絵は 672x96。96x96 が横に7コマ並んでいる
	static constexpr int kCell = 96;
	static constexpr int kFrames = 7;
	// 同時に出せる数。連打した時に古いものから消える
	static constexpr int kMax = 5;

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 調整値
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	struct Params
	{
		float size = 80.0f;        // 画面に出す大きさ(px)
		float frameSpan = 2.5f;     // 1コマあたりのフレーム数。小さいほど速い
		float growth = 0.35f;       // 最後までにどれだけ大きくなるか(0で等倍のまま)
		float fadeStart = 0.6f;     // この割合を過ぎたら薄くなり始める

		// クリック音の大きさ。
		float seVolume = 0.4f;

		// 読み書きの対象。JSONもImGuiもこの一覧を通る
		template<class F> void Each(F f)
		{
			f("size",       size);
			f("frameSpan",  frameSpan);
			f("growth",     growth);
			f("fadeStart",  fadeStart);
			f("seVolume",   seVolume);
		}
	};
	Params m_p;

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 実行時の状態
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	struct One
	{
		Math::Vector2 pos = {};
		float time = -1.0f;        // 0未満なら空き
	};
	One m_list[kMax] = {};

	std::shared_ptr<KdTexture> m_tex = nullptr;
};

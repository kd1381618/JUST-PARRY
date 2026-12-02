#pragma once

class CameraBase;

// 画面左上に出す、メダルの取得状況。
class MedalUI : public KdGameObject
{
public:
	MedalUI() = default;
	~MedalUI()override = default;

	void Init()override;
	void Update()override;
	void DrawSprite()override;

	// 世界座標を画面座標に直すのに使う
	void SetCamera(const std::shared_ptr<CameraBase>& camera) { m_wpCamera = camera; }
	// このステージのメダルの総数(ObjectEditorが数える)
	void SetTotal(int total) { m_total = total; }

	// メダルを取った時に GameScene から呼ばれる。
	// worldPos は置いてあった場所で、飛び始める位置に使う
	void OnTaken(const Math::Vector3& worldPos);

	// ---- 調整値(ParamEditorから呼ばれる) ----
	const char* GetParamName()const override { return "MedalUI"; }
	bool ShowParamGui()override { return ParamIO::ShowGui(m_p, "MedalUI"); }
	void ReloadParams()override { ParamIO::Load(m_p, "MedalUI"); }

private:

	// index番目のスロットの中心
	Math::Vector2 SlotPos(int index)const;
	// 飛んでいる1枚を飛び先に着かせる(光らせる)
	void Arrive();

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 調整値
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	struct Params
	{
		// 1枚目の中心
		Math::Vector2 hudPos = { -536.0f, 312.0f };
		float slotSize = 48.0f;      // 1枚の大きさ
		float slotSpan = 56.0f;      // 並べる間隔

		// まだ取っていないスロットの色。
		Math::Color emptyColor = { 0.22f, 0.22f, 0.26f, 1.0f };

		// ---- 取った時に飛んでくる1枚 ----
		float startSize = 90.0f;     // 出始めの大きさ。着くとslotSizeまで縮む
		float flyFrames = 28.0f;     // 飛びきるまでのフレーム数

		// 着いた瞬間、スロットを一瞬だけ大きくして戻す(ポンと光る)
		float popScale = 1.6f;
		float popFrames = 12.0f;

		// 読み書きの対象。JSONもImGuiもこの一覧を通る
		template<class F> void Each(F f)
		{
			f("hudPos",     hudPos);
			f("slotSize",   slotSize);
			f("slotSpan",   slotSpan);
			f("emptyColor", emptyColor);
			f("startSize",  startSize);
			f("flyFrames",  flyFrames);
			f("popScale",   popScale);
			f("popFrames",  popFrames);
		}
	};
	Params m_p;

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 実行時の状態
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	std::weak_ptr<CameraBase>  m_wpCamera;
	std::shared_ptr<KdTexture> m_medal = nullptr;

	int m_total = 0;   // このステージの総数
	int m_lit = 0;     // もう光っているスロットの数

	// 飛んでいる1枚。
	bool  m_flying = false;
	int   m_flyTarget = 0;                        // 飛び先のスロット番号
	float m_flyTime = 0.0f;
	Math::Vector2 m_flyFrom = Math::Vector2::Zero;

	// 着いた後の「光る」演出。負なら出ていない
	float m_popTime = -1.0f;
	int   m_popSlot = 0;
};

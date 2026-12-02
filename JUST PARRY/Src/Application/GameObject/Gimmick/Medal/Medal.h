#pragma once

// 集めるメダル。取らなくても先へ進める。
//
// 取ったかどうかはシーン(GameScene)が覚える。
//クリア時にGameDataに保存
class Medal : public KdGameObject
{
public:
	Medal() = default;
	~Medal()override = default;

	void Init()override;
	void Update()override;
	void DrawLit()override;

	void SetTarget(const std::shared_ptr<KdGameObject>& t) { m_wpTarget = t; }
	void SetPos(const Math::Vector3& pos)override { m_pos = pos; }

	// 編集できるのは位置だけ。向きは回っているので意味がない
	int GetEditParams()const override { return 0; }

	// ---- 調整値(ParamEditorから呼ばれる) ----
	const char* GetParamName()const override { return "Medal"; }
	bool ShowParamGui()override { return ParamIO::ShowGui(m_p, "Medal"); }
	void ReloadParams()override { ParamIO::Load(m_p, "Medal"); }

private:

	void PlayGetEffect()const;

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 調整値
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	struct Params
	{
		float pickRadius = 1.0f;    // これより近づいたら取得。見た目より広めに取る
		float spinSpeed = 2.0f;     // 回る速さ(度/フレーム)
		float bobHeight = 0.15f;    // 上下に揺れる幅(m)
		float bobCycle = 90.0f;     // 上下1往復のフレーム数
		float getEffectSize = 0.4f;    // 大きさ
		float getEffectSpeed = 1.8f;   // 再生速度(大きいほど早く消える)

		// 読み書きの対象。JSONもImGuiもこの一覧を通る
		template<class F> void Each(F f)
		{
			f("pickRadius", pickRadius);
			f("spinSpeed",  spinSpeed);
			f("bobHeight",  bobHeight);
			f("bobCycle",   bobCycle);
			f("getEffectSize", getEffectSize);
			f("getEffectSpeed", getEffectSpeed);
		}
	};
	Params m_p;

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 実行時の状態
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	std::shared_ptr<KdModelData> m_model = nullptr;
	std::weak_ptr<KdGameObject>  m_wpTarget;

	Math::Vector3 m_pos = Math::Vector3::Zero;
	float m_angle = 0.0f;   // 今の回転角(度)
	float m_time = 0.0f;    // 上下の揺れに使う経過フレーム
};

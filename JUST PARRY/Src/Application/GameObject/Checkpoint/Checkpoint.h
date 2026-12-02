#pragma once
#include"../../ParamIO.h"

// チェックポイント。
class Checkpoint : public KdGameObject
{
public:
	Checkpoint() {}
	~Checkpoint()override {}

	void Init()override;
	void Update()override;
	void DrawBright()override;

	void SetTarget(const std::shared_ptr<KdGameObject>& target) { m_wpTarget = target; }
	void SetPos(const Math::Vector3& pos)override { m_pos = pos; }
	void SetBaseSize(const Math::Vector3& half)override { m_size = half; }

	// 向きは持たない。自動走行は常に -Z なので、膜は正面を向けて固定
	int GetEditParams()const override { return EditSize; }

	// ---- 調整値(ParamEditorから呼ばれる) ----
	const char* GetParamName()const override { return "Checkpoint"; }
	bool ShowParamGui()override { return ParamIO::ShowGui(m_p, "Checkpoint"); }
	void ReloadParams()override { ParamIO::Load(m_p, "Checkpoint"); }

private:

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 調整値
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	struct Params
	{
		// 膜の強さ。DrawBright は加算なので、ここを下げると明るさがそのまま下がる。
		// 上げすぎるとブルームが重なって足元が白飛びする
		float strength = 0.20f;

		// 読み書きの対象。JSONもImGuiもこの一覧を通る
		template<class F> void Each(F f)
		{
			f("strength", strength);
		}
	};
	Params m_p;

	std::weak_ptr<KdGameObject>      m_wpTarget;
	std::shared_ptr<KdSquarePolygon> m_gate;      // 光の膜

	Math::Vector3 m_pos  = { 0, 0, 0 };
	Math::Vector3 m_size = { 5.0f, 3.0f, 1.0f };  // 半分。幅10m・高さ6m・奥行き2m
	bool m_passed = false;
};

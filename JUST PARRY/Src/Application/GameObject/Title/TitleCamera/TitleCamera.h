#pragma once
#include "../../Camera/CameraBase.h"

// タイトル画面のカメラ。
// 構図の中心を斜め上から見下ろしながら、ゆっくり周回する
class TitleCamera : public CameraBase
{
public:
	TitleCamera() = default;
	~TitleCamera()override = default;

	void Init()override;
	void PostUpdate()override;

	// 見る中心。TitleStageから渡す
	void SetCenter(const Math::Vector3& c) { m_center = c; }

	// ---- 調整値(ParamEditorから呼ばれる) ----
	const char* GetParamName()const override { return "TitleCamera"; }
	bool ShowParamGui()override { return ParamIO::ShowGui(m_p, "TitleCamera"); }
	void ReloadParams()override { ParamIO::Load(m_p, "TitleCamera"); }

private:

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 調整値
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	struct Params
	{
		float radius = 6.5f;        // 中心からの水平距離
		float height = 5.0f;        // 中心より何m上から見下ろすか
		float orbitSpeed = 0.15f;   // 度/フレーム(0.15なら一周40秒)
		float startAngle = 0.0f;    // 開始角度(度)
		// 見る先を構図の中心より上にずらす量。
		// 上を見るほど3体が画面の下に下がるので、上half分をロゴに空けられる
		float lookUp = 0.8f;

		template<class F> void Each(F f)
		{
			f("radius",     radius);
			f("height",     height);
			f("orbitSpeed", orbitSpeed);
			f("startAngle", startAngle);
			f("lookUp",     lookUp);
		}
	};
	Params m_p;

	Math::Vector3 m_center = { 0.0f, 0.9f, 0.0f };
	float m_angle = 0.0f;   // 今の角度(度)
};

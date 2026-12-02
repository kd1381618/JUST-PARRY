#pragma once

// ステージの空気感(フォグ)。
class Fog : public KdGameObject
{
public:

	Fog() = default;
	~Fog()override = default;

	// ステージ番号から既定の色を決める。
	// JSONがあればそちらで上書きされる
	void SetStage(int stageNum)
	{
		// Sky1〜4 の地平線あたりの色。
		static const std::array<Math::Vector3, 4> kSkyColor =
		{ {
			{ 0.580f, 0.710f, 0.886f },   // 1面 昼の青
			{ 0.826f, 0.654f, 0.597f },   // 2面 夕暮れの橙
			{ 0.352f, 0.235f, 0.341f },   // 3面 紫の薄暮
			{ 0.061f, 0.088f, 0.185f },   // 4面 夜の紺
		} };

		const int i = std::clamp(stageNum - 1, 0, 3);
		m_p.distColor = kSkyColor[i];
		m_p.heightColor = kSkyColor[i];

		m_paramName = std::format("Fog{}", i + 1);
	}

	void Init()override
	{
		// 色を決めた後に読むので、JSONに値があればそれが勝つ
		ParamIO::Load(m_p, m_paramName);
		Apply();
	}

	// 毎フレーム掛け直す。
	// ParamEditorで動かした値がその場で効くようにするため
	void Update()override { Apply(); }

	// 今フォグが効いているか。
	static bool IsDistanceOn() { return s_distOn; }
	static bool IsHeightOn() { return s_heightOn; }

	// ---- 調整値(ParamEditorから呼ばれる) ----
	const char* GetParamName()const override { return m_paramName.c_str(); }
	bool ShowParamGui()override { return ParamIO::ShowGui(m_p, m_paramName.c_str()); }
	void ReloadParams()override { ParamIO::Load(m_p, m_paramName); }

private:

	// 読み書きするJSONの名前。SetStage が面ごとに決める
	std::string m_paramName = "Fog1";

	void Apply()const
	{
		KdAmbientController& amb = KdShaderManager::Instance().WorkAmbientController();

		amb.SetDistanceFog(m_p.distColor, m_p.distDensity);
		amb.SetheightFog(m_p.heightColor, m_p.heightTop, m_p.heightBottom, m_p.heightBegin);
		amb.SetFogEnable(m_p.distEnable, m_p.heightEnable);

		s_distOn = m_p.distEnable;
		s_heightOn = m_p.heightEnable;
	}

	// 空のドームが「戻す先」を知るために見る
	static inline bool s_distOn = false;
	static inline bool s_heightOn = false;

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 調整値
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	struct Params
	{
		// ---- 距離フォグ ----
		bool distEnable = true;
		Math::Vector3 distColor = { 0.580f, 0.710f, 0.886f };   // SetStageが上書きする

		// 濃さ。
		float distDensity = 0.0006f;

		// ---- 高さフォグ ----
		bool heightEnable = false;
		Math::Vector3 heightColor = { 0.580f, 0.710f, 0.886f };
		float heightTop = -2.0f;      // ここから下が霞み始める
		float heightBottom = -30.0f;  // ここで完全にフォグ色
		float heightBegin = 15.0f;    // これより近い所には掛けない

		// 読み書きの対象。JSONもImGuiもこの一覧を通る
		template<class F> void Each(F f)
		{
			f("distEnable",   distEnable);
			f("distColor",    distColor);
			f("distDensity",  distDensity);
			f("heightEnable", heightEnable);
			f("heightColor",  heightColor);
			f("heightTop",    heightTop);
			f("heightBottom", heightBottom);
			f("heightBegin",  heightBegin);
		}
	};
	Params m_p;
};

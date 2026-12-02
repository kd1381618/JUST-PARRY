#pragma once

// ステージの照明(環境光と平行光)。
class StageLight : public KdGameObject
{
public:

	StageLight() = default;
	~StageLight()override = default;

	// どのステージの設定を読むか。Initより先に呼ぶ。
	// 既定の色もここで決める(JSONに値があればそちらが勝つ)
	void SetStage(int stageNum)
	{
		const int i = std::clamp(stageNum, 1, 4);
		m_paramName = std::format("StageLight{}",i);

		// 空の絵から測った地平線の色を、明るさを変えずに色味だけ寄せたもの。
		static const std::array<Math::Vector3, 4> kDirColor =
		{ {
			{ 2.025f, 2.226f, 2.499f },   // 1面 昼の青
			{ 2.467f, 2.188f, 2.095f },   // 2面 夕暮れの橙
			{ 2.405f, 1.980f, 2.365f },   // 3面 紫の薄暮
			{ 1.741f, 2.014f, 2.994f },   // 4面 夜の紺
		} };
		static const std::array<Math::Vector3, 4> kAmbient =
		{ {
			{ 0.270f, 0.297f, 0.333f },   // 1面
			{ 0.329f, 0.292f, 0.279f },   // 2面
			{ 0.321f, 0.264f, 0.315f },   // 3面
			{ 0.232f, 0.269f, 0.399f },   // 4面
		} };

		const Math::Vector3& a = kAmbient[i - 1];

		m_p.dirColor = kDirColor[i - 1];
		m_p.ambient = Math::Color(a.x, a.y, a.z, 1.0f);
	}

	void Init()override
	{
		ParamIO::Load(m_p, m_paramName);
		Apply();
	}

	// 毎フレーム掛け直す。
	// 他のものが照明を触っても、次のフレームでここに戻る
	void Update()override { Apply(); }

	// ---- 調整値(ParamEditorから呼ばれる) ----
	const char* GetParamName()const override { return m_paramName.c_str(); }
	bool ShowParamGui()override { return ParamIO::ShowGui(m_p, m_paramName.c_str()); }
	void ReloadParams()override { ParamIO::Load(m_p, m_paramName); }

private:

	void Apply()const
	{
		KdAmbientController& amb = KdShaderManager::Instance().WorkAmbientController();

		amb.SetAmbientLight({ m_p.ambient.x, m_p.ambient.y, m_p.ambient.z, m_p.ambient.w });
		amb.SetDirLight(m_p.dir, m_p.dirColor);
	}

	// SetStageを呼び忘れても動くように既定を持たせる
	std::string m_paramName = "StageLight1";

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 調整値
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	struct Params
	{
		// 全体の下限の明るさ。
		Math::Color ambient = { 0.3f, 0.3f, 0.3f, 1.0f };

		// 光が進む向き。
		Math::Vector3 dir = { 1.0f, -1.0f, -1.0f };

		// 平行光の色。
		Math::Vector3 dirColor = { 2.25f, 2.25f, 2.25f };

		// 読み書きの対象。JSONもImGuiもこの一覧を通る
		template<class F> void Each(F f)
		{
			f("ambient",  ambient);
			f("dir",      dir);
			f("dirColor", dirColor);
		}
	};
	Params m_p;
};

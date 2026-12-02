#pragma once

// 背景の地形。見た目だけで、当たり判定は持たない。
class Landscape : public KdGameObject
{
public:

	Landscape() = default;
	~Landscape()override = default;

	// 読み込むモデル
	void SetAsset(const std::string& path)override { m_assetPath = path; }

	// 調整値の名前。島を複数置く時に、1つずつ別のJSONへ分けるために使う。
	// Init より前に呼ぶこと(Init が この名前で読み込むため)
	void SetParamName(std::string_view name) { m_paramName = name; }

	void Init()override
	{
		if (!m_assetPath.empty())
		{
			m_model = KdAssets::Instance().m_modeldatas.GetData(m_assetPath);
		}

		ParamIO::Load(m_p, m_paramName);
		Apply();
	}

	// ParamEditorで動かした値をその場で反映させる
	void Update()override { Apply(); }

	void DrawLit()override
	{
		if (!m_model || !m_p.show) { return; }

		// 表裏の省略を切って描く。
		KdShaderManager::Instance().ChangeRasterizerState(KdRasterizerState::CullNone);

		KdShaderManager::Instance().m_StandardShader.DrawModel(*m_model, m_mWorld);

		// スタックに積まれるので、変えた分は必ず戻す
		KdShaderManager::Instance().UndoRasterizerState();
	}

	// ---- 調整値(ParamEditorから呼ばれる) ----
	const char* GetParamName()const override { return m_paramName.c_str(); }
	bool ShowParamGui()override { return ParamIO::ShowGui(m_p, m_paramName.c_str()); }
	void ReloadParams()override { ParamIO::Load(m_p, m_paramName); }

private:

	void Apply()
	{
		m_mWorld = Math::Matrix::CreateScale(m_p.scale)
			* Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(m_p.rotY))
			* Math::Matrix::CreateTranslation(m_p.pos);
	}

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 調整値
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	struct Params
	{
		// 切るためのスイッチ。
		bool show = true;

		// 置く位置。
		Math::Vector3 pos = { 0.0f, -60.0f, -180.0f };

		// 倍率。
		float scale = 1.0f;

		// 向き。谷の向きを道に合わせるために回す。
		float rotY = 90.0f;

		// 読み書きの対象。JSONもImGuiもこの一覧を通る
		template<class F> void Each(F f)
		{
			f("show",  show);
			f("pos",   pos);
			f("scale", scale);
			f("rotY",  rotY);
		}
	};
	Params m_p;

	std::shared_ptr<KdModelData> m_model = nullptr;
	std::string m_assetPath;

	// SetParamName を呼ばなければ、今まで通り Landscape.json を読む
	std::string m_paramName = "Landscape";
};

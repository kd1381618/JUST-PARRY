#pragma once
#include"../../../Common/GameSound.h"

// 海。
class Sea : public KdGameObject
{
public:

	Sea() = default;
	~Sea()override = default;

	// 読み込むモデル
	void SetAsset(const std::string& path)override { m_assetPath = path; }

	void Init()override
	{
		if (!m_assetPath.empty())
		{
			m_model = KdAssets::Instance().m_modeldatas.GetData(m_assetPath);
		}

		ParamIO::Load(m_p, "Sea");
		Apply();
	}

	void Update()override
	{
		// ParamEditorで動かした値をその場で反映させる
		Apply();

		if (m_p.tileSize <= 0.001f) { return; }

		// UVをずらす = 水が流れて見える。
		m_uvOffset.x += m_p.flowX / m_p.tileSize;
		m_uvOffset.y += m_p.flowZ / m_p.tileSize;

		// タイル1枚ぶん進んだら0に戻す。
		m_uvOffset.x -= floorf(m_uvOffset.x);
		m_uvOffset.y -= floorf(m_uvOffset.y);
	}

	void DrawLit()override
	{
		if (!m_model || !m_p.show) { return; }

		// 一辺をタイル幅で割った回数だけ繰り返させる
		const float tiling = kPlaneSize / m_p.tileSize;

		KdStandardShader& shader = KdShaderManager::Instance().m_StandardShader;

		shader.SetUVTiling({ tiling, tiling });
		shader.SetUVOffset(m_uvOffset);

		// UVの設定はシェーダ全体に掛かる1つの値で、個体ごとには持っていない。
		shader.DrawModel(*m_model, m_mWorld);
	}

	// 海面より下に入ったか。
	bool IsUnder(const Math::Vector3& pos)const { return pos.y < m_p.seaY; }

	// しぶき。
	void Splash(const Math::Vector3& pos)const
	{
		const Math::Vector3 splashPos(pos.x, m_p.seaY, pos.z);

		KdEffekseerManager::GetInstance().Play(
			"splashwater.efk",
			splashPos,
			m_p.splashSize,
			m_p.splashSpeed,
			false               // ループ
		);

		if (std::shared_ptr<KdSoundInstance3D> se =
			KdAudioManager::Instance().Play3D(GameSound::Splash, splashPos))
		{
			se->SetVolume(GameSound::VolSplash);
		}
	}

	// ---- 調整値(ParamEditorから呼ばれる) ----
	const char* GetParamName()const override { return "Sea"; }
	bool ShowParamGui()override { return ParamIO::ShowGui(m_p, "Sea"); }
	void ReloadParams()override { ParamIO::Load(m_p, "Sea"); }

private:

	// 板の一辺
	static constexpr float kPlaneSize = 10000.0f;

	void Apply()
	{
		m_mWorld = Math::Matrix::CreateTranslation(0.0f, m_p.seaY, 0.0f);
	}

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 調整値
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	struct Params
	{
		// 切るためのスイッチ。
		bool show = true;

		// 海面の高さ。
		float seaY = -25.0f;

		// 波の模様が1回繰り返す距離。
		float tileSize = 60.0f;

		// 水が流れる速さ(1フレームあたりのメートル)。
		float flowX = 0.05f;
		float flowZ = 0.025f;

		// ---- 落ちた物が沈む時のしぶき ----
		float splashSize = 8.0f;
		float splashSpeed = 1.0f;

		// 読み書きの対象。JSONもImGuiもこの一覧を通る
		template<class F> void Each(F f)
		{
			f("show",     show);
			f("seaY",     seaY);
			f("tileSize", tileSize);
			f("flowX",    flowX);
			f("flowZ",    flowZ);
			f("splashSize",  splashSize);
			f("splashSpeed", splashSpeed);
		}
	};
	Params m_p;

	// 今ずらしているUVの量(タイル何枚分か)
	Math::Vector2 m_uvOffset = Math::Vector2::Zero;

	std::shared_ptr<KdModelData> m_model = nullptr;
	std::string m_assetPath;
};

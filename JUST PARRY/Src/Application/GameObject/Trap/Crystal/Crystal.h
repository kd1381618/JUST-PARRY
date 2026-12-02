#pragma once

// パリィすると「先端が向いている方向」へプレイヤーを飛ばすクリスタル。
class CrystalTrap :public KdGameObject
{
public:

	void Init()override;
	void Update()override;
	void PostUpdate()override;
	void DrawLit()override;

	// ---- 調整値(ParamEditorから呼ばれる) ----
	const char* GetParamName()const override { return "CrystalTrap"; }
	bool ShowParamGui()override { return ParamIO::ShowGui(m_p, "CrystalTrap"); }
	void ReloadParams()override { ParamIO::Load(m_p, "CrystalTrap"); }

	void SetTarget(std::shared_ptr<KdGameObject>_target)
	{
		m_wpTarget = _target;
	}
	void SetPos(const Math::Vector3& _pos)override
	{
		m_pos = _pos;
	}
	void SetBaseRot(const Math::Vector3& _rot)override
	{
		m_baseRot = _rot;
	}
	int GetEditParams()const override { return EditRot; }


private:

	// モデルの頂点から「高さ→半径」の断面プロファイルを作る(Initで1回)
	void BuildHitProfile();
	// BuildHitProfileの手順を分けたもの
	void ForEachModelVertex(const std::function<void(const Math::Vector3&)>& f)const;
	bool CalcHeightRange(float& minY, float& maxY)const;
	void RecordMaxRadius(float minY, float maxY);
	void FillEmptyBins();
	int  FindFilledBin(int from, int step)const;
	// 置かれた場所と向きから行列を作り直す
	void UpdateWorldMatrix();
	// ローカル高さ y における断面の半径(形状の外なら0)
	float RadiusAtY(float y)const;
	// プレイヤーが内側にいるか(足元・胴・頭の3点で判定)
	bool IsHitShape(const Math::Vector3& playerPos)const;

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 調整値
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	struct Params
	{
		// 先端方向へ飛ばす初速
		float power = 0.25f;
		int   hitStopFrames = 6;      // パリィ成立時のヒットストップ
		int   cooldownFrames = 20;    // 発動後のクールダウン長さ(連続で飛ばさないため)
		float hitScale = 1.0f;        //当たり判定の大きさ

		// 読み書きの対象。JSONもImGuiもこの一覧を通る。
		// フィールドを足したらここにも1行足す(並んでいない値は対象外)
		template<class F> void Each(F f)
		{
			f("power", power);
			f("hitStopFrames", hitStopFrames);
			f("cooldownFrames", cooldownFrames);
			f("hitScale", hitScale);
		}
	};
	Params m_p;

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 実行時の状態
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	std::shared_ptr<KdModelData> m_model = nullptr;
	std::weak_ptr<KdGameObject>  m_wpTarget;

	Math::Vector3 m_pos = Math::Vector3::Zero;
	Math::Vector3 m_baseRot = Math::Vector3::Zero;

	int m_cooldown = 0;           // >0 の間は再発動しない

	// ---- 当たり判定 ----
	// 高さを等分し、その区間に含まれる頂点の最大半径を記録した表。
	static const int kProfileBins = 32;
	std::vector<float> m_profile;          // 各区間の半径
	float m_profileMinY = 0.0f;            // 形状の下端(ローカル)
	float m_profileMaxY = 0.0f;            // 形状の上端(ローカル)
};

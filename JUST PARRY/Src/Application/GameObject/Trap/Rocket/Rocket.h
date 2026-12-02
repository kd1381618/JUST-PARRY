#pragma once
#include"../../../Parts/SignRing.h"

class Player;

// パリィすると「先端が向いている方向」へプレイヤーを飛ばすクリスタル。
class RocketTrap :public KdGameObject
{
public:

	void Init()override;
	void Update()override;
	void PostUpdate()override;
	void DrawLit()override;
	void DrawBright()override;

	// ---- 調整値(ParamEditorから呼ばれる) ----
	const char* GetParamName()const override { return "RocketTrap"; }
	bool ShowParamGui()override { return ParamIO::ShowGui(m_p, "RocketTrap"); }
	void ReloadParams()override { ParamIO::Load(m_p, "RocketTrap"); }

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
	void ForEachModelPoint(const std::function<void(const Math::Vector3&)>& f)const;
	bool CalcHeightRange(float& minY, float& maxY)const;
	void RecordMaxRadius(float minY, float maxY);
	void FillEmptyBins();
	int  FindFilledBin(int from, int step)const;
	// 置かれた場所と向きから行列を作り直す
	void UpdateWorldMatrix();
	// ローカル高さ y における断面の半径(形状の外なら0)
	float RadiusAtY(float y)const;
	// プレイヤーが内側にいるか(足元・胴・頭の3点で判定)
	// radiusAdd は半径に足す余裕(合図を消しにくくするために使う)
	bool IsHitShape(const Math::Vector3& playerPos, float radiusAdd = 0.0f)const;
	// ローカル高さ y の断面を、水平な円として1本引く
	void AddDebugRing(float y, float r, int div, const Math::Color& col);

	// 接触の合図。
	float RingRemain()const { return (m_ringT < 0.0f) ? FLT_MAX : m_remain; }
	bool  IsNearestRocket()const;
	void  UpdateRing(const Player& player);
	void  ClearRing();
	// 合図を出す位置(形状の中央)
	Math::Vector3 RingPos()const;

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 調整値
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	struct Params
	{
		// 先端方向へ飛ばす初速
		float power = 0.25f;
		int   cooldownFrames = 20;    // 発動後のクールダウン長さ(連続で飛ばさないため)
		float hitScale = 1.0f;        //当たり判定の大きさ

		float flySpeed = 0.5f;
		float flyLifeFrames = 120.0f;
		float trailLength = 20.0f;
		float trailWidth = 0.8f;
		Math::Color trailColor = { 1.0f, 0.55f, 0.15f, 1.0f };

		bool  ringEnable = true;
		float ringLeadFrames = 40.0f;
		float ringKeepMargin = 0.7f;
		float ringStart = 5.0f;
		float ringEnd = 0.35f;
		Math::Color ringColor = { 0.2f, 1.0f, 1.0f, 1.0f };

		bool  flareEnable = true;
		float flareLeadFrames = 15.0f;
		float flareSize = 1.0f;
		float flareSpeed = 1.0f;

		// 読み書きの対象。JSONもImGuiもこの一覧を通る。
		// フィールドを足したらここにも1行足す(並んでいない値は対象外)
		template<class F> void Each(F f)
		{
			f("power", power);
			f("cooldownFrames", cooldownFrames);
			f("hitScale", hitScale);
			f("flySpeed", flySpeed);
			f("flyLifeFrames", flyLifeFrames);
			f("trailLength", trailLength);
			f("trailWidth", trailWidth);
			f("trailColor", trailColor);
			f("ringEnable", ringEnable);
			f("ringLeadFrames", ringLeadFrames);
			f("ringKeepMargin", ringKeepMargin);
			f("ringStart", ringStart);
			f("ringEnd", ringEnd);
			f("ringColor", ringColor);
			f("flareEnable", flareEnable);
			f("flareLeadFrames", flareLeadFrames);
			f("flareSize", flareSize);
			f("flareSpeed", flareSpeed);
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

	bool           m_launched = false;
	Math::Vector3  m_flyDir = Math::Vector3::Zero;
	float          m_flyTime = 0.0f;
	KdTrailPolygon m_trail;
	std::shared_ptr<KdSoundInstance3D> m_spFlySound;

	// ---- 接触の合図 ----
	SignRing m_ring;
	float m_ringT = -1.0f;
	float m_remain = 0.0f;
	bool  m_flareDone = false;

	// ---- 当たり判定 ----
	// 高さを等分し、その区間に含まれる頂点の最大半径を記録した表。
	static const int kProfileBins = 32;
	std::vector<float> m_profile;          // 各区間の半径
	float m_profileMinY = 0.0f;            // 形状の下端(ローカル)
	float m_profileMaxY = 0.0f;            // 形状の上端(ローカル)
	float m_profileMaxR = 0.0f;            // 一番太いところの半径
};

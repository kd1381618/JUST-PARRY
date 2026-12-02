#pragma once

#include"../EnemyBase.h"

class Swordsman :public EnemyBase
{
public:
	Swordsman() = default;
	~Swordsman()override = default;

	void Init()override;
	void Update()override;
	void PostUpdate()override;
	void DrawBright()override;

	// 出現時の降下。
	void OnDescendStart()override;
	void OnDescendEnd()override;
	void OutroUpdate()override;

	// ---- 調整値(ParamEditorから呼ばれる) ----
	const char* GetParamName()const override { return "Swordsman"; }
	bool ShowParamGui()override
	{
		bool saved = ParamIO::ShowGui(m_ep, "EnemyBase");
		if (ParamIO::ShowGui(m_p, "Swordsman")) { saved = true; }
		return saved;
	}
	void ReloadParams()override
	{
		ParamIO::Load(m_ep, "EnemyBase");
		ParamIO::Load(m_p, "Swordsman");
		ApplyDerivedRange();   // 溜めの長さから決まる値を計算し直す
	}

private:

	// 攻撃範囲と索敵範囲を、溜めの長さとプレイヤーの速度から決める。
	void ApplyDerivedRange();

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 調整値
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	struct Params
	{
		// ---- 溜め ----
		float dashBegin = 12.0f;      // 溜め終わり=走り出すフレーム
		// 溜めで静止して待つ長さ。
		float windupHold = 48.0f;

		// ---- 突進 ----
		float dashSpeed = 0.40f;
		float dashEnd = 28.0f;        // 走り終わり=硬直に入るフレーム

		// ---- 予兆エフェクト ----
		// 突進の何フレーム前に出すか
		float signLeadFrames = 20.0f;
		float signSize = 0.2f;
		float signSpeed = 1.0f;

		// ---- ヒット窓 ----
		// 突進している間だけ判定を出す。
		float hitWindowBegin = 12.0f;
		float hitWindowEnd = 28.0f;

		// ---- 突進の当たり判定 ----
		// 体の前方に出すボックス。
		Math::Vector3 chargeBoxOffset = { 0.0f, 0.55f, 0.6f };   
		// 半分サイズ。腰を中心に、足元から頭の下あたりまでを覆う
		Math::Vector3 chargeBoxExtents = { 0.5f, 0.6f, 0.7f };

		// 読み書きの対象。
		template<class F> void Each(F f)
		{
			f("dashBegin",        dashBegin);
			f("windupHold",       windupHold);
			f("dashSpeed",        dashSpeed);
			f("dashEnd",          dashEnd);
			f("signLeadFrames",   signLeadFrames);
			f("signSize",         signSize);
			f("signSpeed",        signSpeed);
			f("hitWindowBegin",   hitWindowBegin);
			f("hitWindowEnd",     hitWindowEnd);
			f("chargeBoxOffset",  chargeBoxOffset);
			f("chargeBoxExtents", chargeBoxExtents);
		}
	};
	Params m_p;

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 状態マシン
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 倒れた後の状態は持たない。
	enum class State { Idle, Chase, Attack };
	State m_state = State::Idle;

	// 状態の切り替え(アニメ設定・状態ごとの初期化はここに集約)
	void ChangeState(State next);
	// 状態ごとの毎フレーム処理
	void UpdateIdle();
	// ---- Update の中身 ----
	bool IsWindupHolding()const;  // 溜め終わりで静止している最中か
	void UpdateByState();         // 今の状態に対応する更新を呼ぶ
	void AdvanceAttackTime();     // 攻撃の経過フレームを数える

	// ---- PostUpdate の中身 ----
	// 突進の当たり判定。
	bool IsChargeHitActive()const;   // 今フレーム、当たり判定を出す場面か
	void MakeChargeBox(DirectX::BoundingOrientedBox& obb, Math::Matrix& boxMat)const;
	void HitTargetWithCharge(const DirectX::BoundingOrientedBox& obb);

	void UpdateChase();
	void UpdateAttack();

	// ---- UpdateAttack の中身 ----
	// 攻撃は「溜め → 突進 → 硬直」の3段。
	// toTarget は相手への向き(正規化前)
	void UpdateWindup(Math::Vector3 toTarget);        // 溜め。
	void UpdateDash(Math::Vector3 toTarget);          // 突進。
	void PickNextAfterAttack(float distSqr);          // 振り終わった後の行き先

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 実行時の状態
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	bool  m_attackHit = false;    // この攻撃でもう当てたか
	float m_attackTime = 0.0f;    // 攻撃開始からの経過フレーム
	float m_holdTime = 0.0f;      // 溜めで静止していた長さ
	bool  m_holding = false;      // 今フレーム、溜めで静止中か

	// 走り出す瞬間に確定させる進行方向。
	Math::Vector3 m_dashDir = Math::Vector3::Zero;

	// ---- 剣(見た目と軌跡。当たり判定には使わない) ----
	Math::Matrix   m_swordMat = Math::Matrix::Identity;         // ワールド空間の剣行列
	Math::Vector3  m_swordBoxCenter = Math::Vector3::Zero;      // 剣メッシュAABBの中心(剣ノードローカル)
	Math::Vector3  m_swordBoxExtents = Math::Vector3::Zero;     // 同、半分サイズ
	KdTrailPolygon m_swordTrail;                                // 軌跡ポリゴン
	Math::Vector3  m_swordRootLocal = Math::Vector3::Zero;      // 刃の根元(剣ノードローカル)
	Math::Vector3  m_swordTipLocal = Math::Vector3::Zero;       // 刃の切っ先(剣ノードローカル)

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 部品
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	void UpdateSwordTrail();    // 剣の行列を保存し、軌跡ポリゴンを更新する

	// 溜め全体の長さと経過(実フレーム)。
	float WindupTotal()   const { return m_p.dashBegin + m_p.windupHold; }
	float WindupElapsed() const
	{
		return (m_attackTime < m_p.dashBegin ? m_attackTime : m_p.dashBegin) + m_holdTime;
	}
};
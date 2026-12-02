#pragma once

#include"../EnemyBase.h"

class Ninja :public EnemyBase
{
public:
	Ninja() = default;
	~Ninja()override = default;

	void Init()override;
	void Update()override;

	// 出現時の降下。
	void OnDescendStart()override;
	void OnDescendEnd()override;

	// ---- 調整値(ParamEditorから呼ばれる) ----
	const char* GetParamName()const override { return "Ninja"; }
	bool ShowParamGui()override
	{
		bool saved = ParamIO::ShowGui(m_ep, "EnemyBase");
		if (ParamIO::ShowGui(m_p, "Ninja")) { saved = true; }
		return saved;
	}
	void ReloadParams()override
	{
		ParamIO::Load(m_ep, "EnemyBase");
		ParamIO::Load(m_p, "Ninja");
		m_ep.modelYawOffset = 180.0f;   // モデルの前後反転の打ち消し。
	}

private:

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 調整値
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	struct Params
	{
		// 投げモーションのどこで手裏剣を放すか。
		float releaseFrame = 25.0f;
		// 次に投げられるようになるまでの間隔。
		float throwInterval = 60.0f;

		// 通り過ぎた相手に投げないための余裕
		float throwBackMargin = 1.5f;

		// ---- 予兆 ----
		// 投げるまでの何フレーム前に出すか。
		float signLeadFrames = 18.0f;
		float signSize = 0.2f;
		float signSpeed = 1.0f;

		// 読み書きの対象。JSONもImGuiもこの一覧を通る。
		// フィールドを足したらここにも1行足す(並んでいない値は対象外)
		template<class F> void Each(F f)
		{
			f("releaseFrame", releaseFrame);
			f("throwInterval", throwInterval);
			f("throwBackMargin", throwBackMargin);
			f("signLeadFrames", signLeadFrames);
			f("signSize", signSize);
			f("signSpeed", signSpeed);
		}
	};
	Params m_p;

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 状態マシン
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 倒れた後の状態は持たない。
	enum class State { Idle, Throw };
	State m_state = State::Idle;

	// 状態の切り替え(アニメ設定・状態ごとの初期化はここに集約)
	void ChangeState(State next);
	// 状態ごとの毎フレーム処理
	void UpdateIdle();
	void UpdateThrow();

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 実行時の状態
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	float m_attackTime = 0.0f;   // 攻撃開始からの経過フレーム
	int   m_throwTimer = 0;      // 0で発射可
	bool  m_thrown = false;      // この投げモーションでもう放ったか
};

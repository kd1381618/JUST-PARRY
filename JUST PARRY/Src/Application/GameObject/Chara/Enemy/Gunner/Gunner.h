#pragma once

#include"../EnemyBase.h"

// 拳銃を撃ってくる敵。
class Gunner :public EnemyBase
{
public:
	Gunner() = default;
	~Gunner()override = default;

	void Init()override;
	void Update()override;

	// 出現時の降下。落下モーションを持っているので使う
	void OnDescendStart()override;
	void OnDescendEnd()override;

	// ---- 調整値(ParamEditorから呼ばれる) ----
	const char* GetParamName()const override { return "Gunner"; }
	bool ShowParamGui()override
	{
		bool saved = ParamIO::ShowGui(m_ep, "EnemyBase");
		if (ParamIO::ShowGui(m_p, "Gunner")) { saved = true; }
		return saved;
	}
	void ReloadParams()override
	{
		ParamIO::Load(m_ep, "EnemyBase");
		ParamIO::Load(m_p, "Gunner");
		m_ep.modelYawOffset = 180.0f;   // モデルの前後反転の打ち消し。
	}

private:

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 調整値
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	struct Params
	{
		// 射撃モーションのどこで弾を出すか。
		float releaseFrame = 25.0f;
		// 射撃モーションの再生速度。
		float shotAnimSpeed = 4.0f;
		// 次に撃てるようになるまでの間隔。
		float shotInterval = 60.0f;

		// ---- 予兆 ----
		// 発射の何フレーム前に出すか。
		float signLeadFrames = 20.0f;
		float signSize = 0.2f;
		float signSpeed = 1.0f;

		// 読み書きの対象。JSONもImGuiもこの一覧を通る。
		// フィールドを足したらここにも1行足す(並んでいない値は対象外)
		template<class F> void Each(F f)
		{
			f("releaseFrame",   releaseFrame);
			f("shotAnimSpeed",  shotAnimSpeed);
			f("shotInterval",   shotInterval);
			f("signLeadFrames", signLeadFrames);
			f("signSize",       signSize);
			f("signSpeed",      signSpeed);
		}
	};
	Params m_p;

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 状態マシン
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 倒れた後の状態は持たない。
	enum class State { Idle, Shot };
	State m_state = State::Idle;

	// 状態の切り替え(アニメ設定・状態ごとの初期化はここに集約)
	void ChangeState(State next);
	// 状態ごとの毎フレーム処理
	void UpdateIdle();
	void UpdateShot();


	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 実行時の状態
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	float m_attackTime = 0.0f;   // 攻撃開始からの経過フレーム
	int   m_shotTimer = 0;       // 0で発射可
	bool  m_shot = false;        // この射撃モーションでもう放ったか

};

#pragma once
#include"../../../Parts/BlobShadow.h"
#include"../CharaBase.h"

class CameraBase;

// プレイヤー
class Player : public CharaBase
{
public:
	// 既定の向きは奥向き。CharaBase の既定は0なので、ここで入れ直す
	Player() { m_angleY = 180.0f; }
	~Player() override = default;

	void Init()   override;
	void Update() override;
	void PostUpdate() override;
	void DrawLit() override;

	// 丸影(ブロブシャドウ)。
	void DrawEffect() override;
	void OnHit()override;

	// 開始前の待機に入る。カウントが終わるまで走り出さない。
	void WaitForStart() { ChangeState(State::Wait); }
	// 残りフレーム数。0なら待機していない。カウント表示が見る。
	// 負なら「数えない待機」(チュートリアルの説明中)なので、カウントは出さない
	int  GetWaitFrames()const
	{
		if (m_animState != State::Wait) { return 0; }
		return (m_waitTimer < 0) ? 0 : m_waitTimer;
	}

	// 説明を読ませる間だけ止める。カウントは出さない。
	void FreezeForRead()
	{
		ChangeState(State::Wait);
		m_waitTimer = -1;          // 負 = 解除されるまで待ち続ける
	}
	void Unfreeze()
	{
		if (m_animState == State::Wait && m_waitTimer < 0) { ChangeState(State::Run); }
	}
	bool IsFrozenForRead()const { return m_animState == State::Wait && m_waitTimer < 0; }

	// ゴールに触れた時にシーンから呼ばれる。止まって溶け始める
	void OnGoal();
	// 溶けきったか。ゴール画面を出すタイミングに使う
	bool IsDissolved()const { return m_animState == State::Goal && m_dissolve >= 1.0f; }

	// ---- 調整値(ParamEditorから呼ばれる) ----
	const char* GetParamName()const override { return "Player"; }
	bool ShowParamGui()override { return ParamIO::ShowGui(m_p, "Player"); }
	void ReloadParams()override { ParamIO::Load(m_p, "Player"); }

	// 死因。奈落と被弾で演出を変えるのに使う。
	enum class DeathCause { Hit, Fall, Shot };
	void OnShot();
	DeathCause GetDeathCause()const { return m_deathCause ; }

	// 死亡処理そのもの
	void Die(DeathCause cause = DeathCause::Hit);
	void Respawn(const Math::Vector3& pos);   // 戻る場所はシーンが覚えていて、呼ぶ時に渡す
	// パリィ成功時に敵側から呼ばれる:受付リフレッシュ+成功演出
	void OnParrySuccess(const Math::Vector3& attackerPos);
	void LaunchUp(float power);
	void Launch(const Math::Vector3 &vel);

	// 位置を直接指定する(テレポート等)。
	// 落下と吹っ飛びを打ち消すぶんだけ、基底に足す
	void SetPos(const Math::Vector3& pos) override
	{
		m_gravity = 0.0f;
		m_launchVel = Math::Vector3::Zero;
		m_prevPos = pos;
		CharaBase::SetPos(pos);
	}

	void SetCamera(const std::shared_ptr<CameraBase>& _camera)
	{
		m_wpCamera = _camera;
	}

	// パリィ受付中かどうか(モーションの出始めだけ有効)
	bool IsParrying() const
	{
		return (m_animState == State::Parry || m_animState == State::Bash)
			&& (m_parryTime < m_p.parryActiveFrames);
	}

	bool IsDead()const
	{
		return(m_animState == State::Dead&&m_animator.IsAnimationEnd());
	}
	bool GetAlive()const
	{
		return m_alive;
	}

	// 接地しているか。
	// チュートリアルの窓を空中で出さないために見る
	bool IsGround()const { return m_isGround; }

	// 1フレームあたりの落下加速度。
	static constexpr float kGravityAccel = 0.005f;

	// nフレーム後の位置。罠が「このまま進むと当たるか」を調べるのに使う。
	const Math::Vector3& PredictPos(int frames)const;

	// 作り置きしてある先読みの長さ
	static constexpr int kPredictFrames = 45;

	// 判定に使う体の高さ(足元〜頭)
	static constexpr float kBodyHeight = 1.8f;

	// 予測全体を囲む箱に、中心 center・広がり reach のものが触れているか。
	// 外れていれば、その罠は予測を1点ずつ調べなくてよい
	bool PredictBoxTouches(const Math::Vector3& center, float reach)const;

	// 敵の偏差射撃(忍者・ガンナー)に渡す速度。
	Math::Vector3 GetVelocity() const
	{
		Math::Vector3 vel = m_velocity;
		vel.y = 0.0f;

		// 前進方向と、それ以外(左右)に分ける
		Math::Vector3 fwd = m_p.autoRunDir;
		fwd.Normalize();
		const Math::Vector3 forward = fwd * vel.Dot(fwd);
		const Math::Vector3 side = vel - forward;

		// 左右は既定では捨てる
		vel = forward + side * m_p.sideLeadScale;

		const float len = vel.Length();
		if (len > m_p.maxAimVelocity)
		{
			vel.Normalize();
			vel *= m_p.maxAimVelocity;
		}
		return vel;
	}

private:

	//プレイヤーの状態
	enum class State { Run, JumpStart, JumpLoop, Parry, Bash ,Dead, Goal, Wait};
	State m_animState = State::Run;

	// ---- 状態マシン ----
	// 状態の切り替え
	void ChangeState(State next, float blendFrames = -1.0f);   // -1 なら状態ごとの既定値
	// 状態ごとの毎フレーム処理
	void UpdateRun();
	void UpdateJumpStart();
	void UpdateJumpLoop();
	void UpdateParry();
	void UpdateBash();
	void UpdateGoal();
	void UpdateWait();

	void UpdateFootstep();

	// ---- Update の中身 ----
	void UpdateDebugCapsule();        // 当たり判定の箱をデバッグ表示する
	void UpdateJumpBuffer();      // ジャンプの先行入力を数フレーム覚える
	void UpdateAutoRunIfActive(); // 走ってよい状態の時だけ前進する
	void UpdateByState();         // 今の状態に対応する更新を呼ぶ
	void ApplyPhysics();          // 重力と水平の飛ばされを位置に反映する
	void CheckFallDeath();        // 足場から落ちたら死ぬ(無敵中は戻す)

	// ---- 状態間で共通の部品 ----
	// 前進を1フレーム分進める。
	void UpdateAutoRun();
	bool TryParry();                                     // パリィ入力を受け付けたらtrue
	bool TryJump();                                      // ジャンプ入力を受け付けたらtrue

	// m_angleY を目標の角度へ少しずつ近づける(近い方へ回る)
	void TurnTo(float targetDeg);

	// パリィ成功エフェクトを再生
	void ParryEffect(const Math::Vector3& attackerPos);
	void PlayParryEffect(const Math::Vector3& attackerPos);
	void PlayHitEffect()const;
	// エフェクトを出すまでの残りフレーム。
	// 同じパリィで複数弾いた時に重ねて出さないための間引き
	int m_parryEffectWait = 0;

	void HitBy(DeathCause cause);

	// モデルの向きのずれ。基底の UpdateWorldMatrix から呼ばれる
	float ModelYawOffset()const override { return m_p.modelYawOffset; }

	// ---- PostUpdate の中身 ----

	// 真下へレイを撃ち、床に乗っていたらその高さへ吸着させる
	void UpdateGroundRay();

	// 先読みの軌跡を作る。毎フレーム1回だけ呼ぶ。
	void BuildPredictPath();
	// その位置の真下にある床の高さ。無ければ false
	bool GroundHeightAt(const Math::Vector3& pos, float& outY)const;

	// 真下に床があるかを調べて、無ければ落下中と見なす。落下音もここ
	void UpdateVoidCheck();

	// 体を覆う球3つで壁にめり込んだ分を押し返す。頭上の足場もここで見る
	void UpdateWallPush();

	// 乗り越えられる段差の高さ(m)。
	static constexpr float kStepHeight = 0.2f;

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 調整値
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	struct Params
	{
		// ---- 移動 ----
		// 自動走行の進行方向(ワールド固定)。
		Math::Vector3 autoRunDir = { 0.0f, 0.0f, -1.0f };
		float runSpeed = 0.10f;
		float sideSpeed = 0.07f;      // 左右の移動速度。
		float turnSpeed = 18.0f;      // 進行方向へ向き直る速さ
		float jumpPow = 0.15f;        // ジャンプの初速
		// ジャンプの先行入力を覚えておくフレーム数。
		int   jumpBufferFrames = 8;

		// ---- パリィ ----
		// 攻撃を弾ける受付フレーム数(これを過ぎたら空振り)。
		int   parryActiveFrames = 20;
		float jumpParrySpeed = 2.8f;  // 空中パリィ(JumpParry)の再生速度
		// パリィ成功1回あたりのカメラの揺れ。
		float parryTrauma = 1.0f;

		// ---- パリィ成功エフェクト ----
		bool  parryEffectEnable = true;

		// 同じパリィで複数の攻撃を弾いた時、エフェクトを出す間隔(フレーム)。
		int   parryEffectSpan = 12;

		float parryEffectSize = 0.4f;    // 大きさ
		float parryEffectSpeed = 1.8f;   // 再生速度(大きいほど早く消える)
		float parryEffectDist = 0.8f;    // プレイヤーから敵方向へどれだけ前に出すか

		float hitEffectSize = 0.4f;    // 大きさ
		float hitEffectSpeed = 1.8f;   // 再生速度(大きいほど早く消える)

		// ---- 足音 ----
		int   stepFrames = 21;           // 走りの足音の間隔
		float footstepVolume = 0.35f;    // 鳴り続ける音なので他より小さく

		// ---- 落下・接地 ----
		float deathDrop = 15.0f;         // 地面からこれだけ落ちたら死ぬ
		float groundSearchRange = 40.0f; // 床を探すレイの長さ。これより下しか無ければ「無い」扱い
		float fallSeDrop = 3.0f;         // 地面からこれだけ落ちたら「奈落」と見なして音を鳴らす

		// ---- 開始前のカウント ----
		// 3・2・1・GO の4つぶん。1つあたり30フレーム
		int startWaitFrames = 120;

		// ---- ゴール演出 ----
		// 溶けきるまでのフレーム数。1秒
		float dissolveFrames = 60.0f;
		// 溶ける境目を光らせる色。
		Math::Vector3 dissolveEdge = { 0.35f, 0.85f, 1.0f };

		// ---- 丸影(ブロブシャドウ) ----
		float blobSize = 1.1f;          // 接地している時の直径
		float blobRange = 40.0f;        // 真下を探す距離。これより下に床が無ければ出さない
		float blobFadeHeight = 7.0f;    // この高さまで上がると消える
		float blobMinScale = 0.5f;      // 一番高い所での大きさの倍率
		float blobAlpha = 1.0f;         // 濃さの倍率
		float blobLift = 0.03f;         // 床から浮かせる高さ。

		// ---- 先読み経路のデバッグ帯 ----
		float predictBandWidth = 0.3f;  // 帯の幅
		float predictBandLift = 0.05f;  // 床から浮かせる高さ

		// ---- その他 ----
		// 敵の偏差射撃に渡す速度の上限。
		float maxAimVelocity = 0.35f;
		// 左右の動きをどれだけ狙いの先読みに混ぜるか。
		// 0=今いる場所を狙う / 1=左右も読む(折り返されると大きく外れる)
		float sideLeadScale = 0.0f;
		// 見た目だけの回転。モデルがMixamo経由で前後反転しているため
		float modelYawOffset = 180.0f;

		// 読み書きの対象。JSONもImGuiもこの一覧を通る。
		// フィールドを足したらここにも1行足す(並んでいない値は対象外)
		template<class F> void Each(F f)
		{
			f("autoRunDir", autoRunDir);
			f("runSpeed", runSpeed);
			f("sideSpeed", sideSpeed);
			f("turnSpeed", turnSpeed);
			f("jumpPow", jumpPow);
			f("jumpBufferFrames", jumpBufferFrames);
			f("parryActiveFrames", parryActiveFrames);
			f("jumpParrySpeed", jumpParrySpeed);
			f("parryTrauma", parryTrauma);
			f("parryEffectEnable", parryEffectEnable);
			f("parryEffectSpan", parryEffectSpan);
			f("parryEffectSize", parryEffectSize);
			f("parryEffectSpeed", parryEffectSpeed);
			f("parryEffectDist", parryEffectDist);
			f("hitEffectSize", hitEffectSize);
			f("hitEffectSpeed", hitEffectSpeed);
			f("stepFrames", stepFrames);
			f("footstepVolume", footstepVolume);
			f("deathDrop", deathDrop);
			f("groundSearchRange", groundSearchRange);
			f("fallSeDrop", fallSeDrop);
			f("startWaitFrames", startWaitFrames);
			f("dissolveFrames", dissolveFrames);
			f("dissolveEdge", dissolveEdge);
			f("blobSize",        blobSize);
			f("blobRange",       blobRange);
			f("blobFadeHeight",  blobFadeHeight);
			f("blobMinScale",    blobMinScale);
			f("blobAlpha",       blobAlpha);
			f("blobLift",        blobLift);
			f("predictBandWidth", predictBandWidth);
			f("predictBandLift",  predictBandLift);
			f("maxAimVelocity", maxAimVelocity);
			f("sideLeadScale", sideLeadScale);
			f("modelYawOffset", modelYawOffset);
		}
	};
	Params m_p;

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// パリィのモーション選択
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	enum class ParryAnim { Stand, Walk, Run, Air };
	ParryAnim PickParryAnim()const;
	const char* ParryAnimName(ParryAnim a)const;

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 実行時の状態
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	std::weak_ptr<CameraBase> m_wpCamera;
	// 足元の丸影。中身は BlobShadow.h
	BlobShadow m_blobShadow;

	// アニメーションの再生速度。
	float m_animSpeed = 1.0f;

	// ---- パリィ ----
	int   m_parryTime = 0;             // パリィ開始からの経過フレーム
	bool  m_parrySucceeded = false;    // 直前のパリィが成功したか(成功後は再パリィ可能)
	ParryAnim m_parryAnim = ParryAnim::Stand;

	// ---- ジャンプ ----
	// 押された入力を覚えておく残りフレーム。0なら何も押されていない
	int   m_jumpBuffer = 0;

	// ---- 足音 ----
	int   m_stepTimer = 0;             // 前の足音からの経過

	// ---- 位置と姿勢 ----
	float m_gravity = 0;
	Math::Vector3 m_launchVel = Math::Vector3::Zero;   // パリィで飛ばされた水平ベクトル

	// 前フレームの座標と、そこから求めた実移動量
	Math::Vector3 m_prevPos = Math::Vector3::Zero;
	Math::Vector3 m_velocity = Math::Vector3::Zero;

	// ---- 接地・落下 ----
	bool  m_isGround = false;
	float m_groundY = 0;               // 空中にいる間は更新されない
	Math::Vector3 m_lastGroundPos = Math::Vector3::Zero;  // 最後に接地した座標(デバッグ用)
	bool  m_overVoid = false;          // 接地しておらず、真下にも床が無い(=谷の上)
	bool  m_fallSePlayed = false;      // 1回の落下で1度だけ鳴らす
	// 前フレームの接地。false→true になった瞬間が着地
	bool  m_wasGround = true;

	bool m_alive = true;

	DeathCause m_deathCause = DeathCause::Hit;   // 死因

	// 先読みの軌跡。[0]が今の位置、[n]がnフレーム後
	std::array<Math::Vector3, kPredictFrames + 1> m_predictPath;
	// 予測全体を囲む箱。罠の足切りに使う
	Math::Vector3 m_predictMin = Math::Vector3::Zero;
	Math::Vector3 m_predictMax = Math::Vector3::Zero;
	// 予測経路のデバッグ表示。線は1pxしか出ないので帯ポリゴンで描く
	KdTrailPolygon m_predictTrail;

	// ---- 開始前のカウント ----
	int m_waitTimer = 0;      // 走り出すまでの残りフレーム

	// ---- ゴール演出 ----
	float m_dissolve = 0.0f;   // 0で普通、1で完全に消える
};

#pragma once
#include"../../../Parts/SignRing.h"
#include"../CharaBase.h"

class EnemyBase :public CharaBase
{
public:

	EnemyBase() = default;
	// 予兆を必ず止めてから消える。
	~EnemyBase()override{ StopSignEffect(); }

	void Init()override;
	void Update()override;
	void PostUpdate()override;
	void DrawLit()override;
	// 予兆のリング。
	void DrawBright()override;
	// 空中に現れてから着地するまで。
	void UpdateDescend();

	// 降下の始めと終わりに呼ばれる。
	virtual void OnDescendStart() { /* 既定では何もしない */ }
	virtual void OnDescendEnd() { /* 既定では何もしない */ }
	// リングが点になる直前の一発
	void PlayFlareEffect();

	void OutroUpdate()override;
	void OnDefeated(const Math::Vector3& attackerPos);
	void SetTarget(std::shared_ptr<KdGameObject>_target)
	{
		m_wpTarget = _target;
	}
	void SetBaseRot(const Math::Vector3& rot)override
	{
		m_angleY = rot.y;
		UpdateWorldMatrix();
	}

	int GetEditParams()const override { return EditRotY; }

	// ---- スポーン制御 ----
	// group が0なら最初から起きている。1以上ならSpawnerに起こされるまで眠る。
	// delay は起こされてから実際に現れるまでのフレーム数
	void SetSpawnGroup(int group) { m_spawnGroup = group; m_awake = (group == 0); }
	void SetSpawnDelay(int frames) { m_spawnDelay = frames; }

	// スポナーからの通知。自分のグループなら遅延カウントを始める
	void OnSpawnTrigger(int group)override
	{
		if (m_awake || m_triggered) { return; }
		if (group != m_spawnGroup) { return; }
		m_triggered = true;
		m_delayTimer = m_spawnDelay;
	}

	// 眠っている間は行動も描画もしない。
	bool IsAwake()const { return m_awake; }

	// 既に倒されているか。
	// 弾き返した手裏剣の狙い先から外すために使う
	bool IsDefeated()const { return m_isDead; }
	// 眠っている間だけ呼ぶ:遅延を数えて、尽きたら起きる
	void UpdateSpawnWait();

protected:

	bool IsTargetAlive()const;  //ターゲットが生きているか
	void GetTargetInfo(Math::Vector3& outToTarget, float& outDistSqr) const;	// ターゲットへの水平ベクトルと距離の2乗を得る(ターゲットがいなければ距離=FLT_MAX)

	// 指定した座標の足元に床があるか。
	bool IsGroundAt(const Math::Vector3& pos)const;

	// 索敵範囲・攻撃範囲のデバッグ表示。
	void DrawRangeDebug(bool showAttackRange = true);

	// 横の壁にめり込んだら押し戻す。球を縦に3つ並べて足元〜頭まで覆う。
	void PushOutFromWalls();

	// モデルの向きのずれ。
	float ModelYawOffset()const override { return m_ep.modelYawOffset; }

	void SetUpCollider();//当たり判定の登録

	// 体の当たり判定(被弾・押し戻し)をまとめて有効/無効にする。
	void SetBodyColliderEnable(bool enable);

	void SetBumpEnable(bool enable);

	// ---- 予兆 ----
	void PlaySignEffect(float size, float speed);
	void StopSignEffect();
	bool IsSignPlayed()const { return m_signPlayed; }

	// 倒された時の処理(予兆を消す・死亡アニメ)。OnDefeated から呼ばれる。
	void EnterDeadState();

	// 予兆のリングの進み具合を更新する。派生クラスが毎フレーム呼ぶ。
	void UpdateSignRing(float remainFrames, float leadFrames);

	// プレイヤーが自分を通り過ぎたか。死体をいつ消すかの判断に使う
	bool IsPlayerPassed()const;

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 調整値(敵に共通)
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	struct EnemyParams
	{
		// ---- 当たり判定 ----
		// 被弾用。
		Math::Vector3 damageBoxCenter = { 0.0f, 0.9f, 0.0f };
		Math::Vector3 damageBoxExtents = { 0.20f, 0.8f, 0.20f };
		// 体の押し戻し用。
		Math::Vector3 bumpBoxCenter = { 0.0f, 0.9f, 0.0f };
		Math::Vector3 bumpBoxExtents = { 0.35f, 0.85f, 0.35f };
		float bodyRadius = 0.3f;        // 体の半径(プレイヤーとの重なり判定に使う)

		// ---- 移動・索敵 ----
		float moveSpeed = 0.08f;        // 追跡速度
		// 索敵範囲:これより近づくと追跡(忍者なら投げ)を始める。
		float detectRange = 10.0f;
		float groundCheckHigh = 0.3f;   // 行き先の床を探すレイの、足元からの上下の余裕

		// ---- ノックバック(パリィで倒された時) ----
		float knockbackPower = 0.5f;      // 水平初速(飛距離)
		float knockbackUpPower = 0.3f;    // 上向き初速(山なりの高さ)
		float knockbackGravity = 0.016f;  // 吹っ飛び中にかかる落下加速度
		// 倒れてから強制的に消すまでのフレーム数。
		int   deadLifeFrames = 300;
		// 死体を消すまでに、プレイヤーがどれだけ先へ行けばいいか
		float deadPassDist = 8.0f;

		// ---- 予兆のリング ----
		bool  signUseRing = true;      
		float signRingStart = 3.0f;    // 出始めの直径
		float signRingEnd = 0.35f;     // 点になった時の直径
	
		Math::Color signRingColor = { 1.0f, 0.30f, 0.15f, 1.0f };

		// リングが点になる直前に出す一発の光
		bool  flareEnable = true;    
		// 攻撃の何フレーム前に光らせるか。
		float flareLeadFrames = 6.0f;
		float flareSize = 1.0f;      // 大きさ
		float flareSpeed = 1.0f;     // 再生速度(大きいほど早く消える)

		// ---- その他 ----
		// 見た目だけの回転。モデルが前後反転しているぶんを打ち消す。
		float modelYawOffset = 0.0f;
		float spawnEffectSize = 0.2f;
		// ---- 出現(降下) ----
		float spawnDropHeight = 2.5f;     // どれだけ上から落とすか
		float spawnDropGravity = 0.025f;  // 落ちる加速度。
		// 着地の土煙
		float landEffectSize = 1.0f;
		float landEffectSpeed = 1.0f;     // 大きいほど早く消える

		// 読み書きの対象。JSONもImGuiもこの一覧を通る
		template<class F> void Each(F f)
		{
			f("damageBoxCenter",    damageBoxCenter);
			f("damageBoxExtents",   damageBoxExtents);
			f("bumpBoxCenter",      bumpBoxCenter);
			f("bumpBoxExtents",     bumpBoxExtents);
			f("bodyRadius",         bodyRadius);
			f("moveSpeed",          moveSpeed);
			f("detectRange",        detectRange);
			f("groundCheckHigh",    groundCheckHigh);
			f("knockbackPower",     knockbackPower);
			f("knockbackUpPower",   knockbackUpPower);
			f("knockbackGravity",   knockbackGravity);
			f("deadLifeFrames",     deadLifeFrames);
			f("deadPassDist",       deadPassDist);
			f("signUseRing",        signUseRing);
			f("signRingStart",      signRingStart);
			f("signRingEnd",        signRingEnd);
			f("signRingColor",      signRingColor);
			f("flareEnable",        flareEnable);
			f("flareLeadFrames",    flareLeadFrames);
			f("flareSize",          flareSize);
			f("flareSpeed",         flareSpeed);
			f("spawnEffectSize",    spawnEffectSize);
			f("spawnDropHeight",    spawnDropHeight);
			f("spawnDropGravity",   spawnDropGravity);
			f("landEffectSize",     landEffectSize);
			f("landEffectSpeed",    landEffectSpeed);
		}
	};
	EnemyParams m_ep;

	// 攻撃範囲:これより近づくと攻撃。
	float m_attackRange = 1.3f;

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 配置データから決まる設定(ObjectData.json)
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	int  m_spawnGroup = 0;       // 0=最初から出現 / 1以上=Spawnerのグループ番号
	int  m_spawnDelay = 0;       // 起こされてから現れるまでのフレーム数

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 実行時の状態
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// m_modelWork / m_animator / m_pos / m_angleY は CharaBase が持つ
	std::weak_ptr<KdGameObject> m_wpTarget;
	bool          m_isDead = false;

	// ---- 予兆 ----
	std::weak_ptr<KdEffekseerObject> m_wpSignEffect;
	bool m_signPlayed = false;   // この攻撃でもう予兆を出したか
	SignRing m_signRing;
	// リングの進み具合。0=出始め 1=攻撃の瞬間。負なら出していない
	float m_signT = -1.0f;
	// この予兆でもう光らせたか。
	bool  m_flareDone = false;

	// ノックバック速度(重力で放物線を描く)
	Math::Vector3 m_knockbackVel = Math::Vector3::Zero;
	bool m_landed = false;       // 吹っ飛び後に着地したか(着地後は重力を止めて位置固定)
	int  m_deadTimer = 0;        // 倒れてからの経過フレーム。消し忘れを防ぐ保険に使う

	// ---- スポーン制御 ----
	int  m_delayTimer = 0;       // 残りフレーム
	bool m_triggered = false;    // スポナーに起こされたか(二重起動を防ぐ)
	bool m_awake = true;         // 起きているか(眠っている間は行動も描画もしない)

	// ---- 出現(降下) ----
	// 姿は見えるが、まだ起きていない(行動も当たり判定も無い)段階
	bool  m_descending = false;
	float m_landY = 0.0f;        // 降り立つ高さ。配置された位置そのもの
	float m_dropVel = 0.0f;      // 今の落下速度
};
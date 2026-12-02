#include "Swordsman.h"
#include"../../Player/Player.h"
#include"../../../../Scene/SceneManager.h"
#include"../../../../Common/GameColor.h"
#include"../../../../Common/GameSound.h"

void Swordsman::Init()
{
	// 調整値をJSONで上書きする。ファイルが無ければ既定値のまま動く。
	ParamIO::Load(m_ep, "EnemyBase");
	ParamIO::Load(m_p, "Swordsman");

	m_pDebugWire = std::make_unique<KdDebugWireFrame>();
	
	m_modelWork.SetModelData("Asset/Models/Chara/SwordmanV2/SwordmanV2.gltf");

	// 剣メッシュの実寸(AABB)から攻撃判定ボックスを作る
	//当たり判定と剣の根元、剣先を求めるのに使用する
	const KdModelData::Node* swordData = m_modelWork.FindDataNode("Sword00");
	if (swordData && swordData->m_spMesh)
	{
											//剣メッシュの軸に平行な境界ボックス
		const DirectX::BoundingBox& aabb = swordData->m_spMesh->GetBoundingBox();
		m_swordBoxCenter = aabb.Center;
		m_swordBoxExtents = aabb.Extents;
	}

	// ---- 剣の軌跡 ----
	//剣自身からみた根元と剣先のローカル座標
	Math::Vector3 bladeAxis = { 0.0f, 0.0f, m_swordBoxExtents.z };
	m_swordRootLocal = m_swordBoxCenter - bladeAxis;
	m_swordTipLocal = m_swordBoxCenter + bladeAxis;

	m_swordTrail.SetMaterial("Asset/Textures/Trail/TrailSword.png");
	m_swordTrail.SetLength(15);        // 軌跡の残るフレーム数

	//初期アニメーション
	m_animator.SetAnimation(m_modelWork.GetAnimation("Armature|Sword_Idle"), true);

	m_animator.AdvanceTime(m_modelWork.WorkNodes(), 0.0f);   // 0なので時間は進まない

	ApplyDerivedRange();

	SetUpCollider();

	// 置かれた場所へ向きごと移しておく
	UpdateWorldMatrix();
}

// 攻撃範囲と索敵範囲を、溜めの長さとプレイヤーの速度から決める。
void Swordsman::ApplyDerivedRange()
{
	const float playerRunPerFrame = 0.1f;   // Player::m_runSpeed と揃えること
	m_attackRange = 5.0f + WindupTotal() * playerRunPerFrame;   // 溜め1秒なら 11.0
	m_ep.detectRange = m_attackRange + 3.0f;                    // 追跡に入る余地を持たせる
}

void Swordsman::Update()
{
	// 操作説明を読ませている間は止まる。
	if (SceneManager::Instance().IsReadPause()) { return; }

	// 範囲の表示は眠っていても出す。
	DrawRangeDebug();

	// エリアに入られるまで眠る(描画もEnemyBase::DrawLitで止まる)
	if (!IsAwake()) { UpdateSpawnWait(); return; }

	// 倒された後は吹き飛びだけ。ここから下がステートマシン
	if (IsDefeated()) { OutroUpdate(); return; }

	m_holding = IsWindupHolding();

	UpdateByState();

	// ---- 全状態共通の後処理 ----
	// アニメーションを進める(溜めで静止している間は止める)
	m_animator.AdvanceTime(m_modelWork.WorkNodes(), m_holding ? 0.0f : 1.0f);
	m_modelWork.CalcNodeMatrices();

	AdvanceAttackTime();

	PushOutFromWalls();    // 壁にめり込んでいたら押し戻す(行列を作る前に)
	UpdateWorldMatrix();   // ワールド行列を作る
	UpdateSwordTrail();    // 剣行列の保存と軌跡の更新(行列を作った後に呼ぶ)
}

// 溜め終わりで静止している最中か。
// 走り出す直前に一瞬止めると、来るのが読み取りやすくなる
bool Swordsman::IsWindupHolding()const
{
	if (m_state != State::Attack) { return false; }
	if (m_attackTime < m_p.dashBegin) { return false; }

	return (m_holdTime < m_p.windupHold);
}

// 今の状態に対応する更新を呼ぶ。
void Swordsman::UpdateByState()
{
	switch (m_state)
	{
		using enum State;
	case Idle:   UpdateIdle();   break;
	case Chase:  UpdateChase();  break;
	case Attack: UpdateAttack(); break;
	}
}

// 攻撃中は経過フレームを数える。静止中は待ち時間の方を数える
void Swordsman::AdvanceAttackTime()
{
	if (m_state != State::Attack) { return; }

	if (m_holding) { m_holdTime += 1.0f; }
	else           { m_attackTime += 1.0f; }
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 状態マシン
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////

// 状態の切り替え
void Swordsman::ChangeState(State next)
{
	StopSignEffect();

	m_state = next;

	switch (next)
	{
		using enum State;

	case Idle:
		m_animator.SetAnimation(m_modelWork.GetAnimation("Armature|Sword_Idle"), true, 6.0f);
		SetBumpEnable(true);
		break;

	case Chase:
		m_animator.SetAnimation(m_modelWork.GetAnimation("Armature|Jog_Fwd_Loop"), true, 6.0f);
		SetBumpEnable(true);
		break;

	case Attack:
	
		m_animator.SetAnimation(m_modelWork.GetAnimation("Armature|Sword_Dash"), false, 4.0f); // 1回だけ
		SetBumpEnable(false);

		m_attackHit = false;
		m_attackTime = 0.0f;
		m_holdTime = 0.0f;
		m_dashDir = Math::Vector3::Zero;
		break;
	}
}



void Swordsman::UpdateIdle()
{
	if (!IsTargetAlive() || SceneManager::Instance().IsEditMode()) return;
	Math::Vector3 toTarget;
	float distSqr;
	GetTargetInfo(toTarget, distSqr);

	// 索敵範囲に入ったら追跡開始
	if (distSqr < m_ep.detectRange * m_ep.detectRange)
	{
		ChangeState(State::Chase);
	}
}

void Swordsman::UpdateChase()
{
	if (!IsTargetAlive()||SceneManager::Instance().IsEditMode()) { ChangeState(State::Idle); return; }
	Math::Vector3 toTarget;
	float distSqr;
	GetTargetInfo(toTarget, distSqr);

	float detectSqr = m_ep.detectRange * m_ep.detectRange;
	float attackSqr = m_attackRange * m_attackRange;

	// 攻撃範囲まで近づいたら攻撃開始
	if (distSqr < attackSqr)
	{
		ChangeState(State::Attack);
	}
	// 索敵範囲から出られたら待機に戻る
	else if (distSqr > detectSqr)
	{
		ChangeState(State::Idle);
	}
	// 範囲内なら追いかける
	else
	{
		toTarget.Normalize();

		// 移動先に床がある時だけ進む。
		Math::Vector3 nextPos = m_pos + toTarget * m_ep.moveSpeed;
		if (IsGroundAt(nextPos))
		{
			m_pos = nextPos;
		}

		// 進行方向を向く(進めなくても向きは合わせる。縁で立ち止まってもこちらを見ている)
		m_angleY = DirectX::XMConvertToDegrees(atan2f(toTarget.x, toTarget.z));
	}
}

// 攻撃中。溜め → 突進 → 硬直 の3段を、経過フレームで振り分ける
void Swordsman::UpdateAttack()
{
	Math::Vector3 toTarget;
	float distSqr;
	GetTargetInfo(toTarget, distSqr);

	// 予兆のリングは毎フレーム更新する。残り時間から半径を出すため。
	// 溜めが終わると残りが0になり、リングは自動で消える
	UpdateSignRing(WindupTotal() - WindupElapsed(), m_p.signLeadFrames);

	if (m_attackTime < m_p.dashBegin || m_holding)
	{
		UpdateWindup(toTarget);
	}
	else if (m_attackTime <= m_p.dashEnd)
	{
		UpdateDash(toTarget);
	}
	// 硬直の間は何もしない。モーションが終わるのを待つだけ

	if (m_animator.IsAnimationEnd())
	{
		PickNextAfterAttack(distSqr);
	}
}

// 溜め。まだ走り出していない間は相手を向き続け、頃合いで予兆を出す
void Swordsman::UpdateWindup(Math::Vector3 toTarget)
{
	if (toTarget.LengthSquared() > 0.0001f)
	{
		toTarget.Normalize();
		m_angleY = DirectX::XMConvertToDegrees(atan2f(toTarget.x, toTarget.z));
	}

	// 溜めの残りが指定フレームを切ったら予兆を出す。
	// 出し方は EnemyBase が持っている(敵で揃えたいので)
	if (IsSignPlayed()) { return; }
	if (WindupTotal() - WindupElapsed() > m_p.signLeadFrames) { return; }

	PlaySignEffect(m_p.signSize, m_p.signSpeed);
}

// 突進。走り出す最初の1フレームで向きを固定し、以後はまっすぐ進む
void Swordsman::UpdateDash(Math::Vector3 toTarget)
{
	StopSignEffect();   // 走り出した時点で予兆は役目を終える

	const bool isFirstFrame =
		(m_dashDir.LengthSquared() < 0.0001f && toTarget.LengthSquared() > 0.0001f);
	if (isFirstFrame)
	{
		toTarget.Normalize();
		m_dashDir = toTarget;
		m_angleY = DirectX::XMConvertToDegrees(atan2f(m_dashDir.x, m_dashDir.z));

		if (std::shared_ptr<KdSoundInstance3D> se =
			KdAudioManager::Instance().Play3D(GameSound::Sword, m_pos))
		{
			se->SetVolume(GameSound::VolSword);
		}
	}

	// 崖の縁で止まる。
	const Math::Vector3 nextPos = m_pos + m_dashDir * m_p.dashSpeed;
	if (IsGroundAt(nextPos))
	{
		m_pos = nextPos;
	}
}

// 振り終わった後の行き先。追跡に戻して間合いを取り直させる
void Swordsman::PickNextAfterAttack(float distSqr)
{
	if (!IsTargetAlive() || SceneManager::Instance().IsEditMode())
	{
		ChangeState(State::Idle);
		return;
	}

	const bool inRange = (distSqr < m_ep.detectRange * m_ep.detectRange);
	ChangeState(inRange ? State::Chase : State::Idle);
}

// 剣のワールド行列を保存し、軌跡ポリゴンを更新する
void Swordsman::UpdateSwordTrail()
{
	// ---- 当たり判定用にワールド空間の剣行列を保存 ----
	const KdModelWork::Node* swordNode = m_modelWork.FindNode("Sword00");
	if (swordNode) { m_swordMat = swordNode->m_worldTransform * m_mWorld; }

	// ---- 剣の軌跡 ----
	// 振りかぶり～振り抜けの間だけ軌跡を伸ばす(ヒット窓の前後に少し余裕を持たせる)
	bool inTrailWindow = (m_state == State::Attack) &&
		(m_attackTime >= m_p.hitWindowBegin - 10.0f) &&
		(m_attackTime <= m_p.hitWindowEnd + 5.0f);

	if (inTrailWindow && swordNode)
	{
		// 刃の根元と切っ先のワールド座標
		Math::Vector3 rootPos = Math::Vector3::Transform(m_swordRootLocal, m_swordMat);
		Math::Vector3 tipPos = Math::Vector3::Transform(m_swordTipLocal, m_swordMat);

		Math::Matrix mTrail = Math::Matrix::Identity;

		//根元から剣先へのベクトル
		mTrail.Right((tipPos - rootPos) * 2.0f);
		//根元と剣先の中点
		mTrail.Translation((rootPos + tipPos) * 0.5f);

		m_swordTrail.AddPoint(mTrail);
	}
	else
	{
		// 振り終わったら後ろから2個ずつ縮めて消す
		for (int i = 0; i < 2; ++i)
		{
			if (m_swordTrail.GetNumPoints() > 0) { m_swordTrail.DelPointBack(); }
		}
	}
}

// 突進の当たり判定。体の前方に箱を1つ出して、相手に重なっているかを見る
void Swordsman::PostUpdate()
{
	if (!IsAwake()) { return; }       // 眠っている間は当たり判定も無い
	if (IsDefeated()) { return; }     // 倒された後は攻撃の判定を残さない
	if (!IsChargeHitActive()) { return; }

	DirectX::BoundingOrientedBox obb;
	Math::Matrix boxMat;
	MakeChargeBox(obb, boxMat);

	// デバック表示
	if (SceneManager::Instance().IsDebugDraw(DebugDraw::Enemy))
	{
		m_pDebugWire->AddDebugBox(boxMat, m_p.chargeBoxExtents,
			Math::Vector3::Zero, true, kRedColor);
	}

	HitTargetWithCharge(obb);
}

// 今フレーム、当たり判定を出す場面か。
// 突進中の、決められたフレームの間だけ出す
bool Swordsman::IsChargeHitActive()const
{
	if (m_state != State::Attack) { return false; }
	if (m_attackHit) { return false; }

	// まだ走り出していない(向きが決まっていない)間は出さない
	if (m_dashDir.LengthSquared() <= 0.0001f) { return false; }

	return (m_attackTime >= m_p.hitWindowBegin && m_attackTime <= m_p.hitWindowEnd);
}

// 当たり判定の箱を作る。obb が判定用、boxMat がデバッグ表示用
void Swordsman::MakeChargeBox(DirectX::BoundingOrientedBox& obb, Math::Matrix& boxMat)const
{
	const Math::Matrix rot = Math::Matrix::CreateRotationY(
		DirectX::XMConvertToRadians(m_angleY));

	// 箱の高さは腰に合わせる。ノードが取れなかった時は調整値で代用する
	float bodyY = m_pos.y + m_p.chargeBoxOffset.y;
	const KdModelWork::Node* pelvisNode = m_modelWork.FindNode("pelvis");
	if (pelvisNode)
	{
		bodyY = (pelvisNode->m_worldTransform * m_mWorld).Translation().y;
	}

	// 進行方向へ前出しする
	const Math::Vector3 center = Math::Vector3(m_pos.x, bodyY, m_pos.z)
		+ m_dashDir * m_p.chargeBoxOffset.z;

	boxMat = rot;
	boxMat.Translation(center);

	obb.Center = center;
	obb.Extents = { m_p.chargeBoxExtents.x, m_p.chargeBoxExtents.y, m_p.chargeBoxExtents.z };
	obb.Orientation = Math::Quaternion::CreateFromRotationMatrix(rot);
}

// 箱が相手に重なっていたら当てる。
// 相手がパリィ受付中なら、逆にこちらが倒される
void Swordsman::HitTargetWithCharge(const DirectX::BoundingOrientedBox& obb)
{
	KdCollider::BoxInfo atkBox(KdCollider::TypeDamage, obb);

	std::shared_ptr<KdGameObject> spTarget = m_wpTarget.lock();
	if (!spTarget) { return; }

	std::list<KdCollider::CollisionResult> results;
	if (!spTarget->Intersects(atkBox, &results)) { return; }

	// ---- パリィ判定 ----
	// 攻撃が当たった瞬間、相手がパリィ受付中なら攻撃を弾かれて死亡
	if (std::shared_ptr<Player> spPlayer = std::dynamic_pointer_cast<Player>(spTarget);
		spPlayer && spPlayer->IsParrying())
	{
		OnDefeated(spPlayer->GetPos());
		spPlayer->OnParrySuccess(m_pos);
		return;
	}

	spTarget->OnHit();
}

// 空中に現れた時。落下モーションに切り替える。
void Swordsman::OnDescendStart()
{
	m_animator.SetAnimation(m_modelWork.GetAnimation("Armature|Jump_Loop"), true);
}

// 着地した時。構えへ戻す。
void Swordsman::OnDescendEnd()
{
	m_animator.SetAnimation(m_modelWork.GetAnimation("Armature|Sword_Idle"), true, 6.0f);
}

void Swordsman::DrawBright()
{
	EnemyBase::DrawBright();   // 予兆のリング

	KdShaderManager::Instance().m_StandardShader.DrawPolygon(m_swordTrail, Math::Matrix::Identity, EnemyAttackColor);
}

void Swordsman::OutroUpdate()
{
	// 残っている剣の軌跡を縮めて消す
	for (int i = 0; i < 2; ++i)
	{
		if (m_swordTrail.GetNumPoints() > 0) { m_swordTrail.DelPointBack(); }
	}

	//全種類の敵で共通の処理
	EnemyBase::OutroUpdate();

}


#include "Player.h"
#include"../../Camera/CameraBase.h"
#include"../../Stage/Sea/Sea.h"
#include"../../../Scene/SceneManager.h"
#include"../../../main.h"
#include"../../../Common/GameSound.h"

void Player::Init()
{
	// 調整値をJSONで上書きする。ファイルが無ければ既定値のまま動く
	ParamIO::Load(m_p, "Player");

	//デバック用
	m_pDebugWire = std::make_unique<DebugWireFrame>();

	m_predictTrail.SetMaterial(std::make_shared<KdMaterial>());
	m_predictTrail.SetLength(kPredictFrames + 1);
	m_predictTrail.SetPattern(KdTrailPolygon::Trail_Pattern::eBillboard);

	m_modelWork.SetModelData("Asset/Models/Chara/PlayerV2/PlayerV2.gltf");

	m_blobShadow.Init();   // 足元の丸影

	m_animator.SetAnimation(m_modelWork.GetAnimation("Armature|Idle_Loop"), true);
	// 1フレーム目の姿勢
	m_animator.AdvanceTime(m_modelWork.WorkNodes(), 0.0f);   // 0なので時間は進まない
	m_animState = State::Run;
	m_pos = { 0,0,0 };
	m_prevPos = m_pos;
	// 全身を覆うボックスで被弾判定を登録
	DirectX::BoundingBox damageBox;
	damageBox.Center = { 0.0f, 0.9f, 0.0f };
	damageBox.Extents = { 0.20f, 0.8f, 0.20f };

	m_pCollider = std::make_unique<KdCollider>();
	m_pCollider->RegisterCollisionShape("PlayerDamage", damageBox, KdCollider::TypeDamage);

	UpdateWorldMatrix();

	//カウントを待つ
	WaitForStart();
}

void Player::Update()
{
	// パリィのエフェクトを間引く残り時間
	if (m_parryEffectWait > 0) { m_parryEffectWait--; }

	UpdateDebugCapsule();
	UpdateJumpBuffer();
	UpdateAutoRunIfActive();
	UpdateByState();

	// ---- アニメーション経過 ----
	m_animator.AdvanceTime(m_modelWork.WorkNodes(), m_animSpeed);
	UpdateFootstep();

	ApplyPhysics();
	CheckFallDeath();

	// 海面を割ったらしぶき。
	m_splash.Update(m_pos);

	// 罠が参照する先読みの軌跡を作り直す。
	BuildPredictPath();

	UpdateWorldMatrix();
}

// デバック表示
void Player::UpdateDebugCapsule()
{
	if (!SceneManager::Instance().IsDebugDraw(DebugDraw::Player)) { return; }

	m_pDebugWire->AddDebugCapsule(
		m_pos + Math::Vector3(0.0f, 0.3f, 0.0f),
		m_pos + Math::Vector3(0.0f, 1.5f, 0.0f),
		0.3f,
		IsParrying() ? kGreenColor : kRedColor);

	m_predictTrail.ClearPoints();

	for (int n = 0; n + 1 < (int)m_predictPath.size(); n++)
	{
		Math::Vector3 dir = m_predictPath[n + 1] - m_predictPath[n];
		dir.y = 0.0f;
		dir.Normalize();

		Math::Matrix m = Math::Matrix::Identity;
		// KdTrailPolygonは Right の長さの半分を幅にするので2倍で渡す
		m.Right(Math::Vector3::Up.Cross(dir) * m_p.predictBandWidth * 2.0f);
		m.Translation(m_predictPath[n] + Math::Vector3(0, m_p.predictBandLift, 0));

		m_predictTrail.AddPoint(m);
	}
}

// ジャンプの先行入力(ジャンプバッファ)。
void Player::UpdateJumpBuffer()
{
	if (m_jumpBuffer > 0) { m_jumpBuffer--; }
	if (KdInputManager::Instance().IsPress("Space")) { m_jumpBuffer = m_p.jumpBufferFrames; }
}

// 走ってよい状態の時だけ前進する。
void Player::UpdateAutoRunIfActive()
{
	if (m_animState == State::Dead)  { return; }
	if (m_animState == State::Goal)  { return; }
	if (m_animState == State::Wait)  { return; }

	UpdateAutoRun();
}

// 今の状態に対応する更新を呼ぶ。
void Player::UpdateByState()
{
	// 走っている途中で足場が無くなったら、落下の状態へ移す
	if (!m_isGround && m_animState == State::Run)
	{
		ChangeState(State::JumpLoop);
	}

	switch (m_animState)
	{
		using enum State;
	case Run:       UpdateRun();       break;
	case JumpStart: UpdateJumpStart(); break;
	case JumpLoop:  UpdateJumpLoop();  break;
	case Parry:     UpdateParry();     break;
	case Bash:      UpdateBash();      break;
	case Goal:      UpdateGoal();      break;
	case Wait:      UpdateWait();      break;
	}
}

// 重力と、パリィで飛ばされた水平の勢いを位置に反映する。
void Player::ApplyPhysics()
{
	m_pos.y -= m_gravity;
	m_gravity += kGravityAccel;

	m_pos += m_launchVel;
}

// 先読みの軌跡を作る。毎フレーム1回だけ呼ぶ。
void Player::BuildPredictPath()
{
	Math::Vector3 dir = m_p.autoRunDir;
	dir.Normalize();

	Math::Vector3 pos = m_pos;
	float fallSpeed = m_gravity;     // 今の落下速度
	bool  grounded = m_isGround;
	Math::Vector3 launchVel = m_launchVel;   // 横の勢い。

	for (int n = 0; n <= kPredictFrames; n++)
	{
		m_predictPath[n] = pos;

		// ---- 1フレーム進める ----
		pos += dir * m_p.runSpeed;   // 前進
		pos += launchVel;            // パリィで飛ばされた水平の勢い

		if (grounded)
		{
			// 床の上を走っている。足場が続いていれば高さを合わせ、
			// 無くなっていたらそこから落ち始める
			float groundY = 0.0f;
			if (GroundHeightAt(pos, groundY))
			{
				pos.y = groundY;
				launchVel = Math::Vector3::Zero;   // 床に乗ったら横の勢いを消す
			}
			else { grounded = false; fallSpeed = 0.0f; }
			continue;
		}

		// 空中。落ちる
		pos.y -= fallSpeed;
		fallSpeed += kGravityAccel;

		// 落ちた先に床があれば着地させる
		float groundY = 0.0f;
		if (GroundHeightAt(pos, groundY) && pos.y <= groundY)
		{
			pos.y = groundY;
			fallSpeed = 0.0f;
			grounded = true;
			launchVel = Math::Vector3::Zero;
		}
	}

	m_predictMin = m_predictPath[0];
	m_predictMax = m_predictPath[0];
	for (const Math::Vector3& p : m_predictPath)
	{
		m_predictMin = Math::Vector3::Min(m_predictMin, p);
		m_predictMax = Math::Vector3::Max(m_predictMax, p);
	}
	m_predictMax.y += kBodyHeight;   // 判定は頭まで見るので上に伸ばす
}

// 予測を囲む箱に触れているか。箱を相手の半径ぶん膨らませて、中心が入るかで見る
bool Player::PredictBoxTouches(const Math::Vector3& center, float reach)const
{
	return center.x >= m_predictMin.x - reach && center.x <= m_predictMax.x + reach
		&& center.y >= m_predictMin.y - reach && center.y <= m_predictMax.y + reach
		&& center.z >= m_predictMin.z - reach && center.z <= m_predictMax.z + reach;
}

// その位置の真下にある床の高さ。
bool Player::GroundHeightAt(const Math::Vector3& pos, float& outY)const
{
	KdCollider::RayInfo ray;
	ray.m_pos = pos;
	ray.m_pos.y += kStepHeight;
	ray.m_dir = { 0, -1, 0 };
	ray.m_range = kStepHeight + 1.0f;   // 1フレームの落下量より十分長く
	ray.m_type = KdCollider::TypeGround;

	KdCollider::CollisionResult ret;
	if (!PickDeepestHit(SceneManager::Instance().GetObjList(), ray, ret)) { return false; }

	outY = ret.m_hitPos.y;
	return true;
}

// nフレーム後の位置。作り置きしてあるものを返すだけ
const Math::Vector3& Player::PredictPos(int frames)const
{
	const int i = std::clamp(frames, 0, static_cast<int>(m_predictPath.size()) - 1);
	return m_predictPath[i];
}

// 足場から落ちたら死ぬ。
void Player::CheckFallDeath()
{
	if (m_pos.y >= m_groundY - m_p.deathDrop) { return; }

	if (!SceneManager::Instance().IsInvincible())
	{
		Die(DeathCause::Fall);
		return;
	}

	// 無敵中は死なせず、最後に踏んでいた床へ戻す
	SetPos(m_lastGroundPos);
	m_fallSePlayed = false;      // 次に落ちた時また鳴るように
}


Player::ParryAnim Player::PickParryAnim() const
{
	if (!m_isGround) { return ParryAnim::Air; }
	return ParryAnim::Run;
}

const char* Player::ParryAnimName(ParryAnim a)const
{
	switch (a)
	{
	case ParryAnim::Air: return "Armature|JumpParry";
	case ParryAnim::Walk: return "Armature|Parry_Walk";
	case ParryAnim::Run: return "Armature|Parry_Run";
	default:             return "Armature|Shield_OneShot";
	}
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 状態マシン
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////

// 状態の切り替え
// 入口処理(アニメ設定・状態ごとの初期化)は必ずここを通す
void Player::ChangeState(State next, float blendFrames)
{
	// 呼び出し側が指定していれば(0以上なら)そちらを優先する
	auto blend = [blendFrames](float def) { return blendFrames < 0.0f ? def : blendFrames; };

	m_animState = next;
	m_animSpeed = 1.0f;   // 既定に戻す。倍率が要る状態だけ下で上書きする

	switch (next)
	{
		using enum State;
	case Run:
		m_animator.SetAnimation(m_modelWork.GetAnimation("Armature|Sprint_Loop"), true, blend(6.0f));
		break;

	case JumpStart:
		m_gravity = -m_p.jumpPow;   // 上向きの初速を与える
		m_isGround = false;
		if (std::shared_ptr<KdSoundInstance> se = KdAudioManager::Instance().Play(GameSound::Jump))
		{
			se->SetVolume(GameSound::VolJump);
		}
		m_animator.SetAnimation(m_modelWork.GetAnimation("Armature|Jump_Start"), false, blend(3.0f)); // ループしない
		break;

	case JumpLoop:
		m_animator.SetAnimation(m_modelWork.GetAnimation("Armature|Jump_Loop"), true, blend(3.0f));
		break;

	case Parry:
	{
		m_parryAnim = PickParryAnim();

		m_animator.SetAnimation(m_modelWork.GetAnimation(ParryAnimName(m_parryAnim)), false, blend(2.0f));
		if (m_parryAnim == ParryAnim::Air) { m_animSpeed = m_p.jumpParrySpeed; }
		m_parryTime = 0;
		m_parrySucceeded = false;
		break;
	}

	case Bash:
		// パリィ成功の反応モーション
		m_animator.SetAnimation(m_modelWork.GetAnimation("Armature|Shield_Dash"), false, blend(3.0f));
		break;
	case Dead:
		m_animator.SetAnimation(m_modelWork.GetAnimation("Armature|Death01"), false, blend(0.0f));
		break;

	case Goal:
		m_animator.SetAnimation(m_modelWork.GetAnimation("Armature|Idle_Loop"), true, blend(6.0f));
		m_gravity = 0.0f;
		m_launchVel = Math::Vector3::Zero;
		break;

	case Wait:
		// その場で構える。重力は効かせたままにして、着地はさせる
		m_animator.SetAnimation(m_modelWork.GetAnimation("Armature|Idle_Loop"), true, blend(6.0f));
		m_waitTimer = m_p.startWaitFrames;
		m_launchVel = Math::Vector3::Zero;
		break;
	}
	m_animator.AdvanceTime(m_modelWork.WorkNodes(), 0.0f);
}

// 開始前の待機。カウントが終わったら走り出す。
void Player::UpdateWait()
{
	m_jumpBuffer = 0;

	// 暗転中は数えない。
	if (SceneManager::Instance().IsFading()) { return; }

	if (m_waitTimer < 0) { return; }

	if (m_waitTimer > 0) { m_waitTimer--; }

	if (m_waitTimer <= 0) { ChangeState(State::Run); }
}

void Player::UpdateFootstep()
{
	const bool landed = (m_isGround && !m_wasGround);
	m_wasGround = m_isGround;

	if (landed)
	{
		if (std::shared_ptr<KdSoundInstance> se = KdAudioManager::Instance().Play(GameSound::Run))
		{
			se->SetVolume(GameSound::VolLand);
			se->SetPitch(GameSound::PitchLand);
		}
	}

	if (!m_isGround || m_animState != State::Run)
	{
		// 空中では、1歩目がいつでも出せる状態にして待たせる
		m_stepTimer = m_p.stepFrames;
		return;
	}

	// 着地した瞬間は足音を鳴らさない。
	if (landed) { m_stepTimer = 0; return; }

	++m_stepTimer;
	if (m_stepTimer < m_p.stepFrames) { return; }
	m_stepTimer = 0;

	if (std::shared_ptr<KdSoundInstance> se = KdAudioManager::Instance().Play(GameSound::Run))
	{
		se->SetVolume(m_p.footstepVolume);
	}
}

// WASDの入力方向を取得(カメラ変換前。長さ0なら入力なし)
void Player::UpdateAutoRun()
{
	// 編集モード中は止める。
	if (SceneManager::Instance().IsEditMode()) { return; }

	Math::Vector3 dir = m_p.autoRunDir;
	dir.Normalize();

	m_pos += dir * m_p.runSpeed;

	// 左右の入力ぶんだけ横へずらす。
	float side = 0.0f;
	if (KdInputManager::Instance().IsHold("Left")) { side -= 1.0f; }
	if (KdInputManager::Instance().IsHold("Right")) { side += 1.0f; }
	m_pos.x += -side * m_p.sideSpeed;

	// 進行方向へ向き直る。
	TurnTo(DirectX::XMConvertToDegrees(atan2f(dir.x, dir.z)));
}

// 目標の角度へ m_p.turnSpeed ずつ回る。
// 差を -180〜180 に畳んでから向きを決める
void Player::TurnTo(float targetDeg)
{
	float diff = targetDeg - m_angleY;
	if (diff > 180.0f) { diff -= 360.0f; }
	if (diff < -180.0f) { diff += 360.0f; }

	// 残りが1フレームぶんより小さければ、行き過ぎないよう目標に合わせる
	if (fabsf(diff) <= m_p.turnSpeed) { m_angleY = targetDeg; }
	else { m_angleY += (diff > 0.0f) ? m_p.turnSpeed : -m_p.turnSpeed; }

	// 足し引きを続けると範囲から出るので畳み直す
	if (m_angleY > 180.0f) { m_angleY -= 360.0f; }
	if (m_angleY < -180.0f) { m_angleY += 360.0f; }
}

// パリィ入力を受け付けたらtrue(地上のみ)
bool Player::TryParry()
{
	if (SceneManager::Instance().IsEditMode()) { return false; }
	if (!KdInputManager::Instance().IsPress("MouseL")) { return false; }

	ChangeState(State::Parry);
	return true;
}

// ジャンプ入力を受け付けたらtrue(地上のみ)
bool Player::TryJump()
{
	if (SceneManager::Instance().IsEditMode()) { return false; }
	if (!m_isGround) { return false; }

	// 押した瞬間ではなく、覚えておいた入力が残っているかを見る
	if (m_jumpBuffer <= 0) { return false; }

	m_jumpBuffer = 0;   // 使ったら消す。

	ChangeState(State::JumpStart);
	return true;
}

// 走行中。
void Player::UpdateRun()
{
	if (TryParry()) { return; }
	if (TryJump()) { return; }
}

void Player::UpdateJumpStart()
{
	if (TryParry()) { return; }

	// 着地したら走りへ戻る
	if (m_isGround) { ChangeState(State::Run); }

	// 踏み切りが終わったら滞空ループへ
	if (m_animator.IsAnimationEnd()) { ChangeState(State::JumpLoop); }
}

void Player::UpdateJumpLoop()
{
	if (TryParry()) { return; }

	// 着地したら走りへ戻る
	if (m_isGround) { ChangeState(State::Run); }
}

void Player::UpdateParry()
{
	// 受付時間の経過(IsParryingの判定に使う)
	m_parryTime ++;

	if (TryJump()) { return; }

	if (m_animator.IsAnimationEnd())
	{
		m_parrySucceeded = false;
		if (m_isGround) { ChangeState(State::Run); }
		else { ChangeState(State::JumpLoop); }
	}
}

void Player::UpdateBash()
{
	// 受付時間の経過
	m_parryTime ++;

	// 成功直後はモーション中でも次のパリィを出し直せる
	if (m_parrySucceeded && TryParry()) { return; }

	if (TryJump()) { return; }

	// モーションが終わったら通常状態へ戻る
	if  (m_animator.IsAnimationEnd())
	{
		m_parrySucceeded = false;
		if (m_isGround) { ChangeState(State::Run); }
		else { ChangeState(State::JumpLoop); }
	}
}

void Player::PostUpdate()
{
	m_isGround = false;

	UpdateGroundRay();
	UpdateVoidCheck();
	UpdateWallPush();

	// ---- 実移動量を記録 ----
	m_velocity = m_pos - m_prevPos;
	m_prevPos = m_pos;

	// 位置が確定した後に探す。先に撃つと1フレーム前の位置の影になる
	m_blobShadow.Update(m_pos, m_p.blobRange, m_p.blobLift,
		SceneManager::Instance().GetObjList());
}

// 真下へレイを撃ち、床に乗っていたらその高さへ吸着させる
void Player::UpdateGroundRay()
{
	KdCollider::RayInfo ray;
	ray.m_pos = m_pos;
	ray.m_pos.y += kStepHeight;
	ray.m_dir = { 0,-1,0 };
	ray.m_range = m_gravity + kStepHeight;
	ray.m_type = KdCollider::TypeGround;

	// 全オブジェクトへ撃って、レイを一番手前で遮った床を取る
	KdCollider::CollisionResult ret;
	if (PickDeepestHit(SceneManager::Instance().GetObjList(), ray, ret))
	{
		const Math::Vector3 hitPos = ret.m_hitPos;

		//当たっていたらその座標をプレイヤー座標にセット
		m_pos = hitPos;
		m_gravity = 0.0f;
		m_launchVel = Math::Vector3::Zero;
		m_groundY = hitPos.y;
		m_lastGroundPos = hitPos;
		m_isGround = true;
		std::shared_ptr<CameraBase>	spCamera = m_wpCamera.lock();
		if (spCamera)
		{
			spCamera->SetGroundY(m_groundY);
		}
	}
}

// 真下に床があるかを調べて、無ければ落下中と見なす。
void Player::UpdateVoidCheck()
{
	//====================
	//真下に床があるか
	//====================
	// 接地判定と同じ形のレイを、射程だけ長くして撃つ。
	// 当たった位置は使わない
	KdCollider::RayInfo voidRay;
	voidRay.m_pos = m_pos;
	voidRay.m_pos.y += kStepHeight;
	voidRay.m_dir = { 0,-1,0 };
	voidRay.m_range = m_p.groundSearchRange;
	voidRay.m_type = KdCollider::TypeGround;

	bool groundBelow = false;
	for (auto& obj : SceneManager::Instance().GetObjList())
	{
		std::list<KdCollider::CollisionResult> results;
		if (obj->Intersects(voidRay, &results))
		{
			groundBelow = true;
			break;               
		}
	}
	
	// 「どれだけ落ちたか」との組み合わせで判断する
	m_overVoid = (!m_isGround && !groundBelow);

	if (std::shared_ptr<CameraBase> spCamera = m_wpCamera.lock())
	{
		spCamera->SetOverVoid(m_overVoid);
	}

	// 落下音。
	// 最後に立っていた高さから十分落ちたことも条件にする
	if (m_isGround)
	{
		m_fallSePlayed = false;   
	}
	else if (!m_fallSePlayed && m_overVoid && m_pos.y < m_groundY - m_p.fallSeDrop)
	{
		m_fallSePlayed = true;
		if (std::shared_ptr<KdSoundInstance> se = KdAudioManager::Instance().Play(GameSound::Fall))
		{
			se->SetVolume(GameSound::VolFall);
		}
	}
}

// 体を覆う球3つで壁にめり込んだ分を押し返す。頭上の足場もここで見る
void Player::UpdateWallPush()
{
	//================
	//横の壁判定(球を縦に3つ並べて、足元〜頭まで覆う)
	//================
	const float sphereRadius = 0.3f;
	const std::array sphereHeights = { 0.3f, 0.9f, 1.5f };   // 足元 / 胴 / 頭

	const UINT bumpType = KdCollider::TypeGround;

	for (float h : sphereHeights)
	{
		KdCollider::SphereInfo sphere;
		sphere.m_sphere.Center = m_pos;
		sphere.m_sphere.Center.y += h;
		sphere.m_sphere.Radius = sphereRadius;
		sphere.m_type = bumpType;

		//デバック
		//m_pDebugWire->AddDebugSphere(sphere.m_sphere.Center, sphere.m_sphere.Radius);

		// この球で一番深くめり込んだ相手を探す
		KdCollider::CollisionResult ret;
		if (PickDeepestHit(SceneManager::Instance().GetObjList(), sphere, ret))
		{
			const float sphereOverlap = ret.m_overlapDistance;
			Math::Vector3 hitDir = ret.m_hitDir;

			// ---- 天井 ----
			// 押し戻す向きが下を向いている＝上から当たった＝頭上の足場
			if (m_gravity < 0.0f && hitDir.y < -0.7f)
			{
				m_pos.y += hitDir.y * sphereOverlap;   // 下へ押し出す
				m_gravity = 0.0f;                      // 次フレームから落ち始める
			}


			hitDir.y = 0;

	
			//横向きがある時だけ押す。
			if (hitDir.LengthSquared() > 0.0001f)
			{
				hitDir.Normalize();
				m_pos += hitDir * sphereOverlap;
			}
		}
	}
}

// ゴールに触れた。止まって溶け始める
void Player::OnGoal()
{
	if (m_animState == State::Goal) { return; }

	m_dissolve = 0.0f;
	ChangeState(State::Goal);
}

// 溶ける進み具合を進める
void Player::UpdateGoal()
{
	if (m_dissolve >= 1.0f) { return; }

	m_dissolve += 1.0f / m_p.dissolveFrames;
	if (m_dissolve > 1.0f) { m_dissolve = 1.0f; }
}

void Player::DrawLit()
{
	if (m_animState == State::Goal)
	{
		KdShaderManager::Instance().m_StandardShader.SetDissolve(m_dissolve, nullptr, &m_p.dissolveEdge);
		KdShaderManager::Instance().m_StandardShader.DrawModel(m_modelWork, m_mWorld);
		KdShaderManager::Instance().m_StandardShader.SetDissolve(0.0f);   // 他のモデルに残さない
		return;
	}

	KdShaderManager::Instance().m_StandardShader.DrawModel(m_modelWork, m_mWorld);
}

// 丸影を描く。
void Player::DrawEffect()
{
	if (m_animState == State::Goal) { return; }   // 消えていく演出中は出さない

	m_blobShadow.Draw(m_p.blobSize, m_p.blobFadeHeight,
		m_p.blobMinScale, m_p.blobAlpha);

	// 先読みの軌跡。デバッグ表示が入っている間だけ
	if (SceneManager::Instance().IsDebugDraw(DebugDraw::Player))
	{
		KdShaderManager::Instance().m_StandardShader.DrawPolygon(
			m_predictTrail, Math::Matrix::Identity, kRedColor);
	}
}

void Player::OnHit()
{
	HitBy(DeathCause::Hit);
}

void Player::OnShot()
{
	HitBy(DeathCause::Shot);
}

// 死亡処理
void Player::Die(DeathCause cause)
{
	if (m_alive == false) { return; }

	m_deathCause = cause ;

	// 奈落で落ちた時は斬撃のエフェクトを出さない。
	if (cause != DeathCause::Fall) { PlayHitEffect(); }
	// 敵撃破と同じ素材をピッチを下げて使う。
	if (std::shared_ptr<KdSoundInstance> se = KdAudioManager::Instance().Play(GameSound::Hit))
	{
		se->SetVolume(GameSound::VolPlayerDown);
		se->SetPitch(GameSound::PitchPlayerDown);
	}

	ChangeState(State::Dead);
	m_alive = false;
}

void Player::Respawn(const Math::Vector3& pos)
{
	ChangeState(State::Wait, 0.0f);
	m_pos = pos;
	m_gravity = 0;
	m_launchVel = Math::Vector3::Zero;
	m_alive = true;
	m_isGround = true;
	m_groundY = pos.y;       // 高い場所で復帰した瞬間に、落下カメラが誤作動しないように
	m_fallSePlayed = false;

	// カメラの向きを起動時へ戻す。
	if (std::shared_ptr<CameraBase> spCamera = m_wpCamera.lock())
	{
		spCamera->ResetAngle();
	}
}

void Player::OnParrySuccess(const Math::Vector3& attackerPos)
{
	// 受付時間をリフレッシュ:ほぼ同時に来た別の攻撃も、同じパリィでまとめて弾ける
	m_parryTime = 0;

	// モーション中でも次のパリィを出し直せるようにする
	m_parrySucceeded = true;

	if (std::shared_ptr<KdSoundInstance> se = KdAudioManager::Instance().Play(GameSound::Parry))
	{
		se->SetVolume(GameSound::VolParry);
	}

	// カメラを揺らす。
	// 溜め込む形なので、ほぼ同時に複数弾いた時は自動的に強く揺れる
	if (std::shared_ptr<CameraBase> spCamera = m_wpCamera.lock())
	{
		spCamera->AddTrauma(m_p.parryTrauma);
	}

	// 成功の反応モーション(シールドバッシュ)へ
	ChangeState(State::Bash);

	ParryEffect(attackerPos);
}

void Player::LaunchUp(float power)
{
	Launch({ 0,power,0 });
}

void Player::Launch(const Math::Vector3& vel)
{
	m_gravity =	-vel.y;
	m_launchVel = { vel.x,0.0f,vel.z };
	m_isGround = false;
	ChangeState(State::JumpLoop);
}

void Player::ParryEffect(const Math::Vector3& attackerPos)
{
	if (m_p.parryEffectEnable && m_parryEffectWait <= 0)
	{
		m_parryEffectWait = m_p.parryEffectSpan;
		PlayParryEffect(attackerPos);
	}

	Math::Vector3 toTarget = attackerPos - m_pos;
	toTarget.y = 0.0f;
	m_angleY = DirectX::XMConvertToDegrees(atan2f(toTarget.x, toTarget.z));
}

// 実際にエフェクトを出す
void Player::PlayParryEffect(const Math::Vector3& attackerPos)
{
	//XZ平面で敵の方向を計算してエフェクトをY軸回転
	Math::Vector3 dir = attackerPos - m_pos;
	dir.y = 0.0f;
	float angleY = atan2f(dir.x, dir.z);
	dir.Normalize();

	std::weak_ptr<KdEffekseerObject> wpEfk = KdEffekseerManager::GetInstance().Play(
		"Parry.efk",
		m_pos + Math::Vector3(0, 1.0f, 0) + dir * m_p.parryEffectDist,   // 再生位置
		m_p.parryEffectSize,
		m_p.parryEffectSpeed,
		false               // ループ
	);

	// エフェクトを敵のいる方向へY軸回転
	if (std::shared_ptr<KdEffekseerObject> spEfk = wpEfk.lock())
	{
		KdEffekseerManager::GetInstance().SetRotation(spEfk->GetHandle(), Math::Vector3::Up, angleY);
	}
	//プレイヤーの向きををパリィした敵の方向へ回転
	m_angleY = DirectX::XMConvertToDegrees(angleY);
}

void Player::PlayHitEffect()const
{
	KdEffekseerManager::GetInstance().Play(
		"Hit.efk",
		m_pos + Math::Vector3(0, 1.0f, 0),   // 再生位置
		m_p.hitEffectSize,
		m_p.hitEffectSpeed,
		false               // ループ
	);
}

void Player::HitBy(DeathCause cause)
{
	if (SceneManager::Instance().IsInvincible()) { return; }
	if (IsParrying()) { return; }
	if (m_animState == State::Goal) { return; }

	Die(cause);
}

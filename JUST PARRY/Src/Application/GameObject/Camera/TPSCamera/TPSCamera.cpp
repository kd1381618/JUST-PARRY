#include "TPSCamera.h"
#include "../../../Scene/SceneManager.h"

void TPSCamera::Init()
{
	// 親クラスの初期化呼び出し
	CameraBase::Init();

	// 調整値をJSONで上書きする。ファイルが無ければ既定値のまま動く
	ParamIO::Load(m_p, "TPSCamera");

	// 注視点
	m_mLocalPos = Math::Matrix::CreateTranslation(m_p.eyeOffset);

	// 起動時の向き。リトライの時と同じ所を通す
	ResetAngle();

	SetCursorPos(m_FixMousePos.x, m_FixMousePos.y);
}

void TPSCamera::PostUpdate()
{
	// 編集モード中はプレイヤー追従をやめて自由カメラにする
	if (SceneManager::Instance().IsEditMode())
	{
		UpdateFreeCamera();
		return;
	}
	m_wasEdit = false;   // 通常モードに戻ったら「編集に入った瞬間」フラグをリセット

	if (GetAsyncKeyState(VK_CONTROL))
	{
		m_mouseMoveFlg = true;
	}
	else
	{
		m_mouseMoveFlg = false;
	}
	// ターゲットの行列(有効な場合利用する)
	Math::Matrix								_targetMat = Math::Matrix::Identity;
	const std::shared_ptr<const KdGameObject>	_spTarget = m_wpTarget.lock();
	if (_spTarget)
	{
		_targetMat = Math::Matrix::CreateTranslation(_spTarget->GetPos());
	}

	// プレイヤーが落下ラインより下なら、追従をやめて見下ろすカメラに切り替える。
	if (_spTarget && UpdateFallCamera(_spTarget->GetPos()))
	{
		return;
	}

	// カメラの回転
	// Ctrl押してない かつ 編集モードじゃない かつ UIにマウスを渡していない 時だけ
	// マウスでカメラを回す。
	// (編集モード中はImGuiを、ゴール画面中はボタンを操作させる)
	if (m_mouseMoveFlg == false
		&& !SceneManager::Instance().IsEditMode()
		&& !SceneManager::Instance().IsCursorFree())
	{
		UpdateRotateByMouse();
	}
	m_mRotation = GetRotationMatrix();
	m_mWorld = m_mLocalPos * m_mRotation * _targetMat;

	// 地形に遮られたらカメラをプレイヤー側へ寄せる
	if (_spTarget)
	{
		UpdateAvoidTerrain(_spTarget->GetPos());
	}
}

// カメラとプレイヤーの間に地形があったら、その手前までカメラを寄せる。
void TPSCamera::UpdateAvoidTerrain(const Math::Vector3& targetPos)
{
	// 注視点(プレイヤーの少し上)。ここから見て、どこまで下がれるかを調べる
	Math::Vector3 eye = targetPos;
	eye.y += m_p.eyeOffset.y;

	Math::Vector3 camPos = GetPos();
	Math::Vector3 toCam = camPos - eye;
	float dist = toCam.Length();
	if (dist < 0.001f) { return; }
	toCam /= dist;

	KdCollider::RayInfo rayInfo;
	rayInfo.m_pos = eye;
	rayInfo.m_dir = toCam;
	rayInfo.m_range = dist;
	rayInfo.m_type = KdCollider::TypeGround;

	// 全対象を調べて「一番手前の交点」を採用する
	float nearest = dist;
	bool hit = false;
	// 登録リストではなくシーン全体を見る。
	for (auto& spGameObj : SceneManager::Instance().GetObjList())
	{
		std::list<KdCollider::CollisionResult> retRayList;
		if (!spGameObj->Intersects(rayInfo, &retRayList)) { continue; }

		for (const auto& ret : retRayList)
		{
			float d = Math::Vector3::Distance(eye, ret.m_hitPos);
			if (d < nearest) { nearest = d; hit = true; }
		}
	}

	if (!hit) { return; }

	// 壁の手前に置く。下限を設ける
	float newDist = nearest - m_p.camWallOffset;
	if (newDist < m_p.camMinDist) { newDist = m_p.camMinDist; }
	if (newDist > dist) { return; }   

	SetPos(eye + toCam * newDist);
}

// 落下中のカメラ。追従をやめてその場に留まり、落ちていくプレイヤーを見下ろす。
bool TPSCamera::UpdateFallCamera(const Math::Vector3& targetPos)
{
	// 真下に床があるなら
	if (!m_overVoid) { return false; }

	// 最後に立っていた地面から fallCamDrop 以上落ちたら発動。
	// 谷を飛び越えている最中も床は無いので、落差でそれと区別する
	const float stopY = m_groundY - m_p.fallCamDrop;
	if (targetPos.y >= stopY) { return false; }   // まだ落ちきってない

	// カメラの位置:高さだけ止めて、水平は今までどおりプレイヤーを追う
	Math::Vector3 stopPos = targetPos;
	stopPos.y = stopY;
	Math::Matrix stopMat = Math::Matrix::CreateTranslation(stopPos);

	// 通常と同じ組み立てでカメラ位置を求める
	Math::Matrix camMat = m_mLocalPos * GetRotationMatrix() * stopMat;
	Math::Vector3 camPos = camMat.Translation();

	// カメラから見た「落ちていくプレイヤー」の方向
	Math::Vector3 toTarget = targetPos - camPos;
	float len = toTarget.Length();
	if (len < 0.001f) { return false; }   // ほぼ同じ位置なら向きが作れない

	// 横向き(Yaw)と見下ろし(Pitch)を角度で求める。
	float yaw = atan2f(toTarget.x, toTarget.z);
	float pitch = -asinf(toTarget.y / len);

	m_mRotation = Math::Matrix::CreateRotationX(pitch) * Math::Matrix::CreateRotationY(yaw);
	m_mWorld = m_mRotation * Math::Matrix::CreateTranslation(camPos);

	return true;
}
// 編集モード中の自由カメラ:常時WASD移動 + 右クリック中だけ見回し
void TPSCamera::UpdateFreeCamera()
{
	// 今のカメラ位置を引き継ぐ(ワープ防止)
	if (!m_wasEdit) { m_freePos = GetPos(); }
	m_wasEdit = true;

	// ---- 視点回転:右クリック中だけ ----
	bool nowLook = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
	if (nowLook)
	{
		if (!m_wasLook)
		{
			// 押した瞬間はカーソルを中央へ寄せる
			SetCursorPos(m_FixMousePos.x, m_FixMousePos.y);
		}
		else
		{
			POINT p; GetCursorPos(&p);
			m_DegAng.y += static_cast<float>(p.x - m_FixMousePos.x) * m_cp.mouseSense;
			m_DegAng.x += static_cast<float>(p.y - m_FixMousePos.y) * m_cp.mouseSense;
			m_DegAng.x = std::clamp(m_DegAng.x, -m_p.freePitchLimit, m_p.freePitchLimit);
			SetCursorPos(m_FixMousePos.x, m_FixMousePos.y);
		}
	}
	m_wasLook = nowLook;

	// 回転行列(m_DegAngから)
	m_mRotation = GetRotationMatrix();

	// ---- WASDで移動(常時) / Space=上 Ctrl=下 / Shift=速く ----
	Math::Vector3 fwd   = m_mRotation.Backward();
	Math::Vector3 right = m_mRotation.Right();

	float sp = m_p.freeMoveSpeed;
	if (GetAsyncKeyState(VK_SHIFT) & 0x8000) { sp *= m_p.freeFastRate; }
	if (GetAsyncKeyState('W')       & 0x8000) { m_freePos += fwd   * sp; }
	if (GetAsyncKeyState('S')       & 0x8000) { m_freePos -= fwd   * sp; }
	if (GetAsyncKeyState('D')       & 0x8000) { m_freePos += right * sp; }
	if (GetAsyncKeyState('A')       & 0x8000) { m_freePos -= right * sp; }
	if (GetAsyncKeyState(VK_SPACE)   & 0x8000) { m_freePos.y += sp; }
	if (GetAsyncKeyState(VK_CONTROL) & 0x8000) { m_freePos.y -= sp; }

	m_mWorld = m_mRotation * Math::Matrix::CreateTranslation(m_freePos);
}

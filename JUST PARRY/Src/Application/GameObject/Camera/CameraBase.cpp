#include "CameraBase.h"
#include "../../Common/MousePos.h"

void CameraBase::Init()
{
	// 調整値をJSONで上書きする。ファイルが無ければ既定値のまま動く
	ParamIO::Load(m_cp, "CameraBase");

	if (!m_spCamera)
	{
		m_spCamera = std::make_shared<KdCamera>();
	}

	// 射影行列を作り直す。
	m_spCamera->SetProjectionMatrix(60.0f, 4000.0f, 0.2f);

	// 被写界深度(DoF)を切る。
	m_spCamera->SetFocus(0.0f, 0.0f, 100000.0f);

	// 視点を回す時の基準になる「画面中央」。
	m_FixMousePos = MousePos::Center();
}

void CameraBase::PreDraw()
{
	if (!m_spCamera) { return; }

	m_spCamera->SetCameraMatrix(CalcShakenMatrix());
	m_spCamera->SetToShader();
}

void CameraBase::AddTrauma(float amount)
{
	m_trauma += amount;
	if (m_trauma > 1.0f) { m_trauma = 1.0f; }
}

// 揺れを乗せたカメラ行列を作る
Math::Matrix CameraBase::CalcShakenMatrix()
{
	if (m_trauma <= 0.0f) { return m_mWorld; }

	// ずれ幅は trauma の3乗。
	const float shake = m_trauma * m_trauma * m_trauma;

	// 呼ばれるたびに符号を反転してから乱数を掛ける。
	auto noise = [this]()
	{
		m_shakeSign = -m_shakeSign;
		return static_cast<float>(m_shakeSign) * KdRandom::GetFloat(0.0f,1.0f);
	};

	Math::Vector3 right = m_mWorld.Right();
	Math::Vector3 up = m_mWorld.Up();
	Math::Vector3 back = m_mWorld.Backward();
	right.Normalize();
	up.Normalize();
	back.Normalize();

	Math::Vector3 offset = right * (noise() * m_cp.shakePower * shake)
		+ up * (noise() * m_cp.shakePower * shake);

	// 少し傾けも加える。位置のずれだけより衝撃が伝わる
	Math::Matrix roll = Math::Matrix::CreateFromAxisAngle(
		back, DirectX::XMConvertToRadians(noise() * m_cp.shakeAngle * shake));

	Math::Matrix shaken = roll * m_mWorld;
	// rollを掛けると平行移動まで回ってしまうので、位置は入れ直す
	shaken.Translation(m_mWorld.Translation() + offset);

	// 揺れを進める。ここで減らせるのはPreDrawが1フレームに1回だから
	m_trauma -= m_cp.traumaDecay;
	if (m_trauma < 0.0f) { m_trauma = 0.0f; }

	return shaken;
}

void CameraBase::SetTarget(const std::shared_ptr<KdGameObject>& target)
{
	if (!target) { return; }

	m_wpTarget = target;
}

void CameraBase::UpdateRotateByMouse()
{
	// マウスでカメラを回転させる処理
	POINT _nowPos;
	GetCursorPos(&_nowPos);

	POINT _mouseMove{};
	_mouseMove.x = _nowPos.x - m_FixMousePos.x;
	_mouseMove.y = _nowPos.y - m_FixMousePos.y;

	SetCursorPos(m_FixMousePos.x, m_FixMousePos.y);

	// 実際にカメラを回転させる処理
	m_DegAng.x += static_cast<float>(_mouseMove.y) * m_cp.mouseSense;
	m_DegAng.y += static_cast<float>(_mouseMove.x) * m_cp.mouseSense;

	// 回転制御
	m_DegAng.x = std::clamp(m_DegAng.x, m_cp.pitchMin, m_cp.pitchMax);
}
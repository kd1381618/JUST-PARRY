#include "TitleCamera.h"

void TitleCamera::Init()
{
	CameraBase::Init();

	// 調整値をJSONで上書きする。ファイルが無ければ既定値のまま動く
	ParamIO::Load(m_p, "TitleCamera");

	m_angle = m_p.startAngle;
}

void TitleCamera::PostUpdate()
{
	m_angle += m_p.orbitSpeed;
	if (m_angle >= 360.0f) { m_angle -= 360.0f; }

	const float rad = DirectX::XMConvertToRadians(m_angle);

	// 中心の周りを水平に回りながら、height のぶん上から見下ろす
	Math::Vector3 eye = m_center;
	eye.x += sinf(rad) * m_p.radius;
	eye.z += cosf(rad) * m_p.radius;
	eye.y += m_p.height;

	// 見る先。中心より上を狙うと、3体が画面の下に下がってロゴと重ならない
	Math::Vector3 lookAt = m_center;
	lookAt.y += m_p.lookUp;

	// 中心を向く行列。
	Math::Vector3 toEye = eye - lookAt;
	toEye.Normalize();

	m_mWorld = Math::Matrix::CreateWorld(eye, toEye, Math::Vector3::Up);
}

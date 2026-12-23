#include"DebugWireFrame.h"

void DebugWireFrame::AddDebugCylinder(const Math::Matrix& mat, float radius,
	float centerY, float halfHeight, const Math::Color& col, int div)
{
	const float lo = centerY - halfHeight;
	const float hi = centerY + halfHeight;

	Math::Vector3 prevLo;
	Math::Vector3 prevHi;

	for (int i = 0; i <= div; i++)
	{
		const float rad = i / (float)div * 2.0f * DirectX::XM_PI;
		const float x = cosf(rad)*radius ;
		const float z = sinf(rad)*radius ;

		const Math::Vector3 wLo = Math::Vector3::Transform(Math::Vector3(x, lo, z), mat);
		const Math::Vector3 wHi = Math::Vector3::Transform(Math::Vector3(x, hi, z), mat);

		if (i > 0)
		{
			AddDebugLine(prevLo, wLo, col);
			AddDebugLine(prevHi, wHi, col);
		}

		if (i % (div / 4) == 0) { AddDebugLine(wLo, wHi, col); }

		prevLo = wLo;
		prevHi = wHi;
	}
}

void DebugWireFrame::AddDebugCapsule(const Math::Vector3& a, const Math::Vector3& b,
	float radius, const Math::Color& col)
{
	AddDebugSphere(a, radius, col);
	AddDebugSphere(b, radius, col);

	Math::Vector3 axis = b - a;
	if (axis.LengthSquared() < 0.000001f) { return; }
	axis.Normalize();

	const Math::Vector3 base = (fabsf(axis.y) > 0.99f)
		? Math::Vector3::Right
		: Math::Vector3::Up;

	Math::Vector3 u = axis.Cross(base);
	u.Normalize();
	Math::Vector3 w = axis.Cross(u);

	AddDebugLine(a + u * radius, b + u * radius, col);
	AddDebugLine(a - u * radius, b - u * radius, col);
	AddDebugLine(a + w * radius, b + w * radius, col);
	AddDebugLine(a - w * radius, b - w * radius, col);
}
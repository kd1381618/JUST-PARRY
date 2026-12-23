#pragma once

class DebugWireFrame : public KdDebugWireFrame
{
public:

	void AddDebugCylinder(const Math::Matrix& mat, float radius,
		float centerY, float halfHeight,
		const Math::Color& col = kWhiteColor, int div = 16);

	void AddDebugCapsule(const Math::Vector3& a, const Math::Vector3& b,
		float radius, const Math::Color& col = kWhiteColor);
};
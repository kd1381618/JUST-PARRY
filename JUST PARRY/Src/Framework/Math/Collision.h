#pragma once

inline float DistSqrPointToSegment(
	const Math::Vector3& a, const Math::Vector3& b, const Math::Vector3& p)
{
	Math::Vector3 d = b - a;
	Math::Vector3 ap = p - a;

	float dd = d.Dot(d);
	if (dd < 0.000001f) { return ap.LengthSquared() ; }

	float t = ap.Dot(d)/dd ;
	t = std::clamp(t, 0.0f, 1.0f);

	Math::Vector3 nearest = a + d * t;

	return (p - nearest).LengthSquared();
}

inline bool IntersectsSegmentCylinder(
	const Math::Vector3& a, const Math::Vector3& b,
	float centerY, float halfHeight, float radius)
{
	const float lo = centerY - halfHeight;
	const float hi = centerY + halfHeight;

	const float dy = b.y - a.y;

	float tMin = 0.0f;
	float tMax = 1.0f;

	if (fabsf(dy) < 0.000001f)
	{
		if (a.y<lo || a.y>hi) { return false; }
	}
	else
	{
		float t0 = (lo - a.y) / dy;
		float t1 = (hi - a.y) / dy;
		if (t0 > t1) { std::swap(t0, t1); }

		tMin = std::max(tMin, t0);
		tMax = std::min(tMax, t1);
		if (tMin > tMax) { return false; }
	}

	const Math::Vector3 d = b - a;
	Math::Vector3 p0 = a + d * tMin;
	Math::Vector3 p1 = a + d * tMax;
	p0.y = 0.0f;
	p1.y = 0.0f;

	return DistSqrPointToSegment(p0, p1, Math::Vector3::Zero) <= radius * radius;
}

#pragma once

// 当たり判定の結果から「一番深くめり込んだもの」を1つ選ぶ。
inline bool PickDeepestHit(const std::list<KdCollider::CollisionResult>& results,
	KdCollider::CollisionResult& out)
{
	float maxOverlap = 0.0f;
	bool found = false;

	for (const KdCollider::CollisionResult& ret : results)
	{
		if (maxOverlap < ret.m_overlapDistance)
		{
			maxOverlap = ret.m_overlapDistance;
			out = ret;
			found = true;
		}
	}
	return found;
}

// objList 全部に形(レイ/球)を当てて、一番深い結果を返す。
template<class ShapeInfo>
inline bool PickDeepestHit(const std::list<std::shared_ptr<KdGameObject>>& objList,
	const ShapeInfo& shape, KdCollider::CollisionResult& out,
	const KdGameObject* skip = nullptr)
{
	std::list<KdCollider::CollisionResult> results;

	for (const std::shared_ptr<KdGameObject>& obj : objList)
	{
		if (obj.get() == skip) { continue; }
		
		obj->Intersects(shape, &results);
	}
	return PickDeepestHit(results, out);
}

#include "KdAnimation.h"
#include "../Direct3D/KdModel.h"

// 二分探索で、指定時間から次の配列要素のKeyIndexを求める関数
// list		… キー配列
// time		… 時間
// 戻り値	… 次の配列要素のIndex
template<class T>
int BinarySearchNextAnimKey(const std::vector<T>& list, float time)
{
	int low = 0;
	int high = (int)list.size();
	while (low < high)
	{
		int mid = (low + high) / 2;
		float midTime = list[mid].m_time;

		if (midTime <= time) low = mid + 1;
		else high = mid;
	}
	return low;
}

bool KdAnimationData::Node::InterpolateTranslations(Math::Vector3& result, float time)
{
	if (m_translations.size() == 0)return false;

	// キー位置検索
	UINT keyIdx = BinarySearchNextAnimKey(m_translations, time);

	// 先頭のキーなら、先頭のデータを返す
	if (keyIdx == 0) {
		result = m_translations.front().m_vec;
		return true;
	}
	// 配列外のキーなら、最後のデータを返す
	else if (keyIdx >= m_translations.size()) {
		result = m_translations.back().m_vec;
		return true;
	}
	// それ以外(中間の時間)なら、その時間の値を補間計算で求める
	else {
		auto& prev = m_translations[keyIdx - 1];	// 前のキー
		auto& next = m_translations[keyIdx];		// 次のキー
		// 前のキーと次のキーの時間から、0～1間の時間を求める
		float f = (time - prev.m_time) / (next.m_time - prev.m_time);
		// 補間
		result = DirectX::XMVectorLerp(
			prev.m_vec,
			next.m_vec,
			f
		);
	}

	return true;
}

bool KdAnimationData::Node::InterpolateRotations(Math::Quaternion& result, float time)
{
	if (m_rotations.size() == 0)return false;

	// キー位置検索
	UINT keyIdx = BinarySearchNextAnimKey(m_rotations, time);
	// 先頭のキーなら、先頭のデータを返す
	if (keyIdx == 0) {
		result = m_rotations.front().m_quat;
	}
	// 配列外のキーなら、最後のデータを返す
	else if (keyIdx >= m_rotations.size()) {
		result = m_rotations.back().m_quat;
	}
	// それ以外(中間の時間)なら、その時間の値を補間計算で求める
	else {
		auto& prev = m_rotations[keyIdx - 1];	// 前のキー
		auto& next = m_rotations[keyIdx];		// 次のキー
		// 前のキーと次のキーの時間から、0～1間の時間を求める
		float f = (time - prev.m_time) / (next.m_time - prev.m_time);
		// 補間
		result = DirectX::XMQuaternionSlerp(
			prev.m_quat,
			next.m_quat,
			f
		);
	}

	return true;
}

bool KdAnimationData::Node::InterpolateScales(Math::Vector3& result, float time)
{
	if (m_scales.size() == 0)return false;

	// キー位置検索
	UINT keyIdx = BinarySearchNextAnimKey(m_scales, time);

	// 先頭のキーなら、先頭のデータを返す
	if (keyIdx == 0) {
		result = m_scales.front().m_vec;
		return true;
	}
	// 配列外のキーなら、最後のデータを返す
	else if (keyIdx >= m_scales.size()) {
		result = m_scales.back().m_vec;
		return true;
	}
	// それ以外(中間の時間)なら、その時間の値を補間計算で求める
	else {
		auto& prev = m_scales[keyIdx - 1];	// 前のキー
		auto& next = m_scales[keyIdx];		// 次のキー
		// 前のキーと次のキーの時間から、0～1間の時間を求める
		float f = (time - prev.m_time) / (next.m_time - prev.m_time);
		// 補間
		result = DirectX::XMVectorLerp(
			prev.m_vec,
			next.m_vec,
			f
		);
	}

	return true;
}

void KdAnimationData::Node::Interpolate(Math::Matrix& rDst, float time)
{
	// ベクターによる拡縮補間
	bool isChange = false;
	Math::Matrix scale;
	Math::Vector3 resultVec;
	if (InterpolateScales(resultVec, time))
	{
		scale = scale.CreateScale(resultVec);
		isChange = true;
	}

	// クォタニオンによる回転補間
	Math::Matrix rotate;
	Math::Quaternion resultQuat;
	if (InterpolateRotations(resultQuat, time))
	{
		rotate = rotate.CreateFromQuaternion(resultQuat);
		isChange = true;
	}

	// ベクターによる座標補間
	Math::Matrix trans;
	if (InterpolateTranslations(resultVec, time))
	{
		trans = trans.CreateTranslation(resultVec);
		isChange = true;
	}

	if (isChange)
	{
		rDst = scale * rotate * trans;
	}
}

// 2つの姿勢の間を補間する。
//拡縮/回転/位置 に分解して、回転だけSlerpする
static Math::Matrix LerpTransform(Math::Matrix a ,Math::Matrix b, float t)
{
	Math::Vector3 scaleA, scaleB, transA, transB;
	Math::Quaternion rotA, rotB;

	if (!a.Decompose(scaleA, rotA, transA) || !b.Decompose(scaleB, rotB, transB))
	{
		return b;
	}

	Math::Matrix scale = Math::Matrix::CreateScale(Math::Vector3::Lerp(scaleA, scaleB, t));
	Math::Matrix rotate = Math::Matrix::CreateFromQuaternion(Math::Quaternion::Slerp(rotA, rotB, t));
	Math::Matrix trans = Math::Matrix::CreateTranslation(Math::Vector3::Lerp(transA, transB, t));

	// 掛ける順序は KdAnimationData::Node::Interpolate に合わせる
	return scale * rotate * trans;

}

void KdAnimator::AdvanceTime(std::vector<KdModelWork::Node>& rNodes, float speed)
{
	if (!m_spAnimation) { return; }

	// ---- 切り替え直後の1回だけ、今の姿勢を控える ----
	// 「前のアニメの姿勢」を1フレーム遅らせてここで拾う
	if (m_blendPending)
	{
		m_blendPending = false;
		m_blendTime = 0.0f;
		m_blendFrom.resize(rNodes.size());
		for (size_t i = 0; i < rNodes.size(); ++i)
		{
			m_blendFrom[i] = rNodes[i].m_localTransform;
		}

	}
	// 全てのアニメーションノード（モデルの行列を補間する情報）の行列補間を実行する
	for (auto& rAnimNode : m_spAnimation->m_nodes)
	{
		// 対応するモデルノードのインデックス
		int idx = rAnimNode.m_nodeOffset;

		// 別モデルのアニメーションを流用する場合はノード番号を変換する
		if (!m_nodeRemapTable.empty())
		{
			if (idx < 0 || idx >= (int)m_nodeRemapTable.size()) { continue; }
			idx = m_nodeRemapTable[idx];
		}

		// 対応するノードがない場合はスキップ
		if (idx < 0 || idx >= (int)rNodes.size()) { continue; }

		// アニメーションデータによる行列補間
		rAnimNode.Interpolate(rNodes[idx].m_localTransform, m_time);
	}

	// ---- ブレンド中なら、控えた姿勢との間を補間して上書きする ----
	// 上のループで新しいアニメの姿勢が入っているので、
	// それを終点、控えた姿勢を始点として混ぜ直す
	if (m_blendDuration > 0.0f && m_blendTime < m_blendDuration)
	{
		const float t = m_blendTime / m_blendDuration;

		// モデルを差し替えた直後などでノード数が食い違っても落ちないように、
		// 短い方に合わせる
		size_t count = rNodes.size();
		if (m_blendFrom.size() < count) { count = m_blendFrom.size(); }

		for (size_t i = 0; i < count; ++i)
		{
			rNodes[i].m_localTransform = LerpTransform(m_blendFrom[i], rNodes[i].m_localTransform, t);
		}

		// ブレンドは再生速度と無関係に1フレームずつ進める。
		m_blendTime += 1.0f;
	}

	// アニメーションのフレームを進める
	m_time += speed;

	// アニメーションデータの最後のフレームを超えたら
	if (m_time >= m_spAnimation->m_maxLength)
	{
		if (m_isLoop)
		{
			// アニメーションの最初に戻る（ループさせる
			m_time = 0.0f;
		}
		else
		{
			m_time = m_spAnimation->m_maxLength;
		}
	}
}

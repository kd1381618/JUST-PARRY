#pragma once

// アニメーションキー(クォータニオン
struct KdAnimKeyQuaternion
{
	float				m_time = 0;		// 時間
	Math::Quaternion	m_quat;			// クォータニオンデータ
};

// アニメーションキー(ベクトル
struct KdAnimKeyVector3
{
	float				m_time = 0;		// 時間
	Math::Vector3		m_vec;			// 3Dベクトルデータ
};

//============================
// アニメーションデータ
//============================
struct KdAnimationData
{
	// アニメーション名
	std::string		m_name;
	// アニメの長さ
	float			m_maxLength = 0;

	// １ノードのアニメーションデータ
	struct Node
	{
		int			m_nodeOffset = -1;	// 対象モデルノードのOffset値

		// 各チャンネル
		std::vector<KdAnimKeyVector3>		m_translations;	// 位置キーリスト
		std::vector<KdAnimKeyQuaternion>	m_rotations;	// 回転キーリスト
		std::vector<KdAnimKeyVector3>		m_scales;		// 拡縮キーリスト

		void Interpolate(Math::Matrix& rDst, float time);
		bool InterpolateTranslations(Math::Vector3& result, float time);
		bool InterpolateRotations(Math::Quaternion& result, float time);
		bool InterpolateScales(Math::Vector3& result, float time);
	};

	// 全ノード用アニメーションデータ
	std::vector<Node>	m_nodes;
};

class KdAnimator
{
public:

	// blendFrames : 何フレームかけて新しい姿勢へ移るか。0なら即差し替え(従来の挙動)。
	// keepPhase   : 再生位置を「割合」で引き継ぐ。
	inline void SetAnimation(const std::shared_ptr<KdAnimationData>& rData, bool isLoop = true,float blendFrames=0.0f,bool keepPhase=false)
	{
		// 長さの違うアニメ同士でも繋がるように、一度0〜1へ正規化してから
		// 新しい長さへ掛け直す。
		float phase = 0.0f;
		if (keepPhase && m_spAnimation && m_spAnimation->m_maxLength > 0.0f)
		{
			phase = m_time / m_spAnimation->m_maxLength;
			if (phase > 1.0f) { phase = 1.0f; }
		}
		m_spAnimation = rData;
		m_isLoop = isLoop;
		m_time = rData ? (rData->m_maxLength * phase) : 0.0f;

		m_blendDuration = blendFrames;
		m_blendPending = (blendFrames > 0.0f);
	}

	// アニメーションが終了してる？
	bool IsAnimationEnd() const
	{
		if (m_spAnimation == nullptr) { return true; }
		if (m_time >= m_spAnimation->m_maxLength) { return true; }

		return false;
	}

	// アニメーションの更新
	void AdvanceTime(std::vector<KdModelWork::Node>& rNodes, float speed = 1.0f);

	// ノード番号の変換表を設定する(アニメーションを別モデルのファイルから流用する場合に使う)
	// KdModelData::CreateNodeRemapTableで作った表を渡す。空にすれば変換なしに戻る
	void SetNodeRemapTable(const std::vector<int>& table) { m_nodeRemapTable = table; }

private:

	std::shared_ptr<KdAnimationData>	m_spAnimation = nullptr;	// 再生するアニメーションデータ

	std::vector<int> m_nodeRemapTable;	// アニメ側ノード番号 → 適用先モデルのノード番号(空なら変換なし)

	float m_time = 0.0f;

	bool m_isLoop = false;

	// ---- 遷移のブレンド ----
	// 切り替え直前のノード姿勢。ここから新しいアニメの姿勢へ補間する
	std::vector<Math::Matrix> m_blendFrom;
	// ブレンドにかけるフレーム数。0ならブレンドしない
	float m_blendDuration = 0.0f;
	// ブレンドの経過フレーム。再生速度とは無関係に1ずつ進める
	// (アニメを止めている間でも遷移は終わってほしいため)
	float m_blendTime = 0.0f;
	// 次のAdvanceTimeで姿勢を控えるか。
	// SetAnimationの時点ではノード配列が手元に無いので、1フレーム遅らせている
	bool m_blendPending = false;
};

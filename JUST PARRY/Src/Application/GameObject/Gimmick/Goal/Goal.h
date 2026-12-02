#pragma once

// ステージのゴール。プレイヤーが近づいたら次のステージへ進める。
class Goal :public KdGameObject
{
public:
	Goal() = default;
	~Goal()override = default;

	void Init()override;
	void Update()override;

	void SetTarget(std::shared_ptr<KdGameObject>_target)
	{
		m_wpTarget = _target;
	}
	void SetPos(const Math::Vector3& _pos)override { m_pos = _pos; }

	// 編集できるのは位置だけ(位置はどの型にもあるのでフラグは持たない)
	int GetEditParams()const override { return 0; }

private:

	std::weak_ptr<KdGameObject> m_wpTarget;

	Math::Vector3 m_pos = Math::Vector3::Zero;

	// 判定の半径。エフェクトの見た目と合わせる
	float m_radius = 1.5f;

	bool m_reached = false;

	// ---- 目印のエフェクト ----
	// モデルを持たないので、これが無いとプレイ中はゴールが見えない
	std::string   m_effectFile = "Goal.efk";
	Math::Vector3 m_effectOffset = Math::Vector3::Zero;   // 足元からのズレ
	float         m_effectSize = 1.0f;
	bool          m_effectPlaying = false;                // ループ再生を始めたか
};

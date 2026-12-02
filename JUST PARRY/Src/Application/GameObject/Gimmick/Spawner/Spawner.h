#pragma once

// エリア型のスポナー。プレイヤーが半径内に入った瞬間に1回だけ発動し、
// 同じ group 番号を持つ敵をまとめて起こす
class Spawner :public KdGameObject
{
public:
	Spawner() = default;
	~Spawner()override = default;

	void Init()override;
	void Update()override;

	void SetTarget(std::shared_ptr<KdGameObject>_target)
	{
		m_wpTarget = _target;
	}
	void SetPos(const Math::Vector3& _pos)override { m_pos = _pos; }

	void SetSpawnGroup(int group) { m_spawnGroup = group; }
	// 発動範囲(中心からの各軸方向の半分の大きさ)。エディタのスケールギズモで変える
	void SetBaseSize(const Math::Vector3& size)override { m_size = size; }

	// 向きは持たない(軸に平行なボックス判定)ので、編集できるのは大きさだけ
	int GetEditParams()const override { return EditSize; }

private:

	std::weak_ptr<KdGameObject> m_wpTarget;

	Math::Vector3 m_pos = Math::Vector3::Zero;

	int   m_spawnGroup = 1;      // 起こす敵のグループ番号
	// 軸に平行なボックスで判定する。通路や広場の形に合わせられるので、球より置きやすい
	Math::Vector3 m_size = { 4.0f, 4.0f, 4.0f };   // 各軸の半分の大きさ
	bool  m_fired = false;       // 発動済みか(1回きり)
};

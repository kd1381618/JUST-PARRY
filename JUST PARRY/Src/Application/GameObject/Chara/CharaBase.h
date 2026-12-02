#pragma once
#include"../../Parts/SplashWatcher.h"

// プレイヤーと敵の共通部分。
class CharaBase : public KdGameObject
{
public:
	CharaBase() = default;
	~CharaBase()override = default;

	// 位置を直接指定する(テレポート等)。
	void SetPos(const Math::Vector3& pos)override
	{
		m_pos = pos;
		UpdateWorldMatrix();
	}

	void DrawLit()override
	{
		KdShaderManager::Instance().m_StandardShader.DrawModel(m_modelWork, m_mWorld);
	}

	// 海。奈落に落ちた時のしぶきに使う。
	void SetSea(const std::shared_ptr<Sea>& sea) { m_splash.SetSea(sea); }

protected:

	// モデルの前後が逆な素材があるので
	virtual float ModelYawOffset()const { return 0.0f; }

	// m_pos / m_angleY からワールド行列を作る
	void UpdateWorldMatrix()
	{
		m_mWorld = Math::Matrix::CreateRotationY(
			DirectX::XMConvertToRadians(m_angleY + ModelYawOffset()))
			* Math::Matrix::CreateTranslation(m_pos);
	}

	KdModelWork   m_modelWork;     // モデル
	KdAnimator    m_animator;      // アニメ再生

	Math::Vector3 m_pos = Math::Vector3::Zero;
	float         m_angleY = 0.0f;   // キャラの向き

	SplashWatcher m_splash;          // 水面を割ったら1度だけしぶき
};

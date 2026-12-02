#pragma once

class CameraBase : public KdGameObject
{
public:
	CameraBase()						= default;
	~CameraBase()	override	= default;

	void Init()				override;
	void PreDraw()			override;

	void SetTarget(const std::shared_ptr<KdGameObject>& target);

	// 「絶対変更しません！見るだけ！」な書き方
	const std::shared_ptr<KdCamera>& GetCamera() const
	{
		return m_spCamera;
	}

	// 「中身弄るかもね」な書き方
	std::shared_ptr<KdCamera> WorkCamera() const
	{
		return m_spCamera;
	}

	Math::Matrix GetRotationMatrix()const
	{
		return Math::Matrix::CreateFromYawPitchRoll(
		       DirectX::XMConvertToRadians(m_DegAng.y),
		       DirectX::XMConvertToRadians(m_DegAng.x),
		       DirectX::XMConvertToRadians(m_DegAng.z));
	}

	Math::Matrix GetRotationYMatrix() const
	{
		return Math::Matrix::CreateRotationY(
			   DirectX::XMConvertToRadians(m_DegAng.y));
	}

	void RegistHitObject(const std::shared_ptr<KdGameObject>& object)
	{
		m_wpHitObjectList.push_back(object);
	}

	// 追従対象が最後に接地した高さ。
	virtual void SetGroundY(float) { /* 既定では何もしない */ }

	// 追従対象が「接地しておらず、真下にも床が無い」状態か。
	virtual void SetOverVoid(bool) { /* 既定では何もしない */ }

	// カメラの向きを初期状態へ戻す。
	virtual void ResetAngle() { m_DegAng = Math::Vector3::Zero; }

	// 画面を揺らす。amountは0〜1で「どれだけ強い衝撃か」。
	void AddTrauma(float amount);

protected:
	// カメラ回転用角度
	Math::Vector3								m_DegAng		= Math::Vector3::Zero;

	void UpdateRotateByMouse();

	// ---- 画面の揺れ ----
	// 揺れを乗せたカメラ行列を作る。
	Math::Matrix CalcShakenMatrix();

	// 揺れの強さ。0〜1で持つ
	float m_trauma = 0.0f;
	int   m_shakeSign = 1;         // 符号を交互にして、同じ側へ偏るのを防ぐ

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 調整値(カメラ共通)
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	struct CameraParams
	{
		// ---- 画面の揺れ ----
		float traumaDecay = 0.04f;   // 1フレームあたりの減衰
		float shakePower  = 0.25f;   // trauma=1の時の最大のずれ幅
		float shakeAngle  = 4.0f;    // trauma=1の時の最大の傾き

		// ---- マウス ----
		float mouseSense = 0.15f;    // マウス移動1ドットあたりの回転角
		float pitchMin   = -15.0f;   // 見上げの限界
		float pitchMax   =  55.0f;   // 見下ろしの限界


		// 読み書きの対象。JSONもImGuiもこの一覧を通る
		template<class F> void Each(F f)
		{
			f("traumaDecay", traumaDecay);
			f("shakePower",  shakePower);
			f("shakeAngle",  shakeAngle);
			f("mouseSense",  mouseSense);
			f("pitchMin",    pitchMin);
			f("pitchMax",    pitchMax);
		}
	};
	CameraParams m_cp;

	std::shared_ptr<KdCamera>					m_spCamera		= nullptr;
	std::weak_ptr<KdGameObject>					m_wpTarget;
	std::vector<std::weak_ptr<KdGameObject>>	m_wpHitObjectList{};

	Math::Matrix								m_mLocalPos		= Math::Matrix::Identity;
	Math::Matrix								m_mRotation		= Math::Matrix::Identity;

	// カメラ回転用マウス座標の差分
	POINT										m_FixMousePos{};

	bool m_mouseMoveFlg = false;
};
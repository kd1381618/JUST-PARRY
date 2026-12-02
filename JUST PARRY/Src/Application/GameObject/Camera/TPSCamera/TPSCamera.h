#pragma once
#include "../CameraBase.h"

class TPSCamera : public CameraBase
{
public:
	TPSCamera()							= default;
	~TPSCamera()			override	= default;

	void Init()				override;
	void PostUpdate()		override;

	// プレイヤーが着地するたびに、その地面の高さをセット
	void SetGroundY(float y)override { m_groundY = y; }
	// 真下に床が無い状態か(谷の上に居るか)
	void SetOverVoid(bool b)override { m_overVoid = b; }

	// 向きを起動時と同じに戻す。Init もリトライもここを通す
	void ResetAngle()override
	{
		m_DegAng = Math::Vector3::Zero;
		m_DegAng.y = m_p.startYaw;
	}

	// ---- 調整値(ParamEditorから呼ばれる) ----
	const char* GetParamName()const override { return "TPSCamera"; }
	bool ShowParamGui()override
	{
		bool saved = ParamIO::ShowGui(m_cp, "CameraBase");
		if (ParamIO::ShowGui(m_p, "TPSCamera")) { saved = true; }
		return saved;
	}
	void ReloadParams()override
	{
		ParamIO::Load(m_cp, "CameraBase");
		ParamIO::Load(m_p, "TPSCamera");
		m_mLocalPos = Math::Matrix::CreateTranslation(m_p.eyeOffset);   // 注視点を作り直す
	}

private:
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 調整値
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	struct Params
	{
		// 注視点からの位置。
		Math::Vector3 eyeOffset = { 0.0f, 1.0f, -5.0f };
		float startYaw = 180.0f;       // 起動時の向き(度)

		float fallCamDrop = 6.0f;      // 地面からこれだけ下に行くと、カメラは追いかけるのをやめる
		float camMinDist = 1.5f;       // これ以上はプレイヤーに寄らない(足元アップ防止)
		float camWallOffset = 0.3f;    // 壁からどれだけ手前に置くか

		float freeMoveSpeed = 0.2f;    // 編集モードの自由カメラの移動速度
		// Shiftを押している間の倍率。
		float freeFastRate = 5.0f;
		float freePitchLimit = 85.0f;  // 自由カメラの上下の限界(度)。床を見下ろせるよう広め

		// 読み書きの対象。JSONもImGuiもこの一覧を通る
		template<class F> void Each(F f)
		{
			f("eyeOffset",      eyeOffset);
			f("startYaw",       startYaw);
			f("fallCamDrop",    fallCamDrop);
			f("camMinDist",     camMinDist);
			f("camWallOffset",  camWallOffset);
			f("freeMoveSpeed",  freeMoveSpeed);
			f("freeFastRate",   freeFastRate);
			f("freePitchLimit", freePitchLimit);
		}
	};
	Params m_p;

	// 落下中のカメラ:一定の高さで止まり、落ちていくプレイヤーを見下ろす
	bool UpdateFallCamera(const Math::Vector3& targetPos);
	float m_groundY = 0.0f;           // プレイヤーが最後に接地した高さ
	bool  m_overVoid = false;         // 真下に床が無いか

	// 地形にカメラが隠れないようにプレイヤー側へ寄せる処理
	void UpdateAvoidTerrain(const Math::Vector3& targetPos);

	// 編集モード用の自由カメラ
	void UpdateFreeCamera();          // 編集モード中の自由移動+見回し
	Math::Vector3 m_freePos = Math::Vector3::Zero; // 自由カメラのワールド位置
	bool m_wasLook = false;           // 前フレームに右クリックで見回してたか(視点回転のジャンプ防止)
	bool m_wasEdit = false;           // 前フレームが編集モードだったか(入った瞬間に位置を初期化する用)
};
#pragma once

class Bullet :public KdGameObject
{
public:

	void Init()override;
	void Update()override;
	void PostUpdate()override;
	void DrawLit()override;
	void DrawBright()override;

	// ---- 調整値(ParamEditorから呼ばれる) ----
	// 飛んでいる手裏剣が1本も無い間は一覧に出ない
	const char* GetParamName()const override { return "Bullet"; }
	bool ShowParamGui()override { return ParamIO::ShowGui(m_p, "Bullet"); }
	void ReloadParams()override { ParamIO::Load(m_p, "Bullet"); }

	void SetPos(const Math::Vector3& pos)override { m_pos = pos; m_prevPos = pos; }
	void SetDir(const Math::Vector3& dir) { m_dir = dir; }

	// 投げた本人。弾き返した時にここへ返す
	void SetThrower(const std::shared_ptr<KdGameObject>& thrower) { m_wpThrower = thrower; }

	static constexpr float kSpeed = 1.5f;
private:

	// 弾き返した時の飛ぶ方向を決める。
	Math::Vector3 CalcReflectDir(const Math::Vector3& backDir)const;

	// 1点で当たり判定をする。当たって処理まで済ませたらtrue(そこで進むのをやめる)
	bool HitAt(const Math::Vector3& center);

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 調整値
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	struct Params
	{
		// 消えるまでのフレーム数。
		float lifespan = 600.0f;
		float rotSpeed = 20.0f;   // 見た目の回転速度(度/フレーム)

		// 読み書きの対象。JSONもImGuiもこの一覧を通る。
		// フィールドを足したらここにも1行足す(並んでいない値は対象外)
		template<class F> void Each(F f)
		{
			f("lifespan", lifespan);
			f("rotSpeed", rotSpeed);
		}
	};
	Params m_p;

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 実行時の状態
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	std::shared_ptr<KdModelData> m_model = nullptr;
	std::shared_ptr<KdTrailPolygon> m_tPoly;

	// 投げた本人
	std::weak_ptr<KdGameObject> m_wpThrower;

	Math::Vector3 m_pos;
	// 前フレームの位置。ここから今の位置までを刻んで判定する
	Math::Vector3 m_prevPos;
	Math::Vector3 m_dir;
	float m_life = 600.0f;    // 残りフレーム。
	float m_angle = 0.0f;     // 今の回転角

	// 所属。パリィ成立で Player に変わり、次フレームから対象が入れ替わる。
	enum class Owner{Enemy,Player};
	Owner m_owner = Owner::Enemy;
};

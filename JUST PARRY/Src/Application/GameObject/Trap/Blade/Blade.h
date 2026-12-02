#pragma once
#include"../../../Parts/SignRing.h"

class Player;
//                       ↓全てのオブジェクトに継承
class BladeTrap :public KdGameObject
{
public:
	BladeTrap() = default;
	~BladeTrap() override= default;

	void Init()override;
	void Update()override;
	void PostUpdate()override;
	void DrawLit()override;
	void DrawBright()override;

	// ---- 調整値(ParamEditorから呼ばれる) ----
	const char* GetParamName()const override { return "BladeTrap"; }
	bool ShowParamGui()override { return ParamIO::ShowGui(m_p, "BladeTrap"); }
	void ReloadParams()override { ParamIO::Load(m_p, "BladeTrap"); }

	void SetTarget(std::shared_ptr<KdGameObject>_target)
	{
		m_wpTarget = _target;
	}
	void SetPos(const Math::Vector3& pos)override { m_pos = pos; }
	void SetBaseRot(const Math::Vector3& r)override { m_baseRot = r; }
	// 傾けて設置するので回転は3軸とも意味を持つ
	int GetEditParams()const override { return EditRot; }

private:

	// カメラとプレイヤーの間に入っている間だけ薄くする。
	void UpdateViewFade(const Math::Vector3& playerPos);
	// 回転音を鳴らすか止めるかを決める
	void UpdateSound(const Math::Vector3& playerPos);

	// その位置にプレイヤーが居たら当たるか。
	// radiusAdd は半径に足す余裕(合図を消しにくくするために使う)
	bool WouldHit(const Math::Vector3& playerPos, float radiusAdd = 0.0f)const;

	// 接触までの残りフレーム。合図を出していない時は巨大な値を返す。
	// 刃が並んでいる時に「一番近いものだけが出す」ための比較に使う
	float RingRemain()const { return (m_ringT < 0.0f) ? FLT_MAX : m_remain; }
	// 他にもっと近い刃があるか
	bool  IsNearestBlade()const;
	// nフレーム後まで当たり判定を回して、リングの縮み具合(0〜1)を決める
	void UpdateRing(const Player& player);
	// 合図を消す。測るのをやめる時は必ず通す(値が凍って出っぱなしになるため)
	void ClearRing();
	void UpdateWorldMatrix();   // 置かれた場所と角度から行列を作り直す

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 調整値
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	struct Params
	{
		float rotSpeed = 20.0f;        // 円盤の回転速度(度/フレーム)
		// パリィで止める長さ。
		int   stopFrames = 90;
		float launchPower = 0.2f;      // パリィで飛び上がる初速。

		// ---- 回転音 ----
		// この距離まで近づいたら鳴らし始め、離れたら止める。
		float soundRange = 25.0f;

		// ---- カメラに被った時の薄さ ----
		float viewFadeMin = 0.35f;     // 一番薄いときの不透明度
		float viewFadeSpeed = 0.08f;   // 1フレームの変化量

		// ---- 接触の合図(縮むリング) ----
		bool  ringEnable = true;
		// 何フレーム前から出すか。
		float ringLeadFrames = 20.0f;
		// 一度出した後は、半径にこれだけ足して判定する。
		// 左右に揺れて刃の縁をまたぐ時、出たり消えたりしないように
		float ringKeepMargin = 0.7f;
		float ringStart = 8.0f;        // 出始めの直径(m)。円盤5.66mより外から縮ませる
		float ringEnd = 0.35f;         // 点になった時の直径(m)
		Math::Color ringColor = { 0.2f, 1.0f, 1.0f, 1.0f };

		// 縮みきる瞬間の閃光。
		bool  flareEnable = true;
		float flareLeadFrames = 6.0f;   // 接触の何フレーム前に出すか
		float flareSize = 1.5f;
		float flareSpeed = 1.0f;        // 大きいほど早く消える

		// 読み書きの対象。JSONもImGuiもこの一覧を通る。
		// フィールドを足したらここにも1行足す(並んでいない値は対象外)
		template<class F> void Each(F f)
		{
			f("rotSpeed", rotSpeed);
			f("stopFrames", stopFrames);
			f("launchPower", launchPower);
			f("soundRange", soundRange);
			f("viewFadeMin", viewFadeMin);
			f("viewFadeSpeed", viewFadeSpeed);
			f("ringEnable", ringEnable);
			f("ringLeadFrames", ringLeadFrames);
			f("ringKeepMargin", ringKeepMargin);
			f("ringStart", ringStart);
			f("ringEnd", ringEnd);
			f("ringColor", ringColor);
			f("flareEnable", flareEnable);
			f("flareLeadFrames", flareLeadFrames);
			f("flareSize", flareSize);
			f("flareSpeed", flareSpeed);
		}
	};
	Params m_p;

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// 実行時の状態(毎フレーム変わる)
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	std::shared_ptr<KdModelData> m_model = nullptr;
	std::weak_ptr<KdGameObject>  m_wpTarget;
	Math::Vector3 m_pos = Math::Vector3::Zero;
	Math::Vector3 m_baseRot = Math::Vector3::Zero;

	KdTrailPolygon m_trail;
	Math::Vector3  m_trailTipLocal;
	Math::Vector3  m_trailRootLocal;

	float m_angle = 0.0f;       // 今の回転角
	float m_viewFade = 1.0f;    // 今の不透明度
	int   m_stopTimer = 0;      // >0 の間は回転停止

	// 回転音。
	// プレイヤーが近い時だけ鳴らす
	std::shared_ptr<KdSoundInstance3D> m_spSound = nullptr;

	// ---- 接触の合図 ----
	SignRing m_ring;
	float m_ringT = -1.0f;      // 0〜1で縮む。-1なら出さない
	float m_remain = 0.0f;      // 接触までの残りフレーム
	bool  m_flareDone = false;  // この接近でもう閃光を出したか

	// ---- モデルの実寸から求める ----
	float m_radius = 0.0f;
	float m_halfHeight = 0.0f;
	float m_centerLocalY = 0.0f;
};

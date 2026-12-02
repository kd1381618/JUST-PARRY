#pragma once

// ゲーム上に存在するすべてのオブジェクトの基底となるクラス
class KdGameObject : public std::enable_shared_from_this<KdGameObject>
{
public:

	// どのような描画を行うのかを設定するTypeID：Bitフラグで複数指定可能
	enum
	{
		eDrawTypeLit = 1 << 0,
		eDrawTypeUnLit = 1 << 1,
		eDrawTypeBright = 1 << 2,
		eDrawTypeUI = 1 << 3,
		eDrawTypeDepthOfShadow = 1 << 4,
	};

	KdGameObject() {}
	virtual ~KdGameObject() { Release(); }

	// 生成される全てに共通するパラメータに対する初期化のみ
	virtual void Init() {}

	virtual void PreUpdate() {}
	virtual void Update() {}
	virtual void PostUpdate() {}

	// それぞれの状況で描画する関数
	virtual void GenerateDepthMapFromLight() {}
	virtual void PreDraw() {}
	virtual void DrawLit() {}
	virtual void DrawUnLit() {}
	virtual void DrawEffect() {}
	virtual void DrawBright() {}
	virtual void DrawSprite() {}
	virtual void DrawDebug();
	virtual void DrawImGui() {}   // ImGuiのウィジェットを積む(GuiProcessのNewFrame～Renderの間に呼ばれる)

	// ---- 調整値(Params) ----
	// ParamEditorが型を問わずに呼べるようにここに置いている。
	// 持っていないオブジェクトは何もしない
	virtual const char* GetParamName()const { return nullptr; }  // 調整値を持つなら名前を返す
	virtual bool ShowParamGui() { return false; }                // ImGuiに積む。保存されたらtrue
	virtual void ReloadParams() {}                               // JSONを読み直す(保存後に配られる)

	virtual void OnHit(){}
	virtual void OutroUpdate(){}

	virtual void SetAsset(const std::string&) {}

	virtual void SetPos(const Math::Vector3& pos) { m_mWorld.Translation(pos); }
	virtual Math::Vector3 GetPos() const { return m_mWorld.Translation(); }

	// 設置時の向き(度数のオイラー角)。向きを持つオブジェクトだけが実装する。
	// 配置エディタが型を問わずに呼べるようにここに置いている。
	virtual void SetBaseRot(const Math::Vector3&) {}

	// 設置時の大きさ。SetBaseRotと同じく、大きさを持つオブジェクトだけが実装する。
	virtual void SetBaseSize(const Math::Vector3&) {}

	// 配置エディタが「この型は何を編集できるか」を本人に問い合わせるためのフラグ。
	// 使わない項目までスライダーを出すと、動かしても何も起きないUIになってしまう。
	// かといってエディタ側で型を判定すると、配置物を増やすたびにエディタを直す羽目になる。
	// そこで「知っている本人に答えさせる」ことで、エディタから型名を消している。
	enum EditParam
	{
		EditRotX = 1 << 0,
		EditRotY = 1 << 1,
		EditRotZ = 1 << 2,
		EditRot = EditRotX | EditRotY | EditRotZ,   // 3軸すべて
		EditSize = 1 << 3,
	};
	// 既定はどれも編集不可(位置だけはどの型にもあるので、フラグを持たない)
	virtual int GetEditParams() const { return 0; }

	// スポナーがエリア発動したときに、シーン内の全オブジェクトへ通知される。
	// 自分のグループ番号と一致したものだけが反応する(眠っている敵が起き出す)。
	virtual void OnSpawnTrigger(int) {}

	// 拡大率を変更する関数
	void SetScale(float scalar);
	virtual void SetScale(const Math::Vector3& scale);
	virtual Math::Vector3 GetScale() const;

	const Math::Matrix& GetMatrix() const { return m_mWorld; }

	virtual bool IsExpired() const { return m_isExpired; }

	virtual bool IsVisible()	const { return false; }
	virtual bool IsRideable()	const { return false; }

	// 視錐台範囲内に入っているかどうか
	virtual bool CheckInScreen(const DirectX::BoundingFrustum&) const { return false; }

	// カメラからの距離を計算
	virtual void CalcDistSqrFromCamera(const Math::Vector3& camPos);

	float GetDistSqrFromCamera() const { return m_distSqrFromCamera; }

	UINT GetDrawType() const { return m_drawType; }

	bool Intersects(const KdCollider::SphereInfo& targetShape, std::list<KdCollider::CollisionResult>* pResults);
	bool Intersects(const KdCollider::BoxInfo& targetBox, std::list<KdCollider::CollisionResult>* pResults);
	bool Intersects(const KdCollider::RayInfo& targetShape, std::list<KdCollider::CollisionResult>* pResults);

	void Destroy() { m_isExpired = true; }

protected:

	void Release() {}

	// 描画タイプ・何の描画を行うのかを決める / 最適な描画リスト作成用
	UINT m_drawType = 0;

	// カメラからの距離
	float m_distSqrFromCamera = 0;

	// 存在消滅フラグ
	bool m_isExpired = false;

	// 3D空間に存在する機能
	Math::Matrix	m_mWorld;

	// 当たり判定クラス
	std::unique_ptr<KdCollider> m_pCollider = nullptr;

	// デバッグ情報クラス
	std::unique_ptr<KdDebugWireFrame> m_pDebugWire = nullptr;
};

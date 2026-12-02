#pragma once

class BaseScene
{
public :

	BaseScene()			 { Init(); }
	virtual ~BaseScene() = default;

	void PreUpdate();
	void Update();
	void PostUpdate();

	void PreDraw();
	void Draw();
	void DrawSprite();
	void DrawDebug();
	void DrawImGui();

	// オブジェクトリストを取得
	const std::list<std::shared_ptr<KdGameObject>>& GetObjList()const
	{
		return m_objList;
	}
	
	// オブジェクトリストに追加
	void AddObject(const std::shared_ptr<KdGameObject>& _obj)
	{
		m_objList.push_back(_obj);
	}

	// ゴールに触れた時に呼ばれる。結果画面を出すのはゲーム中のシーンだけ
	virtual void OnGoalReached() { /* 既定では何もしない */ }

	// メダルを取った時に呼ばれる。取った記録はゲーム中のシーンだけが持つ
	virtual void TakeMedal(const Math::Vector3&) { /* 既定では何もしない */ }
	virtual bool IsMedalTaken(const Math::Vector3&)const { return false; }
	virtual int  GetMedalCount()const { return 0; }

	// チェックポイントを通った時に呼ばれる。
	virtual void SetRespawnPos(const Math::Vector3&) { /* 既定では何もしない */ }

	// マウスをUIに渡す画面か。
	// trueの間、カメラはカーソルを画面中央へ固定しない(ボタンを押せるようにする)
	virtual bool IsCursorFree()const { return false; }

	virtual void Init();

protected :

	// 継承先シーンで必要ならオーバーライドする
	virtual void Event();

	// 全オブジェクトのアドレスをリストで管理
	std::list<std::shared_ptr<KdGameObject>> m_objList;
};

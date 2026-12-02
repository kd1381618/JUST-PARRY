#pragma once

class BaseScene;

// 当たり判定のデバッグ表示の種類。
enum class DebugDraw
{
	Player,
	Enemy,
	Trap,
	Weapon,
	Gimmick,
	Count,
};

class SceneManager
{
public :

	// シーン情報
	enum class SceneType
	{
		Title,
		StageSelect,
		Game,
	};

	void PreUpdate();
	void Update();
	void PostUpdate();

	void PreDraw();
	void Draw();
	void DrawSprite();
	void DrawDebug();
	void DrawImGui();

	// 次のシーンをセット (次のフレームから切り替わる)
	void SetNextScene(SceneType _nextScene)
	{
		m_nextSceneType = _nextScene;
	}

	// ---- ステージ進行 ----
	// 番号を変えてGameSceneを作り直すことで切り替える
	static constexpr int kStageMax = 4;   // 用意してあるステージの数

	int  GetStageNum()const { return m_stageNum; }
	void SetStageNum(int _num) { m_stageNum = _num; }

	// ゴールに触れた時に呼ぶ。
	// その場で切り替えず、暗転しきってから切り替える(切り替えの瞬間の絵が飛ばない)
	void GoToNextStage()
	{
		if (m_fadeState != FadeState::None) { return; }   // 演出中の二重発動を防ぐ
		m_fadeState = FadeState::Out;
		m_stageAdvancePending = true;
	}

	// 同じ種類のシーンを作り直す。
	void ReloadScene() { m_reloadRequest = true; }

	// 暗転してから別のシーンへ移る。
	void FadeToScene(SceneType _next)
	{
		if (m_fadeState != FadeState::None) { return; }   // 演出中の二重発動を防ぐ
		m_fadeState = FadeState::Out;
		m_fadeNextScene = _next;
		m_sceneChangePending = true;
	}

	// 暗転・明転の最中か。入力を止めたい側が見る
	bool IsFading()const { return m_fadeState != FadeState::None; }

	// 現在のシーンのオブジェクトリストを取得
	const std::list<std::shared_ptr<KdGameObject>>& GetObjList()const;

	// 現在のシーンにオブジェクトを追加
	void AddObject(const std::shared_ptr<KdGameObject>& _obj);

	// 復帰位置を今のシーンに覚えさせる。GetObjList と同じく中継するだけ
	void SetRespawnPos(const Math::Vector3& pos);

	// ---- メダル ----
	// 取った記録も今のシーンが持つ。ステージが変わればシーンごと作り直される
	// ゴールに触れた時に今のシーンへ知らせる
	void OnGoalReached();

	void TakeMedal(const Math::Vector3& pos);
	bool IsMedalTaken(const Math::Vector3& pos)const;
	int  GetMedalCount()const;

	// 操作説明を読ませている間のポーズ。
	bool IsReadPause() const { return m_readPause; }
	void SetReadPause(bool on) { m_readPause = on; }

	bool IsEditMode()const { return m_editMode; }
	void ChangeEditMode(){ m_editMode = !m_editMode; }

	// マウスをUIに渡す画面か(ゴール画面など)。今のシーンに聞くだけ。
	// カメラがカーソルを中央へ固定してよいかの判断に使う
	bool IsCursorFree()const;

	// 当たり判定のデバッグ表示。種類ごとに切り替える。既定は全部OFF
	bool IsDebugDraw(DebugDraw _kind)const { return m_debugDraw[static_cast<int>(_kind)]; }
	// ImGuiのチェックボックスに直接渡すのでポインタで返す
	bool* WorkDebugDraw(DebugDraw _kind) { return &m_debugDraw[static_cast<int>(_kind)]; }

	// デバッグ用の無敵。
	bool IsInvincible()const { return m_invincible; }
	void SetInvincible(bool _on) { m_invincible = _on; }
private :

	// マネージャーの初期化
	// インスタンス生成(アプリ起動)時にコンストラクタで自動実行
	void Init()
	{
		m_reloadRequest = true;
	}

	// シーン切り替え関数
	void ChangeScene(SceneType _sceneType);

	// 現在のシーンのインスタンスを保持しているポインタ
	std::shared_ptr<BaseScene> m_currentScene = nullptr;

	// 現在のシーンの種類を保持している変数
	SceneType m_currentSceneType = SceneType::Title;
	
	// 次のシーンの種類を保持している変数
	SceneType m_nextSceneType = m_currentSceneType;

	bool m_readPause = false;

	bool m_editMode=false;

	// 当たり判定のデバッグ表示ON/OFF
	std::array<bool, static_cast<int>(DebugDraw::Count)> m_debugDraw{};

	// 無敵(デバッグ用)
	bool m_invincible = false;

	// 今いるステージの番号。地形・配置データ・空のパスをこの番号から組み立てる
	int  m_stageNum = 1;

	// 同じ種類のシーンを作り直したいときに立てる(ステージを進めた時など)
	bool m_reloadRequest = false;

	// ---- 画面のフェード ----
	enum class FadeState { None, Out, Hold, In };

	void UpdateFade();

	FadeState m_fadeState = FadeState::In;   // 起動直後は暗転から明けるところから始める
	float m_fadeAlpha = 1.0f;                // 0=見えている / 1=真っ暗
	int   m_fadeFrames = 20;                 // 片道にかけるフレーム数
	int   m_fadeHoldFrames = 12;             // 真っ暗のまま止めるフレーム数
	int   m_fadeHoldTimer = 0;               // その残り
	bool  m_stageAdvancePending = false;     // 暗転しきったらステージを進める

	// 暗転しきったら別のシーンへ移る(タイトル→ゲーム など)
	bool      m_sceneChangePending = false;
	SceneType m_fadeNextScene = SceneType::Title;

private:

	SceneManager() { Init(); }
	~SceneManager() = default;

public:

	// シングルトンパターン
	// 常に存在する && 必ず1つしか存在しない(1つしか存在出来ない)
	// どこからでもアクセスが可能で便利だが
	// 何でもかんでもシングルトンという思考はNG
	static SceneManager& Instance()
	{
		static SceneManager instance;
		return instance;
	}
};

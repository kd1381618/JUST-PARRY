#pragma once

#include"../BaseScene/BaseScene.h"

class Player;
class GameOverUI;
class ObjectEditor;
class GoalUI;
class MedalUI;

class GameScene : public BaseScene
{
public :

	GameScene()  = default;
	~GameScene() = default;

	void SetRespawnPos(const Math::Vector3& pos)override { m_respawnPos = pos; }

	// ---- メダル ----
	// 置いてある座標で見分ける。
	void OnGoalReached()override;

	void TakeMedal(const Math::Vector3& pos)override;
	bool IsMedalTaken(const Math::Vector3& pos)const override;
	int  GetMedalCount()const override { return (int)m_takenMedals.size(); }

	// ゴール画面が出ている間だけカーソルを自由にする。
	bool IsCursorFree()const override { return goalui != nullptr || gameoverui != nullptr; }

private:

	void Event() override;
	void Init()  override;

	// Eventの中身を役割ごとに分けたもの
	void UpdateGoal();
	void ShowGoalUI();
	void UpdateGameOver();
	void Retry();
	void AddCursor(std::shared_ptr<KdGameObject>& outClickFx, std::shared_ptr<KdGameObject>& outCursor);
	void DestroyAndReset(std::shared_ptr<KdGameObject>& obj);
	std::shared_ptr<Player> player;
	std::shared_ptr<GameOverUI> gameoverui;

	// ゲームオーバー画面と一緒に出すもの。
	std::shared_ptr<KdGameObject> gameoverCursor;
	std::shared_ptr<KdGameObject> gameoverClickFx;
	std::shared_ptr<GoalUI> goalui;              // ゴール画面。
	bool m_goalReached = false;
	std::shared_ptr<ObjectEditor> objecteditor;   // リスポーン時に敵・罠をリセットするため保持
	// 左上のメダル表示。取った時に飛ばす演出を始めさせるため保持
	std::shared_ptr<MedalUI> medalui;

	bool m_gameOver = false;

	// 死んだ時に戻る場所。
	Math::Vector3 m_respawnPos = { 0, 0, 0 };

	// 取ったメダルの座標。
	std::vector<Math::Vector3> m_takenMedals;
};

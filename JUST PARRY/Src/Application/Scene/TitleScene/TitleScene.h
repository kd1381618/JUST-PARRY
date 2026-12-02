#pragma once

#include"../BaseScene/BaseScene.h"

class TitleUI;
class StageSelectUI;

// タイトルとステージセレクトをまとめた画面(フロントエンド)。
class TitleScene : public BaseScene
{
public :

	// 中身を組むのは SceneManager::ChangeScene が Init() を呼ぶ時。
	// ここで組むと m_currentScene がまだ前のシーンを指している
	TitleScene()  = default;
	~TitleScene() = default;

	// どちらのUIから始めるか。
	enum class Mode { Title, Select };
	void SetStartMode(Mode m) { m_mode = m; }

	// マウスでボタンを押すので、カーソルは固定しない
	bool IsCursorFree()const override { return true; }

private :

	void Event() override;
	void Init()  override;

	// 出すUIを切り替える。シーンは作り直さない
	void ChangeMode(Mode next);

	Mode m_mode = Mode::Title;

	std::shared_ptr<TitleUI>       titleUi;
	std::shared_ptr<StageSelectUI> selectUi;
};

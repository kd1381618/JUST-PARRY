#include "TitleScene.h"
#include "../SceneManager.h"
#include "../../main.h"
#include "../../GameObject/UI/TitleUI/TitleUI.h"
#include "../../GameObject/UI/StageSelectUI/StageSelectUI.h"
#include "../../GameObject/UI/MouseCursor/MouseCursor.h"
#include "../../GameObject/UI/ClickEffect/ClickEffect.h"
#include "../../GameObject/Tool/ParamEditor/ParamEditor.h"
#include "../../GameObject/Title/TitleStage/TitleStage.h"
#include "../../GameObject/Title/TitleCamera/TitleCamera.h"
#include "../../GameObject/Stage/Sky/SkyDome.h"
#include "../../GameObject/Stage/Terrains/TerrainBlock/TerrainBlock.h"
#include "../../Common/GameSound.h"

// 出すUIを入れ替える
void TitleScene::ChangeMode(Mode next)
{
	m_mode = next;

	if (titleUi) { titleUi->SetActive(next == Mode::Title); }
	if (selectUi) { selectUi->SetActive(next == Mode::Select); }
}

void TitleScene::Event()
{
	// ゲームへ移る演出の最中は入力を受けない。
	if (SceneManager::Instance().IsFading()) { return; }

	if (m_mode == Mode::Title)
	{
		const bool enter = (GetAsyncKeyState(VK_RETURN) & 0x8000) != 0;
		const TitleUI::Result r = titleUi ? titleUi->GetResult() : TitleUI::Result::None;

		if (enter || r == TitleUI::Result::Start)
		{
			ChangeMode(Mode::Select);
			return;
		}

		if (r == TitleUI::Result::Exit)
		{
			// ゲームループが次のフレームで抜ける
			Application::Instance().End();
		}
		return;
	}

	// ---- ステージセレクト ----
	if (GetAsyncKeyState(VK_ESCAPE) & 0x8000)
	{
		ChangeMode(Mode::Title);
		return;
	}

	if (!selectUi) { return; }

	switch (selectUi->GetResult())
	{
	case StageSelectUI::Result::Stage:
		SceneManager::Instance().SetStageNum(selectUi->GetStage());
		SceneManager::Instance().FadeToScene(SceneManager::SceneType::Game);
		break;

	case StageSelectUI::Result::Back:
		ChangeMode(Mode::Title);
		break;

	default:
		break;
	}
}

void TitleScene::Init()
{
	// 暗闇
	KdShaderManager::Instance().WorkAmbientController().SetDirLight({ 1,-1,1 }, { 0,0,0 });
	KdShaderManager::Instance().WorkAmbientController().SetAmbientLight({ 0.1f,0.1f,0.1f,1.0f });

	// ---- 背景の立体 ----
	// プレイヤーを剣士とガンナーが迎え撃つ構図。
	auto stage = std::make_shared<TitleStage>();
	stage->Init();
	m_objList.push_back(stage);

	// 床。
	auto floor = std::make_shared<TerrainBlock>();
	floor->Init();
	m_objList.push_back(floor);

	stage->SetFloor(floor);

	auto camera = std::make_shared<TitleCamera>();
	camera->SetCenter(stage->GetCenter());
	camera->Init();
	m_objList.push_back(camera);

	// ドーム
	auto sky = std::make_shared<SkyDome>();
	sky->SetAsset("Asset/Models/Sky/Black/Black.gltf");
	sky->Init();
	sky->SetTarget(camera);
	m_objList.push_back(sky);

	// ---- UIは両方作っておき、片方だけ出す ----
	titleUi = std::make_shared<TitleUI>();
	titleUi->Init();
	m_objList.push_back(titleUi);

	selectUi = std::make_shared<StageSelectUI>();
	selectUi->Init();
	m_objList.push_back(selectUi);

	ChangeMode(m_mode);   // SetStartMode で指定された方を出す

	// 調整値のウィンドウ。
	m_objList.push_back(std::make_shared<ParamEditor>());

	// クリックのエフェクト。
	auto clickfx = std::make_shared<ClickEffect>();
	clickfx->Init();
	m_objList.push_back(clickfx);

	// マウスカーソル。
	auto cursor = std::make_shared<MouseCursor>();
	cursor->Init();
	m_objList.push_back(cursor);

	// BGM。
	if (std::shared_ptr<KdSoundInstance> bgm =
		KdAudioManager::Instance().Play(GameSound::TitleBgm, true))   // true=ループ
	{
		bgm->SetVolume(GameSound::VolTitleBgm);
	}
}

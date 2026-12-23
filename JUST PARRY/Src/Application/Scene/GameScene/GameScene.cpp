#include "GameScene.h"
#include"../SceneManager.h"
#include"../../Common/MousePos.h"
#include"../../GameObject/Camera/TPSCamera/TPSCamera.h"
#include"../../GameObject/Chara/Player/Player.h"
#include"../../GameObject/Stage/Terrains/StageMesh/StageMesh.h"
#include"../../GameObject/Stage/Sky/SkyDome.h"
#include"../../GameObject/Stage/Fog/Fog.h"
#include"../../GameObject/Stage/Light/StageLight.h"
#include"../../GameObject/Stage/LandScape/Landscape.h"
#include"../../GameObject/Stage/Sea/Sea.h"
#include"../../GameObject/Chara/Enemy/Swordsman/Swordsman.h"
#include"../../GameObject/UI/GameOverUI/GameOverUI.h"
#include"../../GameObject/Trap/Blade/Blade.h"
#include"../../GameObject/Tool/ObjectEditor/ObjectEditor.h"
#include"../../GameObject/Tool/DebugMenu/DebugMenu.h"
#include"../../GameObject/Tool/ParamEditor/ParamEditor.h"
#include"../../GameObject/UI/GoalUI/GoalUI.h"
#include"../../GameObject/UI/MouseCursor/MouseCursor.h"
#include"../../GameObject/UI/ClickEffect/ClickEffect.h"
#include"../../GameObject/UI/CountdownUI/CountdownUI.h"
#include"../../GameObject/UI/KeyGuideUI/KeyGuideUI.h"
#include"../../GameObject/UI/MedalUI/MedalUI.h"
#include"../../GameObject/UI/TutorialUI/TutorialUI.h"
#include"../../Common/GameSound.h"

void GameScene::Event()
{
	KdDebugGUI::Instance().ClearLog();
	if (GetAsyncKeyState('T') & 0x8000)
	{
		SceneManager::Instance().SetNextScene
		(
			SceneManager::SceneType::Title
		);
	}

	UpdateGoal();
	UpdateGameOver();
}

// ---- ゴール ----
void GameScene::UpdateGoal()
{
	if (m_goalReached && !goalui && player && player->IsDissolved())
	{
		ShowGoalUI();
	}
	if (!goalui) { return; }

	switch (goalui->GetResult())
	{
	case GoalUI::Result::NextStage:
		SceneManager::Instance().GoToNextStage();
		break;

	case GoalUI::Result::StageSelect:
		SceneManager::Instance().FadeToScene(SceneManager::SceneType::StageSelect);
		break;

	default:
		break;
	}
}

// ゴール画面とカーソルを出す
void GameScene::ShowGoalUI()
{
	goalui = std::make_shared<GoalUI>();
	goalui->Init();
	goalui->SetMedal(GetMedalCount(),
		objecteditor ? objecteditor->GetMedalTotal() : 0);
	m_objList.push_back(goalui);

	std::shared_ptr<KdGameObject> clickfx;
	std::shared_ptr<KdGameObject> cursor;
	AddCursor(clickfx, cursor);
}

// ---- ゲームオーバー ----
void GameScene::UpdateGameOver()
{
	if (player && player->IsDead() && !m_gameOver)
	{
		gameoverui = std::make_shared<GameOverUI>();
		GameOverUI::FailedKind kind = GameOverUI::FailedKind::Slash;
		switch (player->GetDeathCause())
		{
		case Player::DeathCause::Shot: kind = GameOverUI::FailedKind::Shot ; break;
		case Player::DeathCause::Fall: kind = GameOverUI::FailedKind::Sink ; break;
		default: break;
		}
		gameoverui->SetKind(kind);
		gameoverui->Init();
		m_objList.push_back(gameoverui);
		m_gameOver = true;
	}
	if (!gameoverui) { return; }

	// カーソルは「ボタンが出た時」に「ボタンの上」へ出す。
	if (!gameoverCursor && gameoverui->IsButtonReady())
	{
		MousePos::SetSprite(gameoverui->GetCursorPos());
		AddCursor(gameoverClickFx, gameoverCursor);
	}

	switch (gameoverui->GetResult())
	{
	case GameOverUI::Result::Retry:
		Retry();
		break;

	case GameOverUI::Result::StageSelect:
		SceneManager::Instance().FadeToScene(SceneManager::SceneType::StageSelect);
		break;

	default:
		break;
	}
}

// チェックポイントからやり直す
void GameScene::Retry()
{
	player->Respawn(m_respawnPos);
	if (objecteditor) { objecteditor->Reset(); }   // 敵・罠を初期状態へ戻す

	gameoverui->Destroy();
	gameoverui.reset();

	// カーソルを消す
	DestroyAndReset(gameoverCursor);
	DestroyAndReset(gameoverClickFx);

	// カーソルを画面中央へ戻す。
	const POINT center = MousePos::Center();
	SetCursorPos(center.x, center.y);

	m_gameOver = false;
}

// クリックのエフェクトとカーソルを足す。
void GameScene::AddCursor(std::shared_ptr<KdGameObject>& outClickFx, std::shared_ptr<KdGameObject>& outCursor)
{
	auto clickfx = std::make_shared<ClickEffect>();
	clickfx->Init();
	m_objList.push_back(clickfx);
	outClickFx = clickfx;

	auto cursor = std::make_shared<MouseCursor>();
	cursor->Init();
	m_objList.push_back(cursor);
	outCursor = cursor;
}

// 持っていれば消して、参照も外す
void GameScene::DestroyAndReset(std::shared_ptr<KdGameObject>& obj)
{
	if (!obj) { return; }
	obj->Destroy();
	obj.reset();
}

// メダルは置いてある座標で見分ける。
void GameScene::OnGoalReached()
{
	if (m_goalReached) { return; }
	m_goalReached = true;

	if (player) { player->OnGoal(); }
}

void GameScene::TakeMedal(const Math::Vector3& pos)
{
	if (IsMedalTaken(pos)) { return; }
	m_takenMedals.push_back(pos);

	// 置いてあった場所から左上へ飛ばす。
	if (medalui) { medalui->OnTaken(pos); }
}

bool GameScene::IsMedalTaken(const Math::Vector3& pos)const
{
	return std::ranges::any_of(m_takenMedals,
		[&pos](const Math::Vector3& taken)
		{
			return Math::Vector3::DistanceSquared(taken, pos) < 0.01f;
		});
}

void GameScene::Init()
{
	if (std::shared_ptr<KdSoundInstance> bgm =
		KdAudioManager::Instance().Play(GameSound::GameBgm, true))   // true=ループ
	{
		bgm->SetVolume(GameSound::VolGameBgm);
	}

	// タイトルのスポットライトを消す。
	KdShaderManager::Instance().WorkAmbientController().SetConeLightEnable(false);

	// SceneManagerが持っている番号から組み立てる
	const int stageNum = SceneManager::Instance().GetStageNum();

	// ステージの照明(環境光・平行光)。
	auto light = std::make_shared<StageLight>();
	light->SetStage(stageNum);
	light->Init();
	m_objList.push_back(light);

	// 空気感(フォグ)。
	auto fog = std::make_shared<Fog>();
	fog->SetStage(stageNum);
	fog->Init();
	m_objList.push_back(fog);

	// 背景の地形。
	auto landscape = std::make_shared<Landscape>();

	landscape->SetAsset("Asset/Models/Mountain/Mountain2.gltf");
	landscape->Init();
	m_objList.push_back(landscape);

	// 奥に浮かべる島。
	for (const char* islandName : { "Landscape2", "Landscape3" })
	{
		auto island = std::make_shared<Landscape>();
		island->SetParamName(islandName);   // Init より前に渡す
		island->SetAsset("Asset/Models/Mountain/Mountain2.gltf");
		island->Init();
		m_objList.push_back(island);
	}

	// 海。
	auto sea = std::make_shared<Sea>();
	sea->SetAsset("Asset/Models/Sea/Sea.gltf");
	sea->Init();
	m_objList.push_back(sea);

	const std::string stagePath = std::format("Asset/Models/Terrains/Stage{0}/Stage{0}.gltf", stageNum);
	const std::string dataPath = std::format("Asset/Data/Stage/Stage{}/ObjectData.json", stageNum);
	const std::string skyPath = std::format("Asset/Models/Sky/Sky{0}/Sky{0}.gltf", stageNum);

	// ステージの地形(足場・壁)。罠や敵はObjectEditorが配置する。
	std::shared_ptr<StageMesh> stage = nullptr;
	if (KdFileExistence(stagePath))
	{
		stage = std::make_shared<StageMesh>();
		stage->SetAsset(stagePath);
		stage->Init();
		m_objList.push_back(stage);
	}

	auto camera = std::make_shared<TPSCamera>();
	camera->Init();
	m_objList.push_back(camera);

	player = std::make_shared<Player>();
	player->Init();
	player->SetSea(sea);   

	// 操作の説明。
	auto tutorial = std::make_shared<TutorialUI>();
	tutorial->Init();
	tutorial->SetTarget(player);
	m_objList.push_back(tutorial);

	m_objList.push_back(player);

	objecteditor = std::make_shared<ObjectEditor>();
	objecteditor->SetTarget(player);
	objecteditor->SetCamera(camera);
	objecteditor->SetDataPath(dataPath);
	objecteditor->Init();
	m_objList.push_back(objecteditor);

	// デバッグ用のImGuiウィンドウ
	// 調整値のウィンドウ。編集モード中だけ出る
	m_objList.push_back(std::make_shared<ParamEditor>());

	auto debugMenu = std::make_shared<DebugMenu>();
	debugMenu->Init();
	m_objList.push_back(debugMenu);

	// 開始前のカウント。
	auto countdown = std::make_shared<CountdownUI>();
	countdown->Init();
	countdown->SetTarget(player);
	m_objList.push_back(countdown);

	// 操作キーの常時表示。小さく出し続ける
	auto keyguide = std::make_shared<KeyGuideUI>();
	keyguide->Init();
	m_objList.push_back(keyguide);

	// 左上のメダル。
	medalui = std::make_shared<MedalUI>();
	medalui->Init();
	medalui->SetCamera(camera);
	medalui->SetTotal(objecteditor->GetMedalTotal());
	m_objList.push_back(medalui);


	// 背景の空。常にカメラの位置を中心にするので端に到達しない。
	auto sky = std::make_shared<SkyDome>();
	sky->SetAsset(skyPath);
	sky->Init();
	sky->SetTarget(camera);
	sky->SetSceneFog(true);   

	// 描画距離は4000m
	sky->SetDomeScale(7.6f);   // 500m × 7.6 = 3800m
	m_objList.push_back(sky);

	camera->SetTarget(player);
	player->SetCamera(camera);

	KdEffekseerManager::GetInstance().SetCamera(camera->GetCamera());

}



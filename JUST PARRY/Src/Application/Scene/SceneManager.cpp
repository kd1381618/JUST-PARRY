#include "SceneManager.h"

#include "BaseScene/BaseScene.h"
#include "TitleScene/TitleScene.h"
#include "GameScene/GameScene.h"

// 画面のフェード
void SceneManager::UpdateFade()
{
	const float step = 1.0f / (float)m_fadeFrames;

	switch (m_fadeState)
	{
	case FadeState::Out:
		m_fadeAlpha += step;
		if (m_fadeAlpha < 1.0f) { break; }

		m_fadeAlpha = 1.0f;

		// 真っ暗になったこの瞬間に切り替える。
		if (m_stageAdvancePending)
		{
			m_stageAdvancePending = false;

			if (m_stageNum >= kStageMax)
			{
				m_stageNum = 1;                 // 次の周回に備えて戻しておく
				SetNextScene(SceneType::Title);
			}
			else
			{
				++m_stageNum;
				ReloadScene();
			}
		}
		// タイトル→ゲームのように、別のシーンへ移る場合
		if (m_sceneChangePending)
		{
			m_sceneChangePending = false;
			SetNextScene(m_fadeNextScene);
		}

		// すぐ明転させず、真っ暗のまま少し置く。
		m_fadeHoldTimer = m_fadeHoldFrames;
		m_fadeState = FadeState::Hold;
		break;

	case FadeState::Hold:
		--m_fadeHoldTimer;
		if (m_fadeHoldTimer > 0) { break; }
		m_fadeState = FadeState::In;
		break;

	case FadeState::In:
		m_fadeAlpha -= step;
		if (m_fadeAlpha > 0.0f) { break; }

		m_fadeAlpha = 0.0f;
		m_fadeState = FadeState::None;
		break;

	default:
		break;
	}
}

void SceneManager::PreUpdate()
{
	// フェードはシーン切替より先に進める。
	UpdateFade();

	// シーン切替
	// 種類が変わった時だけでなく、作り直しを頼まれた時も通す。
	if (m_currentSceneType != m_nextSceneType || m_reloadRequest)
	{
		m_reloadRequest = false;
		ChangeScene(m_nextSceneType);
	}

	m_currentScene->PreUpdate();
}

void SceneManager::Update()
{
	m_currentScene->Update();
}

void SceneManager::PostUpdate()
{
	m_currentScene->PostUpdate();
}

void SceneManager::PreDraw()
{
	m_currentScene->PreDraw();
}

void SceneManager::Draw()
{
	m_currentScene->Draw();
}

void SceneManager::DrawSprite()
{
	m_currentScene->DrawSprite();

	// フェードはシーンのUIより後に描いて、全部の上に被せる
	if (m_fadeAlpha > 0.0f)
	{
		const Math::Color col = { 0.0f, 0.0f, 0.0f, m_fadeAlpha };
		KdShaderManager::Instance().m_spriteShader.DrawBox(0, 0, 800, 500, &col, true);
	}
}

void SceneManager::DrawDebug()
{
	m_currentScene->DrawDebug();
}

void SceneManager::DrawImGui()
{
	m_currentScene->DrawImGui();
}

const std::list<std::shared_ptr<KdGameObject>>& SceneManager::GetObjList()const
{
	return m_currentScene->GetObjList();
}

void SceneManager::AddObject(const std::shared_ptr<KdGameObject>& _obj)
{
	m_currentScene->AddObject(_obj);
}

void SceneManager::SetRespawnPos(const Math::Vector3& pos)
{
	m_currentScene->SetRespawnPos(pos);
}

void SceneManager::OnGoalReached()
{
	m_currentScene->OnGoalReached();
}

void SceneManager::TakeMedal(const Math::Vector3& pos)
{
	m_currentScene->TakeMedal(pos);
}

bool SceneManager::IsMedalTaken(const Math::Vector3& pos)const
{
	return m_currentScene->IsMedalTaken(pos);
}

int SceneManager::GetMedalCount()const
{
	return m_currentScene->GetMedalCount();
}

bool SceneManager::IsCursorFree()const
{
	// シーンの切り替え中に呼ばれることがあるので、無い時は固定したままにする
	if (!m_currentScene) { return false; }

	return m_currentScene->IsCursorFree();
}

void SceneManager::ChangeScene(SceneType _sceneType)
{
	m_readPause = false; 
	KdEffekseerManager::GetInstance().StopAllEffect();

	KdAudioManager::Instance().StopAllSound();

	// 次のシーンを作成し、現在のシーンにする。
	// ここでは作るだけで中身は組まない
	switch (_sceneType)
	{
		using enum SceneType;

	case Title:
		m_currentScene = std::make_shared<TitleScene>();
		break;

	case StageSelect:
	{
		// セレクトはタイトルと同じシーン。出すUIが違うだけ。
		// 背景もBGMも共通なので、分けると行き来のたびに作り直しになる
		auto front = std::make_shared<TitleScene>();
		front->SetStartMode(TitleScene::Mode::Select);
		m_currentScene = front;
		break;
	}
	case Game:
		m_currentScene = std::make_shared<GameScene>();
		break;
	}

	// 現在のシーン情報を更新
	m_currentSceneType = _sceneType;

	m_currentScene->Init();
}

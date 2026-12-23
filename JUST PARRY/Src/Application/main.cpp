#include "main.h"

#include "Scene/SceneManager.h"
#include "Common/GameSound.h"
#include "Common/GameData.h"



// ---- ロード画面 ----
// 読み込みの進み具合を画面に出す。
//
// 読んでいる間はゲームループがまだ回っていないので、
// 1件読むごとに「描く→Presentする」を呼ぶ。
static void DrawLoading(float rate)
{
	// ロード画面自身の絵。これだけは何より先に要る
	static std::shared_ptr<KdTexture> text =
		KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/Loading/Text.png");
	static std::shared_ptr<KdTexture> white =
		KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/Loading/White.png");
	if (!text || !white) { return; }

	KdDirect3D::Instance().ClearBackBuffer();

	KdSpriteShader& sprite = KdShaderManager::Instance().m_spriteShader;

	// 画面を覆う背景。大きさは実サイズから取る
	RECT client{};
	GetClientRect(Application::Instance().GetWindowHandle(), &client);
	const int sw = client.right - client.left;
	const int sh = client.bottom - client.top;

	const Math::Color back = { 0.06f, 0.07f, 0.09f, 1.0f };
	sprite.DrawTex(white, 0, 0, sw, sh, nullptr, &back);

	// 見出し。幅は元絵の比率から出す
	const float ratio = (float)text->GetWidth() / (float)std::max<UINT>(text->GetHeight(), 1);
	const int textH = 48;
	sprite.DrawTex(text, 0, 45, (int)(textH * ratio), textH);

	// バー。溝を敷いてから中身を重ねる
	const int barW = 600;
	const int barH = 16;
	const int barY = -55;

	const Math::Color groove = { 0.18f, 0.20f, 0.24f, 1.0f };
	sprite.DrawTex(white, 0, barY, barW, barH, nullptr, &groove);

	// pivotを{0, 0.5}にすると左端が基準になるので、左から右へ伸びる
	const Math::Color fill = { 1.0f, 0.82f, 0.35f, 1.0f };
	const auto fillW = (int)(barW * std::clamp(rate, 0.0f, 1.0f));
	if (fillW > 0)
	{
		sprite.DrawTex(white, -barW / 2, barY, fillW, barH,
			nullptr, &fill, { 0.0f, 0.5f });
	}

	// ここまでは裏の絵。これで画面に出る
	KdDirect3D::Instance().WorkSwapChain()->Present(0, 0);
}

//起動時のasset読み込み
static void PreloadAssets()
{
	// ---- 読むものを先に並べる ----
	std::vector<std::string> sounds =
	{
		GameSound::Jump,  GameSound::Parry, GameSound::Hit,
		GameSound::Walk,  GameSound::Run,   GameSound::Fall,
		GameSound::Sword, GameSound::Throw, GameSound::Summon,
		GameSound::Sign,  GameSound::Slash, GameSound::Warp,
		GameSound::Gun,   GameSound::Medal,  GameSound::Splash,
		GameSound::Count321, GameSound::CountGo,GameSound::Underwater,
		GameSound::Button, GameSound::Checkpoint, GameSound::Blade,
		GameSound::TitleBgm, GameSound::GameBgm,
	};

	std::vector<std::string> models =
	{
		// ステージ共通
		"Asset/Models/Chara/PlayerV2/PlayerV2.gltf",
		"Asset/Models/Chara/SwordmanV2/SwordmanV2.gltf",
		"Asset/Models/Chara/Ninja/ninjatest.gltf",
		"Asset/Models/Chara/GunnerV2/GunnerV2.gltf",
		"Asset/Models/Weapon/Shuriken/Shuriken.gltf",
		"Asset/Models/Weapon/Bullet/Bullet.gltf",
		"Asset/Models/Trap/Blade/Blade.gltf",
		"Asset/Models/Trap/Rocket/rocket.gltf",
		"Asset/Models/Item/Medal/Medal.gltf",
		"Asset/Models/Terrains/Block/Block.gltf",   // 地形ブロック。マテリアルをここから借りる

		// 背景の地形と海。
		"Asset/Models/Mountain/Mountain2.gltf",
		"Asset/Models/Sea/Sea.gltf",

		// タイトルとステージセレクトの背景。2つの画面で同じ構図を使い回す
		"Asset/Models/Chara/PlayerV2/TitlePlayer.gltf",
		"Asset/Models/Chara/SwordmanV2/TitleSwordman.gltf",
		"Asset/Models/Chara/GunnerV2/Titlegunner.gltf",
		"Asset/Models/Sky/Black/Black.gltf",        // 暗闇用の黒いドーム
	};

	// 地形と空はステージの数だけある
	for (int i = 1; i <= SceneManager::kStageMax; ++i)
	{
		// Blockで組んだステージには地形のgltfが無い
		const std::string stagePath = std::format("Asset/Models/Terrains/Stage{0}/Stage{0}.gltf", i);
		if (KdFileExistence(stagePath)) { models.push_back(stagePath); }

		models.push_back(std::format("Asset/Models/Sky/Sky{0}/Sky{0}.gltf", i));
	}

	std::vector<std::string> textures =
	{
		"Asset/Textures/Black.png",
		"Asset/Textures/UI/cursor.png",
		"Asset/Textures/UI/clickeffect.png",

		// 操作説明
		"Asset/Textures/UI/Key/A.png",
		"Asset/Textures/UI/Key/D.png",
		"Asset/Textures/UI/Key/SPACEALTERNATIVE.png",
		"Asset/Textures/UI/Key/MouseL.png",
		"Asset/Textures/UI/Key/Row/Move.png",
		"Asset/Textures/UI/Key/Row/Jump.png",
		"Asset/Textures/UI/Key/Row/Parry.png",
		"Asset/Textures/UI/Tutorial/MOVE.png",
		"Asset/Textures/UI/Tutorial/JUMP.png",
		"Asset/Textures/UI/Tutorial/PARRY.png",
		"Asset/Textures/UI/Tutorial/MEDAL.png",
		"Asset/Textures/UI/Tutorial/PressMe.png",      // 操作窓の「押してみよう」
		"Asset/Textures/UI/Tutorial/ClickClose.png",   // 説明窓の「クリックで閉じる」

		// 説明窓(予兆・メダル)の写真と文章
		"Asset/Textures/UI/Tutorial/SignCut.png",
		"Asset/Textures/UI/Tutorial/Parry1.png",
		"Asset/Textures/UI/Tutorial/Parry2.png",
		"Asset/Textures/UI/Tutorial/MedalCut.png",
		"Asset/Textures/UI/Tutorial/Medal1.png",
		"Asset/Textures/UI/Tutorial/Medal2.png",

		// 2面(忍者)・3面(刃)・4面(結晶)の説明窓
		"Asset/Textures/UI/Tutorial/NINJA.png",
		"Asset/Textures/UI/Tutorial/NinjaCut.png",
		"Asset/Textures/UI/Tutorial/Ninja1.png",
		"Asset/Textures/UI/Tutorial/Ninja2.png",
		"Asset/Textures/UI/Tutorial/BLADE.png",
		"Asset/Textures/UI/Tutorial/BladeCut.png",
		"Asset/Textures/UI/Tutorial/Blade1.png",
		"Asset/Textures/UI/Tutorial/Blade2.png",
		"Asset/Textures/UI/Tutorial/ROCKET.png",
		"Asset/Textures/UI/Tutorial/RocketCut.png",
		"Asset/Textures/UI/Tutorial/Rocket1.png",
		"Asset/Textures/UI/Tutorial/Rocket2.png",

		// 足元の丸影(プレイヤーと敵)
		"Asset/Textures/Shadow/Blob.png",

		// ゲーム中に作られるもの
		"Asset/Textures/UI/GameOverUI/FailedSlash_Sheet.png",
		"Asset/Textures/UI/GameOverUI/Flash.png",
		"Asset/Textures/UI/GameOverUI/ParryText.png",
		"Asset/Textures/UI/GameOverUI/BtnRetry.png",
		"Asset/Textures/UI/GoalUI/BtnNext.png",
		"Asset/Textures/UI/GoalUI/BtnPlate.png",
		"Asset/Textures/UI/GoalUI/BtnSelect.png",
		"Asset/Textures/UI/GoalUI/Clear.png",
		"Asset/Textures/UI/GoalUI/MedalIcon.png",
		"Asset/Textures/UI/GoalUI/Panel.png",

		// 画面の切り替わりで作られるもの
		"Asset/Textures/UI/Countdown/Count1.png",
		"Asset/Textures/UI/Countdown/Count2.png",
		"Asset/Textures/UI/Countdown/Count3.png",
		"Asset/Textures/UI/Countdown/Go.png",
		"Asset/Textures/UI/SelectUI/BtnBack.png",
		"Asset/Textures/UI/SelectUI/CardPanel.png",   // カードの板(9スライス)
		"Asset/Textures/UI/SelectUI/Cleared.png",
		"Asset/Textures/UI/SelectUI/Stage1.png",
		"Asset/Textures/UI/SelectUI/Stage2.png",
		"Asset/Textures/UI/SelectUI/Stage3.png",
		"Asset/Textures/UI/SelectUI/Stage4.png",
		"Asset/Textures/UI/SelectUI/Title.png",
		"Asset/Textures/UI/Title/Logo.png",
		"Asset/Textures/UI/Title/Sub.png",
		"Asset/Textures/UI/Title/BtnStart.png",
		"Asset/Textures/UI/Title/BtnExit.png",

		// 板ポリゴンのマテリアル。
		"Asset/Textures/Checkpoint/CheckpointGate.png",
		"Asset/Textures/Trail/TrailSword.png",
		"Asset/Textures/Trail/TrailBladeEdge.png",
		"Asset/Textures/Trail/TrailBullet.png",
	};

	// ---- 読みながら進み具合を出す ----
	const auto total = (int)(sounds.size() + models.size() + textures.size());
	int done = 0;

	// 1件読み終わるたびに呼ぶ
	auto step = [&]()
	{
		done++;
		DrawLoading((float)done / (float)total);

		// 読んでいる間もウィンドウの応答を返す。
		Application::Instance().PumpMessages();
	};

	DrawLoading(0.0f);   // 1件目を読む前に、まず空のバーを出す

	for (const std::string& path : sounds)
	{
		// LoadSoundAssetsは一覧をまとめて受け取る形なので、
		// 1件ずつ渡して進み具合を出せるようにする
		std::initializer_list<std::string_view> one = { path };
		KdAudioManager::Instance().LoadSoundAssets(one);
		step();
	}

	// 3D音の距離減衰。
	KdAudioManager::Instance().SetDefault3DCurveDistanceScaler(GameSound::Distance3D);

	for (const std::string& path : models)
	{
		KdAssets::Instance().m_modeldatas.GetData(path);
		step();
	}

	for (const std::string& path : textures)
	{
		KdAssets::Instance().m_textures.GetData(path);
		step();
	}
}

// マウスカーソルの表示切り替え。
static void UpdateCursorVisible()
{
	static bool s_shown = true;                             // 起動時は表示されている
	const bool want = SceneManager::Instance().IsEditMode();

	if (want == s_shown) { return; }

	ShowCursor(want);
	s_shown = want;
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// エントリーポイント
// アプリケーションはこの関数から進行する
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_  HINSTANCE, _In_ LPSTR , _In_ int)
{
	// メモリリークを知らせる
	_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);

	// COM初期化
	if (FAILED(CoInitializeEx(nullptr, COINIT_MULTITHREADED)))
	{
		CoUninitialize();

		return 0;
	}

	// mbstowcs_s関数で日本語対応にするために呼ぶ
	setlocale(LC_ALL, "japanese");

	//===================================================================
	// 実行]
	//===================================================================
	Application::Instance().Execute();

	// COM解放
	CoUninitialize();

	return 0;
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// アプリケーション更新開始
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void Application::KdBeginUpdate()
{
	// 入力状況の更新
	KdInputManager::Instance().Update();

	// 空間環境の更新
	KdShaderManager::Instance().WorkAmbientController().Update();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// アプリケーション更新終了
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void Application::KdPostUpdate()
{
	// 3DSoundListnerの行列を更新
	KdAudioManager::Instance().SetListnerMatrix(KdShaderManager::Instance().GetCameraCB().mView.Invert());
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// アプリケーション更新の前処理
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void Application::PreUpdate()
{
	UpdateCursorVisible();

	SceneManager::Instance().PreUpdate();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// アプリケーション更新
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void Application::Update()
{
	SceneManager::Instance().Update();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// アプリケーション更新の後処理
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void Application::PostUpdate()
{
	SceneManager::Instance().PostUpdate();

	// Effekseerエフェクトの更新(再生中エフェクトの時間経過とカメラ行列の反映)
	if (!SceneManager::Instance().IsReadPause())
	{
		KdEffekseerManager::GetInstance().Update();
	}
	else
	{
		KdEffekseerManager::GetInstance().UpdateCameraOnly();
	}
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// アプリケーション描画開始
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void Application::KdBeginDraw(bool usePostProcess)
{
	KdDirect3D::Instance().ClearBackBuffer();

	KdShaderManager::Instance().WorkAmbientController().Draw();

	if (!usePostProcess) return;
	KdShaderManager::Instance().m_postProcessShader.Draw();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// アプリケーション描画終了
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void Application::KdPostDraw()
{
	// Imguiのレンダリング
	KdDebugGUI::Instance().GuiProcess();

	// BackBuffer -> 画面表示
	KdDirect3D::Instance().WorkSwapChain()->Present(0, 0);
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// アプリケーション描画の前処理
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void Application::PreDraw()
{
	SceneManager::Instance().PreDraw();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// アプリケーション描画
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void Application::Draw()
{
	SceneManager::Instance().Draw();

	// Effekseerエフェクトの描画(3Dシーンの上に重ねる。ポストエフェクトより前なのでブルーム等も乗る)
	KdEffekseerManager::GetInstance().Draw();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// アプリケーション描画の後処理
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void Application::PostDraw()
{
	// 画面のぼかしや被写界深度処理の実施
	KdShaderManager::Instance().m_postProcessShader.PostEffectProcess();

	// 現在のシーンのデバッグ描画
	SceneManager::Instance().DrawDebug();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 2Dスプライトの描画
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void Application::DrawSprite()
{
	SceneManager::Instance().DrawSprite();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// アプリケーション初期設定
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
bool Application::Init(int w, int h)
{
	//===================================================================
	// ウィンドウ作成
	//===================================================================
	if (m_window.Create(w, h, "3D GameProgramming", "Window") == false) {
		MessageBoxA(nullptr, "ウィンドウ作成に失敗", "エラー", MB_OK);
		return false;
	}

	//===================================================================
	// フルスクリーン確認
	//===================================================================
	bool bFullScreen = false;
//	if (MessageBoxA(m_window.GetWndHandle(), "フルスクリーンにしますか？", "確認", MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) == IDYES) {
//		bFullScreen = true;
//	}

	//===================================================================
	// Direct3D初期化
	//===================================================================

	// デバイスのデバッグモードを有効にする
	bool deviceDebugMode = false;
#ifdef _DEBUG
	deviceDebugMode = true;
#endif

	// Direct3D初期化
	std::string errorMsg;
	if (KdDirect3D::Instance().Init(m_window.GetWndHandle(), w, h, deviceDebugMode, errorMsg) == false) {
		MessageBoxA(m_window.GetWndHandle(), errorMsg.c_str(), "Direct3D初期化失敗", MB_OK | MB_ICONSTOP);
		return false;
	}

	// フルスクリーン設定
	if (bFullScreen) {
		HRESULT hr;

		hr = KdDirect3D::Instance().SetFullscreenState(TRUE, 0);
		if (FAILED(hr))
		{
			MessageBoxA(m_window.GetWndHandle(), "フルスクリーン設定失敗", "Direct3D初期化失敗", MB_OK | MB_ICONSTOP);
			return false;
		}
	}

	//===================================================================
	// imgui初期化
	//===================================================================
	KdDebugGUI::Instance().GuiInit(w, h);

	//===================================================================
	// シェーダー初期化
	//===================================================================
	KdShaderManager::Instance().Init();

	//===================================================================
	// オーディオ初期化
	//===================================================================
	KdAudioManager::Instance().Init();

	//===================================================================
	// Effekseer初期化
	//===================================================================
	KdEffekseerManager::GetInstance().Create(w, h);

	//===================================================================
	// フォント初期化
	//===================================================================
	KdFontManager::Instance().Init(GetWindowHandle());
	
	//===================================================================
	// ゲーム固有の初期化
	//===================================================================
	// カーソルの表示は UpdateCursorVisible() が毎フレーム管理する。
	// ShowCursor はカウンタなので、ここで下げてしまうと数が合わなくなる


	// キーボード入力デバイスを作成
	auto keyboard = std::make_unique<KdInputCollector>();

	// アクション名 ← キーコード の対応を登録
	keyboard->AddButton("Space", new KdInputButtonForWindows(VK_SPACE));
	keyboard->AddButton("Shift", new KdInputButtonForWindows(VK_SHIFT));
	keyboard->AddButton("MouseL", new KdInputButtonForWindows(VK_LBUTTON));
	keyboard->AddButton("MouseR", new KdInputButtonForWindows(VK_RBUTTON));
	keyboard->AddButton("Tab", new KdInputButtonForWindows(VK_TAB));
	// 自動走行中の左右移動。どれか1つでも押されていれば反応する
	keyboard->AddButton("Left", new KdInputButtonForWindows({ 'A', VK_LEFT }));
	keyboard->AddButton("Right", new KdInputButtonForWindows({ 'D', VK_RIGHT }));
	keyboard->AddButton("Invincible", new KdInputButtonForWindows('I'));   // デバッグ用の無敵切り替え

	KdInputManager::Instance().AddDevice("keyboard", keyboard);

	//===================================================================
	// セーブデータ。無ければ全部0のまま始まる
	GameData::Instance().Load();

	// アセットの先読み
	// シーン切り替えのフレームで読み込まないようにする
	//===================================================================
	PreloadAssets();

	return true;
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// アプリケーション実行
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void Application::Execute()
{
	KdCSVData windowData("Asset/Data/WindowSettings.csv");
	const std::vector<std::string>& sizeData = windowData.GetLine(0);

	//===================================================================
	// 初期設定(ウィンドウ作成、Direct3D初期化など)
	//===================================================================
	if (Application::Instance().Init(atoi(sizeData[0].c_str()), atoi(sizeData[1].c_str())) == false) {
		return;
	}

	//===================================================================
	// ゲームループ
	//===================================================================

	// 時間
	m_fpsController.Init();

	// ループ
	while (1)
	{
		// 処理開始時間Get
		m_fpsController.UpdateStartTime();

		// ゲーム終了指定があるときはループ終了
		if (m_endFlag)
		{
			break;
		}

		//=========================================
		//
		// ウィンドウ関係の処理
		//
		//=========================================

		// ウィンドウのメッセージを処理する
		m_window.ProcessMessage();

		// ウィンドウが破棄されてるならループ終了
		if (m_window.IsCreated() == false)
		{
			break;
		}

		if (GetAsyncKeyState(VK_ESCAPE))
		{
//			if (MessageBoxA(m_window.GetWndHandle(), "本当にゲームを終了しますか？",
//				"終了確認", MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) == IDYES)
			{
				End();
			}
		}

		//=========================================
		//
		// アプリケーション更新処理
		//
		//=========================================

		KdBeginUpdate();
		{
			PreUpdate();

			Update();

			PostUpdate();
		}
		KdPostUpdate();

		//=========================================
		//
		// アプリケーション描画処理
		//
		//=========================================

		KdBeginDraw();
		{
			PreDraw();

			Draw();

			PostDraw();

			DrawSprite();
		}
		KdPostDraw();

		//=========================================
		//
		// フレームレート制御
		//
		//=========================================

		m_fpsController.Update();

		const std::string titlebar = std::format("JUST PARRY FPS:{}", m_fpsController.m_nowfps);
		SetWindowTextA(m_window.GetWndHandle(), titlebar.c_str());
	}

	//===================================================================
	// アプリケーション解放
	//===================================================================
	Release();
}

// アプリケーション終了
void Application::Release()
{
	KdEffekseerManager::GetInstance().Release();

	KdInputManager::Instance().Release();

	KdShaderManager::Instance().Release();

	KdAudioManager::Instance().Release();

	KdDirect3D::Instance().Release();

	// ウィンドウ削除
	m_window.Release();
}

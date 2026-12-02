#include "TutorialUI.h"
#include"../../Chara/Player/Player.h"
#include"../../../Scene/SceneManager.h"

void TutorialUI::Init()
{
	// 調整値をJSONで上書きする。ファイルが無ければ既定値のまま動く
	ParamIO::Load(m_p, "TutorialUI");

	// 板はゴール画面と同じ絵。見た目が揃うし、素材も増えない
	m_panel = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/GoalUI/Panel.png");

	const std::string dir = "Asset/Textures/UI/Tutorial/";

	// 見出し。PARRY は説明窓と操作窓で同じ絵を使う
	m_text[Move] = KdAssets::Instance().m_textures.GetData(dir + "MOVE.png");
	m_text[Jump] = KdAssets::Instance().m_textures.GetData(dir + "JUMP.png");
	m_text[Parry] = KdAssets::Instance().m_textures.GetData(dir + "PARRY.png");
	m_text[ParryInfo] = m_text[Parry];
	m_text[MedalInfo] = KdAssets::Instance().m_textures.GetData(dir + "MEDAL.png");
	m_text[NinjaInfo] = KdAssets::Instance().m_textures.GetData(dir + "NINJA.png");
	m_text[BladeInfo] = KdAssets::Instance().m_textures.GetData(dir + "BLADE.png");
	m_text[GunnerInfo] = KdAssets::Instance().m_textures.GetData(dir + "GUNNER.png");
	m_text[RocketInfo] = KdAssets::Instance().m_textures.GetData(dir + "ROCKET.png");

	// 説明窓の中身
	m_shot[ParryInfo] = KdAssets::Instance().m_textures.GetData(dir + "SignCut.png");
	m_line1[ParryInfo] = KdAssets::Instance().m_textures.GetData(dir + "Parry1.png");
	m_line2[ParryInfo] = KdAssets::Instance().m_textures.GetData(dir + "Parry2.png");
	m_shot[MedalInfo] = KdAssets::Instance().m_textures.GetData(dir + "MedalCut.png");
	m_line1[MedalInfo] = KdAssets::Instance().m_textures.GetData(dir + "Medal1.png");
	m_line2[MedalInfo] = KdAssets::Instance().m_textures.GetData(dir + "Medal2.png");

	m_shot[NinjaInfo] = KdAssets::Instance().m_textures.GetData(dir + "NinjaCut.png");
	m_line1[NinjaInfo] = KdAssets::Instance().m_textures.GetData(dir + "Ninja1.png");
	m_line2[NinjaInfo] = KdAssets::Instance().m_textures.GetData(dir + "Ninja2.png");

	// 刃と結晶
	m_shot[BladeInfo] = KdAssets::Instance().m_textures.GetData(dir + "BladeCut.png");
	m_line1[BladeInfo] = KdAssets::Instance().m_textures.GetData(dir + "Blade1.png");
	m_line2[BladeInfo] = KdAssets::Instance().m_textures.GetData(dir + "Blade2.png");
	m_shot[RocketInfo] = KdAssets::Instance().m_textures.GetData(dir + "RocketCut.png");
	m_line1[RocketInfo] = KdAssets::Instance().m_textures.GetData(dir + "Rocket1.png");
	m_line2[RocketInfo] = KdAssets::Instance().m_textures.GetData(dir + "Rocket2.png");

	// 銃士
	m_shot[GunnerInfo] = KdAssets::Instance().m_textures.GetData(dir + "GunnerCut.png");
	m_line1[GunnerInfo] = KdAssets::Instance().m_textures.GetData(dir + "Gunner1.png");
	m_line2[GunnerInfo] = KdAssets::Instance().m_textures.GetData(dir + "Gunner2.png");

	m_keyA = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/Key/A.png");
	m_keyD = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/Key/D.png");
	m_keySpace = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/Key/SPACEALTERNATIVE.png");
	m_mouse = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/Key/MouseL.png");
	m_pressText = KdAssets::Instance().m_textures.GetData(dir + "PressMe.png");
	m_clickText = KdAssets::Instance().m_textures.GetData(dir + "ClickClose.png");
}

// その話題を出す距離。調整値は話題番号で引ける配列になっている
float TutorialUI::AtOf(int topic)const
{
	if (topic < 0 || topic >= TopicNum) { return 0.0f; }
	return m_p.at[topic];
}

// その話題を出す面。
int TutorialUI::StageOf(int topic)const
{
	if (topic < 0 || topic >= TopicNum) { return 0; }
	return m_p.stage[topic];
}

// 閉じる入力。押させるキーは話題の表に書いてある
bool TutorialUI::IsCloseInput(int topic)const
{
	// ImGuiの窓を触っている間は閉じない。
	if (const ImGuiIO& io = ImGui::GetIO();
		io.WantCaptureMouse || io.WantCaptureKeyboard) { return false; }

	if (topic < 0 || topic >= TopicNum) { return false; }

	const TopicDef& def = kTopics[topic];
	const KdInputManager& input = KdInputManager::Instance();

	if (def.closeKey && input.IsPress(def.closeKey))   { return true; }
	if (def.closeKey2 && input.IsPress(def.closeKey2)) { return true; }
	return false;
}

void TutorialUI::Open(int topic)
{
	m_topic = topic;
	m_time = 0.0f;
	m_done[topic] = true;      // 1ステージに1回だけ

	if (std::shared_ptr<Player> p = m_wpPlayer.lock()) { p->FreezeForRead(); }

	SceneManager::Instance().SetReadPause(true);
}

void TutorialUI::Close()
{
	m_topic = -1;
	m_unfreezeWait = 0;

	Unfreeze();
}

// 止めていたものを動かし直す
void TutorialUI::Unfreeze()
{
	if (std::shared_ptr<Player> p = m_wpPlayer.lock()) { p->Unfreeze(); }

	SceneManager::Instance().SetReadPause(false);
}

// クリックで閉じた時。
void TutorialUI::CloseByClick()
{
	m_topic = -1;
	m_unfreezeWait = 1;
}

void TutorialUI::Update()
{
	std::shared_ptr<Player> spPlayer = m_wpPlayer.lock();
	if (!spPlayer) { return; }

	if (UpdateUnfreezeWait()) { return; }

	const int stage = SceneManager::Instance().GetStageNum();

	// 窓が出ている間は閉じ方だけ見て、新しいものは出さない
	if (m_topic >= 0)
	{
		UpdateShownWindow(stage);
		return;
	}

	TryOpenNext(*spPlayer, stage);
}

// 閉じた次のフレームで、止めていたものを動かし直す。
// 戻り値が true なら、このフレームはもう何もしない
bool TutorialUI::UpdateUnfreezeWait()
{
	if (m_unfreezeWait <= 0) { return false; }

	m_unfreezeWait--;
	if (m_unfreezeWait <= 0) { Unfreeze(); }
	return true;
}

// 出ている窓。閉じる入力を待つ
void TutorialUI::UpdateShownWindow(int stage)
{
	// 出ている最中に面が変わった(ParamEditorで値をいじった)時は閉じる。
	if (StageOf(m_topic) != stage) { Close(); return; }

	m_time += 1.0f;

	// 出た直後は受け付けない。
	if (m_time < m_p.inputDelay) { return; }

	// このオブジェクトはプレイヤーより先に更新される。
	if (!IsCloseInput(m_topic)) { return; }

	// 説明窓はクリックで閉じるので、その1クリックをゲームに流さない
	if (KindOf(m_topic) == InfoWindow) { CloseByClick(); }
	else { Close(); }
}

// まだ出していないもののうち、この面で、もう通り過ぎた話題を1つ出す。
void TutorialUI::TryOpenNext(const Player& player, int stage)
{
	// 空中では出さない。
	if (!player.IsGround()) { return; }

	// ゲーム内の z は負なので、進んだ距離は符号を反転して測る
	const float run = -player.GetPos().z;

	for (int i = 0; i < TopicNum; i++)
	{
		if (m_done[i]) { continue; }
		if (StageOf(i) != stage) { continue; }   // この面で教えるものだけ
		if (run < AtOf(i)) { continue; }

		Open(i);
		return;
	}
}

// 窓の中心。画面の右上に寄せる。
Math::Vector2 TutorialUI::PanelCenter(const Math::Vector2& panelSize)const
{
	const float halfW = KdDirect3D::Instance().GetBackBuffer()->GetWidth()  * 0.5f;
	const float halfH = KdDirect3D::Instance().GetBackBuffer()->GetHeight() * 0.5f;

	return { halfW - panelSize.x * 0.5f - m_p.screenMargin.x,
			 halfH - panelSize.y * 0.5f - m_p.screenMargin.y };
}

// 受け付けが始まってからの明滅。
float TutorialUI::BlinkAlpha()const
{
	if (m_time < m_p.inputDelay || m_p.hintBlink <= 0.0f) { return 1.0f; }

	const float w = sinf(m_time / m_p.hintBlink * 2.0f * DirectX::XM_PI) * 0.5f + 0.5f;
	return m_p.hintMinAlpha + (1.0f - m_p.hintMinAlpha) * w;
}

// キーが沈む量。点滅と同じ波を使う。
float TutorialUI::PressOffset()const
{
	if (m_time < m_p.inputDelay || m_p.hintBlink <= 0.0f) { return 0.0f; }

	const float w = sinf(m_time / m_p.hintBlink * 2.0f * DirectX::XM_PI) * 0.5f + 0.5f;
	return (1.0f - w) * m_p.pressDepth;
}

// 高さだけ決めて、横幅は元絵の比率から出す。
void TutorialUI::DrawFit(const std::shared_ptr<KdTexture>& tex, float cx, float cy,
	float height, const Math::Color& col)const
{
	if (!tex) { return; }

	const float ratio = (float)tex->GetWidth() / (float)std::max<UINT>(tex->GetHeight(), 1);
	KdShaderManager::Instance().m_spriteShader.DrawTex(
		tex, (int)cx, (int)cy, (int)(height * ratio), (int)height, nullptr, &col);
}

void TutorialUI::DrawSprite()
{
	if (m_topic < 0) { return; }

	// 出現の進み具合。0で出始め、1で出きった状態
	float t = (m_p.appearFrames > 0.0f) ? (m_time / m_p.appearFrames) : 1.0f;
	t = std::clamp(t, 0.0f, 1.0f);
	const float ease = 1.0f - (1.0f - t) * (1.0f - t);

	const float scale = m_p.appearScale + (1.0f - m_p.appearScale) * ease;
	const Math::Color fade = { 1.0f, 1.0f, 1.0f, ease };

	const bool isInfo = (KindOf(m_topic) == InfoWindow);

	// 板の大きさは種類で変わる。
	const Math::Vector2 panelSize = isInfo ? m_p.infoPanelSize : m_p.panelSize;

	// 窓の中心。大きさが決まってからでないと右上に寄せられない
	const Math::Vector2 c = PanelCenter(panelSize) + m_p.panelPos;

	// 角を歪ませないよう9つに分けて描く(UIPanel.h)
	UIPanel::Draw(m_panel, c.x, c.y,
		panelSize.x * scale, panelSize.y * scale,
		m_p.panelMargin.x, m_p.panelMargin.y, fade);

	if (t < 1.0f) { return; }   // 板が出きるまで中身は出さない

	if (isInfo) { DrawInfoWindow(c); }
	else        { DrawKeyWindow(c); }
}

// 説明窓。見出し・写真・文章2行・閉じ方の合図
void TutorialUI::DrawInfoWindow(const Math::Vector2& c)
{
	KdSpriteShader& sprite = KdShaderManager::Instance().m_spriteShader;

	DrawFit(m_text[m_topic], c.x, c.y + m_p.infoHeadY, m_p.infoHeadHeight, kWhiteColor);

	// 写真。
	if (m_shot[m_topic])
	{
		sprite.DrawTex(m_shot[m_topic], (int)c.x, (int)(c.y + m_p.shotY),
			(int)m_p.shotSize.x, (int)m_p.shotSize.y);
	}

	// 文章。2行目が無い話題もあるが、DrawFit が空を飛ばす
	DrawFit(m_line1[m_topic], c.x, c.y + m_p.line1Y, m_p.lineHeight, kWhiteColor);
	DrawFit(m_line2[m_topic], c.x, c.y + m_p.line2Y, m_p.lineHeight, kWhiteColor);

	DrawClickHint(c);
}

// 「クリックで閉じる」
void TutorialUI::DrawClickHint(const Math::Vector2& c)
{
	if (m_time < m_p.inputDelay) { return; }

	KdSpriteShader& sprite = KdShaderManager::Instance().m_spriteShader;
	const Math::Color hint = { 1.0f, 1.0f, 1.0f, BlinkAlpha() };

	const float iconW = m_p.clickHintSize;
	const float textW = m_clickText
		? m_p.clickTextHeight * (float)m_clickText->GetWidth()
		/ (float)std::max<UINT>(m_clickText->GetHeight(), 1)
		: 0.0f;
	const float total = iconW + m_p.clickHintGap + textW;

	const float hy = c.y + m_p.clickHintY;
	float x = c.x - total * 0.5f;

	sprite.DrawTex(m_mouse, (int)x, (int)hy,
		(int)iconW, (int)iconW, nullptr, &hint, { 0.0f, 0.5f });

	x += iconW + m_p.clickHintGap;
	sprite.DrawTex(m_clickText, (int)x, (int)hy,
		(int)textW, (int)m_p.clickTextHeight, nullptr, &hint, { 0.0f, 0.5f });
}

// 操作窓。押させるキーの絵・見出し・「押してみよう」
void TutorialUI::DrawKeyWindow(const Math::Vector2& c)
{
	const Math::Color keyCol = { 1.0f, 1.0f, 1.0f, BlinkAlpha() };

	// 点滅に合わせてキーを沈める。
	const float ky = c.y + m_p.keyY - PressOffset();

	DrawKeyIcon(c, ky, keyCol);

	DrawFit(m_text[m_topic], c.x, c.y + m_p.textY, m_p.textSize.y, kWhiteColor);

	// 「押してみよう」。
	if (m_time >= m_p.inputDelay)
	{
		DrawFit(m_pressText, c.x, c.y + m_p.pressTextY,
			m_p.pressTextHeight, kWhiteColor);
	}
}

// 押させるキーの絵。話題によって並べ方が違う
void TutorialUI::DrawKeyIcon(const Math::Vector2& c, float ky, const Math::Color& col)
{
	KdSpriteShader& sprite = KdShaderManager::Instance().m_spriteShader;

	if (m_topic == Move)
	{
		// A と D を中央寄せで横に並べる
		const float wA = m_keyA ? m_keyA->GetWidth() * m_p.keyScale : 0.0f;
		const float wD = m_keyD ? m_keyD->GetWidth() * m_p.keyScale : 0.0f;
		const float hA = m_keyA ? m_keyA->GetHeight() * m_p.keyScale : 0.0f;
		const float total = wA + 12.0f + wD;

		float x = c.x - total * 0.5f;
		sprite.DrawTex(m_keyA, (int)x, (int)ky, (int)wA, (int)hA, nullptr, &col, { 0.0f, 0.5f });
		x += wA + 12.0f;
		sprite.DrawTex(m_keyD, (int)x, (int)ky, (int)wD, (int)hA, nullptr, &col, { 0.0f, 0.5f });
		return;
	}

	if (m_topic == Jump)
	{
		const float w = m_keySpace ? m_keySpace->GetWidth() * m_p.keyScale : 0.0f;
		const float h = m_keySpace ? m_keySpace->GetHeight() * m_p.keyScale : 0.0f;
		sprite.DrawTex(m_keySpace, (int)c.x, (int)ky, (int)w, (int)h, nullptr, &col);
		return;
	}

	// 残りはマウス
	const auto s = (int)m_p.mouseSize;
	sprite.DrawTex(m_mouse, (int)c.x, (int)ky, s, s, nullptr, &col);
}

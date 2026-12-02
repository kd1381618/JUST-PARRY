#include "TitleUI.h"
#include"../../../Common/MousePos.h"
#include"../../../Scene/SceneManager.h"
#include"../../../Common/GameSound.h"

void TitleUI::Init()
{
	// 調整値をJSONで上書きする。ファイルが無ければ既定値のまま動く
	ParamIO::Load(m_p, "TitleUI");

	m_logo = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/Title/Logo.png");
	m_sub = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/Title/Sub.png");

	// 板はゴール画面と同じ絵を使う。見た目が揃うし、素材も増えない
	m_btnPlate = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/GoalUI/BtnPlate.png");
	m_btnStart = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/Title/BtnStart.png");
	m_btnExit = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/Title/BtnExit.png");
}

// マウスがその矩形の上にあるか。
bool TitleUI::IsHover(const Math::Vector2& center, const Math::Vector2& size)const
{
	const Math::Vector2 m = MousePos::Sprite();

	return fabsf(m.x - center.x) <= size.x * 0.5f
		&& fabsf(m.y - center.y) <= size.y * 0.5f;
}

TitleUI::Result TitleUI::HoveredButton()const
{
	if (IsHover(m_p.startPos, m_p.btnSize)) { return Result::Start; }
	if (IsHover(m_p.exitPos, m_p.btnSize)) { return Result::Exit; }
	return Result::None;
}

void TitleUI::Update()
{
	if (!m_active) { return; }

	// どのボタンに乗っているか。
	const Result now = HoveredButton();

	// 別のボタンへ移った瞬間だけ鳴らす
	if (now != m_hovered)
	{
		m_hovered = now;
		if (now != Result::None)
		{
			if (std::shared_ptr<KdSoundInstance> se =
				KdAudioManager::Instance().Play(GameSound::Button))
			{
				se->SetVolume(GameSound::VolButton);
			}
		}
	}

	if (m_result != Result::None) { return; }   // もう決まっている
	if (!KdInputManager::Instance().IsPress("MouseL")) { return; }

	m_result = now;
}

// 影
void TitleUI::DrawTextWithShadow(const std::shared_ptr<KdTexture>& tex,
	const Math::Vector2& pos, const Math::Vector2& size, const Math::Color& col)const
{
	KdSpriteShader& sprite = KdShaderManager::Instance().m_spriteShader;

	sprite.DrawTex(tex, (int)(pos.x + m_p.shadowOffset.x), (int)(pos.y + m_p.shadowOffset.y),
		(int)size.x, (int)size.y, nullptr, &m_p.shadowColor);

	sprite.DrawTex(tex, (int)pos.x, (int)pos.y, (int)size.x, (int)size.y, nullptr, &col);
}

void TitleUI::DrawSprite()
{
	if (!m_active) { return; }

	KdSpriteShader& sprite = KdShaderManager::Instance().m_spriteShader;

	sprite.DrawTex(m_sub, (int)m_p.subPos.x, (int)m_p.subPos.y,
		(int)m_p.subSize.x, (int)m_p.subSize.y, &m_p.subRc);
	sprite.DrawTex(m_logo, (int)m_p.logoPos.x, (int)m_p.logoPos.y,
		(int)m_p.logoSize.x, (int)m_p.logoSize.y, &m_p.logoRc);

	// ---- ボタン ----
	// カーソルが乗っている方だけ明るくする
	const bool hoverStart = IsHover(m_p.startPos, m_p.btnSize);
	const bool hoverExit = IsHover(m_p.exitPos, m_p.btnSize);

	const Math::Color plateHover = { 1.4f, 1.4f, 1.5f, 1.0f };

	sprite.DrawTex(m_btnPlate, (int)m_p.startPos.x, (int)m_p.startPos.y,
		(int)m_p.btnSize.x, (int)m_p.btnSize.y, nullptr,
		hoverStart ? &plateHover : &kWhiteColor);
	DrawTextWithShadow(m_btnStart, m_p.startPos, m_p.startTextSize,
		hoverStart ? m_p.btnHover : kWhiteColor);

	sprite.DrawTex(m_btnPlate, (int)m_p.exitPos.x, (int)m_p.exitPos.y,
		(int)m_p.btnSize.x, (int)m_p.btnSize.y, nullptr,
		hoverExit ? &plateHover : &kWhiteColor);
	DrawTextWithShadow(m_btnExit, m_p.exitPos, m_p.exitTextSize,
		hoverExit ? m_p.btnHover : kWhiteColor);
}

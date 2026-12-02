#include "GoalUI.h"
#include"../../../Common/MousePos.h"
#include"../../../Common/GameSound.h"

void GoalUI::Init()
{
	// 調整値をJSONで上書きする。ファイルが無ければ既定値のまま動く
	ParamIO::Load(m_p, "GoalUI");

	m_black = KdAssets::Instance().m_textures.GetData("Asset/Textures/Black.png");

	m_panel = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/GoalUI/Panel.png");

	m_clear = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/GoalUI/Clear.png");

	m_medal = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/GoalUI/MedalIcon.png");

	m_btnPlate = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/GoalUI/BtnPlate.png");

	m_btnNext = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/GoalUI/BtnNext.png");

	m_btnSelect = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/GoalUI/BtnSelect.png");
}

// マウスがその矩形の上にあるか。
bool GoalUI::IsHover(const Math::Vector2& center, const Math::Vector2& size)const
{
	const Math::Vector2 m = MousePos::Sprite();

	return fabsf(m.x - center.x) <= size.x * 0.5f
		&& fabsf(m.y - center.y) <= size.y * 0.5f;
}

void GoalUI::Update()
{
	m_time += 1.0f;

	// メダルが1枚出るたびに鳴らす。出現の演出と音を合わせる
	const int shown = (int)((m_time - m_p.appearFrames) / m_p.medalDelay) + 1;
	while (m_shownMedal < shown && m_shownMedal < m_taken)
	{
		m_shownMedal++;
		if (std::shared_ptr<KdSoundInstance> se = KdAudioManager::Instance().Play(GameSound::Medal))
		{
			se->SetVolume(GameSound::VolMedal * 0.6f);
		}
	}

	if (m_result != Result::None) { return; }   // もう決まっている
	if (m_time < m_p.appearFrames) { return; }  // 出きるまでは押させない
	if (!KdInputManager::Instance().IsPress("MouseL")) { return; }

	if (IsHover(m_p.btnNextPos, m_p.btnSize)) { m_result = Result::NextStage; }
	else if (IsHover(m_p.btnSelectPos, m_p.btnSize)) { m_result = Result::StageSelect; }
}

// 影
void GoalUI::DrawTextWithShadow(const std::shared_ptr<KdTexture>& tex,
	const Math::Vector2& pos, float height, const Math::Color& col)const
{
	if (!tex) { return; }

	KdSpriteShader& sprite = KdShaderManager::Instance().m_spriteShader;

	const float ratio = (float)tex->GetWidth() / (float)std::max<UINT>(tex->GetHeight(), 1);
	const auto w = (int)(height * ratio);
	const auto h = (int)height;

	sprite.DrawTex(tex, (int)(pos.x + m_p.shadowOffset.x), (int)(pos.y + m_p.shadowOffset.y),
		w, h, nullptr, &m_p.shadowColor);

	sprite.DrawTex(tex, (int)pos.x, (int)pos.y, w, h, nullptr, &col);
}

void GoalUI::DrawSprite()
{
	KdSpriteShader& sprite = KdShaderManager::Instance().m_spriteShader;

	// 出現の進み具合。0で出始め、1で出きった状態
	float t = (m_p.appearFrames > 0.0f) ? (m_time / m_p.appearFrames) : 1.0f;
	t = std::clamp(t, 0.0f, 1.0f);
	// 最後をゆっくり止める。
	const float ease = 1.0f - (1.0f - t) * (1.0f - t);

	// ---- 暗幕 ----

	const Math::Color overlay = { 1.0f, 1.0f, 1.0f, m_p.overlayAlpha * ease };

	sprite.DrawTex(m_black, 0, 0,
		(int)KdDirect3D::Instance().GetBackBuffer()->GetWidth(),
		(int)KdDirect3D::Instance().GetBackBuffer()->GetHeight(), nullptr, &overlay);

	// ---- 板 ----
	const float scale = m_p.appearScale + (1.0f - m_p.appearScale) * ease;
	const Math::Color fade = { 1.0f, 1.0f, 1.0f, ease };
	// 角を歪ませないよう9つに分けて描く
	UIPanel::Draw(m_panel, m_p.panelPos.x, m_p.panelPos.y,
		m_p.panelSize.x * scale, m_p.panelSize.y * scale,
		m_p.panelMargin.x, m_p.panelMargin.y, fade);

	if (t < 1.0f) { return; }   // 板が出きるまで中身は出さない

	// ---- 見出し ----
	DrawTextWithShadow(m_clear, m_p.clearPos, m_p.clearHeight, kWhiteColor);

	// ---- メダル ----
	// 総数ぶん枠を並べ、取ったぶんを1枚ずつ遅らせて光らせる
	const float left = -(m_total - 1) * m_p.medalSpan * 0.5f;
	for (int i = 0; i < m_total; i++)
	{
		const float x = left + m_p.medalSpan * i;

		// 出てくるタイミング。取っていないものは最初から暗いまま置く
		const float appearAt = m_p.appearFrames + m_p.medalDelay * i;
		const bool taken = (i < m_taken) && (m_time >= appearAt);

		float size = m_p.medalSize;
		if (taken)
		{
			// 出た直後だけ少し大きくする
			const float since = (m_time - appearAt) / m_p.medalDelay;
			if (since < 1.0f) { size *= 1.0f + (1.0f - since) * 0.35f; }
		}

		const Math::Color col = taken ? kWhiteColor : m_p.medalEmpty;
		sprite.DrawTex(m_medal, (int)x, (int)m_p.medalY, (int)size, (int)size, nullptr, &col);
	}

	// ---- ボタン ----
	// カーソルが乗っている方だけ明るくする
	const bool hoverNext = IsHover(m_p.btnNextPos, m_p.btnSize);
	const bool hoverSel = IsHover(m_p.btnSelectPos, m_p.btnSize);

	const Math::Color plateHover = { 1.4f, 1.4f, 1.5f, 1.0f };   // 板は白く飛ばさず少しだけ持ち上げる

	sprite.DrawTex(m_btnPlate, (int)m_p.btnNextPos.x, (int)m_p.btnNextPos.y,
		(int)m_p.btnSize.x, (int)m_p.btnSize.y, nullptr, hoverNext ? &plateHover : &kWhiteColor);
	DrawTextWithShadow(m_btnNext, m_p.btnNextPos, m_p.btnTextHeight,
		hoverNext ? m_p.btnHover : kWhiteColor);

	sprite.DrawTex(m_btnPlate, (int)m_p.btnSelectPos.x, (int)m_p.btnSelectPos.y,
		(int)m_p.btnSize.x, (int)m_p.btnSize.y, nullptr, hoverSel ? &plateHover : &kWhiteColor);
	DrawTextWithShadow(m_btnSelect, m_p.btnSelectPos, m_p.btnTextHeight,
		hoverSel ? m_p.btnHover : kWhiteColor);
}

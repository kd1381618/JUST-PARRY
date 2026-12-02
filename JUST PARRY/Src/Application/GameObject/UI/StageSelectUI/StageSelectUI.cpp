#include "StageSelectUI.h"
#include"../../../Common/MousePos.h"
#include"../../../Common/GameData.h"
#include"../../../Common/GameSound.h"

void StageSelectUI::Init()
{
	// 調整値をJSONで上書きする。ファイルが無ければ既定値のまま動く
	ParamIO::Load(m_p, "StageSelectUI");

	m_black = KdAssets::Instance().m_textures.GetData("Asset/Textures/Black.png");

	m_title = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/SelectUI/Title.png");

	m_card = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/SelectUI/CardPanel.png");

	m_medal = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/GoalUI/MedalIcon.png");

	m_btnPlate = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/GoalUI/BtnPlate.png");

	m_cleared = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/SelectUI/Cleared.png");

	m_btnBack = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/SelectUI/BtnBack.png");

	for (int i = 0; i < kStageMax; i++)
	{
		const int stage = i + 1;

		m_stageText[i] = KdAssets::Instance().m_textures.GetData(std::format("Asset/Textures/UI/SelectUI/Stage{}.png",stage));

		m_medalTotal[i] = CountMedals(stage);
	}
}

// 配置データを読んで "Medal" の数を数える
int StageSelectUI::CountMedals(int stage)
{
	const std::string path = std::format("Asset/Data/Stage/Stage{}/ObjectData.json",stage);

	std::ifstream ifs(path);
	if (!ifs) { return 0; }

	nlohmann::json j;
	try { ifs >> j; }
	catch (const nlohmann::json::exception&) { return 0; }      // 壊れていても画面は出したいので0にする

	if (!j.contains("objects")) { return 0; }

	int count = 0;
	for (const auto& t : j["objects"])
	{
		if (t.value("type", std::string()) == "Medal") { count++; }
	}
	return count;
}

// マウスがその矩形の上にあるか。
bool StageSelectUI::IsHover(const Math::Vector2& center, const Math::Vector2& size)const
{
	const Math::Vector2 m = MousePos::Sprite();

	return fabsf(m.x - center.x) <= size.x * 0.5f
		&& fabsf(m.y - center.y) <= size.y * 0.5f;
}

// 並び全体を中央に寄せる。
Math::Vector2 StageSelectUI::CardPos(int index)const
{
	const float left = -(kStageMax - 1) * m_p.cardSpan * 0.5f;
	return { left + m_p.cardSpan * index, m_p.cardY };
}

void StageSelectUI::Update()
{
	if (!m_active) { return; }

	m_time += 1.0f;

	UpdateHover();
	UpdateClick();
}

// カーソルが乗っているものを探す。
int StageSelectUI::FindHovered()const
{
	for (int i = 0; i < kStageMax; i++)
	{
		if (IsHover(CardPos(i), m_p.cardSize)) { return i; }
	}

	if (IsHover(m_p.backPos, m_p.backSize)) { return kStageMax; }

	return -1;
}

// 別のものへ移った瞬間だけ鳴らす。
void StageSelectUI::UpdateHover()
{
	const int now = FindHovered();
	if (now == m_hovered) { return; }

	m_hovered = now;
	if (now < 0) { return; }   // 何も無い所へ外れた時は鳴らさない

	if (std::shared_ptr<KdSoundInstance> se =
		KdAudioManager::Instance().Play(GameSound::Button))
	{
		se->SetVolume(GameSound::VolButton);
	}
}

// クリックで決定する。
void StageSelectUI::UpdateClick()
{
	if (m_result != Result::None) { return; }   // もう決まっている
	if (m_time < m_p.appearFrames) { return; }  // 出きるまでは押させない
	if (!KdInputManager::Instance().IsPress("MouseL")) { return; }

	const int hit = FindHovered();
	if (hit < 0) { return; }

	if (hit == kStageMax)
	{
		m_result = Result::Back;
		return;
	}

	m_result = Result::Stage;
	m_stage = hit + 1;      // カードは0から、ステージ番号は1から
}

void StageSelectUI::DrawTextWithShadow(const std::shared_ptr<KdTexture>& tex,
	const Math::Vector2& pos, const Math::Vector2& size, const Math::Color& col,
	float alpha)const
{
	KdSpriteShader& sprite = KdShaderManager::Instance().m_spriteShader;

	Math::Color shadow = m_p.shadowColor;
	shadow.A(shadow.A() * alpha);

	Math::Color body = col;
	body.A(body.A() * alpha);

	sprite.DrawTex(tex, (int)(pos.x + m_p.shadowOffset.x), (int)(pos.y + m_p.shadowOffset.y),
		(int)size.x, (int)size.y, nullptr, &shadow);

	sprite.DrawTex(tex, (int)pos.x, (int)pos.y, (int)size.x, (int)size.y, nullptr, &body);
}

void StageSelectUI::DrawSprite()
{
	if (!m_active) { return; }

	KdSpriteShader& sprite = KdShaderManager::Instance().m_spriteShader;

	// 出現の進み具合。0で出始め、1で出きった状態
	float t = (m_p.appearFrames > 0.0f) ? (m_time / m_p.appearFrames) : 1.0f;
	t = std::clamp(t, 0.0f, 1.0f);
	// 最後をゆっくり止める。
	const float ease = 1.0f - (1.0f - t) * (1.0f - t);

	const float scale = m_p.appearScale + (1.0f - m_p.appearScale) * ease;

	// ---- 暗幕 ----
	const Math::Color overlay = { 1.0f, 1.0f, 1.0f, m_p.overlayAlpha * ease };
	sprite.DrawTex(m_black, 0, 0,
		(int)KdDirect3D::Instance().GetBackBuffer()->GetWidth(),
		(int)KdDirect3D::Instance().GetBackBuffer()->GetHeight(), nullptr, &overlay);

	// ---- 見出し ----
	const Math::Color fade = { 1.0f, 1.0f, 1.0f, ease };
	sprite.DrawTex(m_title, (int)m_p.titlePos.x, (int)m_p.titlePos.y,
		(int)(m_p.titleSize.x * scale), (int)(m_p.titleSize.y * scale), nullptr, &fade);

	// ---- カード ----
	for (int i = 0; i < kStageMax; i++)
	{
		DrawCard(i, scale, ease);
	}

	DrawBackButton(scale, ease);
}

// 色を指定して描くものは、濃さだけ出現の進み具合を掛ける
Math::Color StageSelectUI::Faded(Math::Color c, float ease)
{
	c.A(c.A() * ease);
	return c;
}

// カード1枚。中心を軸に、中身ごと拡大しながら出す
void StageSelectUI::DrawCard(int index, float scale, float ease)
{
	const int stage = index + 1;
	const Math::Vector2 pos = CardPos(index);
	const bool hover = IsHover(pos, m_p.cardSize);

	const Math::Color cardCol = Faded(hover ? m_p.cardHover : kWhiteColor, ease);
	// 角を歪ませないよう9つに分けて描く(UIPanel.h)。
	UIPanel::Draw(m_card, pos.x, pos.y,
		m_p.cardSize.x * scale, m_p.cardSize.y * scale,
		m_p.cardMargin.x, m_p.cardMargin.y, cardCol);

	// ステージ名
	DrawTextWithShadow(m_stageText[index], { pos.x, pos.y + m_p.stageTextY * scale },
		m_p.stageTextSize * scale, kWhiteColor, ease);

	DrawCardMedals(index, pos, scale, ease);

	// クリア済みの印
	if (GameData::Instance().IsCleared(stage))
	{
		DrawTextWithShadow(m_cleared, { pos.x, pos.y + m_p.clearY * scale },
			m_p.clearSize * scale, m_p.clearColor, ease);
	}
}

// メダル。総数ぶん枠を並べ、取ったぶんを明るく描く。
// 1枚も置いていないステージは何も出さない
void StageSelectUI::DrawCardMedals(int index, const Math::Vector2& pos, float scale, float ease)
{
	const int total = m_medalTotal[index];
	if (total <= 0) { return; }

	const int taken = GameData::Instance().GetMedal(index + 1);

	// 枚数が増えてもカードからはみ出さないように詰める。
	float span = m_p.medalSpan;
	float msize = m_p.medalSize;
	if (total > 1)
	{
		const float room = m_p.cardSize.x - 20.0f;               // 左右に余白を残す
		const float need = (total - 1) * span + msize;
		if (need > room)
		{
			span = (room - msize) / (total - 1);
			// 間隔より絵が大きいと隣と重なるので、絵の方も縮める
			if (span < msize) { msize = span * 0.9f; span = (room - msize) / (total - 1); }
		}
	}

	KdSpriteShader& sprite = KdShaderManager::Instance().m_spriteShader;
	const float left = -(total - 1) * span * 0.5f;
	for (int m = 0; m < total; m++)
	{
		const Math::Color col = Faded((m < taken) ? kWhiteColor : m_p.medalEmpty, ease);
		sprite.DrawTex(m_medal, (int)(pos.x + (left + span * m) * scale),
			(int)(pos.y + m_p.medalY * scale),
			(int)(msize * scale), (int)(msize * scale), nullptr, &col);
	}
}

// 戻るボタン。板と文字で、乗っている時だけ明るくする
void StageSelectUI::DrawBackButton(float scale, float ease)
{
	KdSpriteShader& sprite = KdShaderManager::Instance().m_spriteShader;

	const bool hoverBack = IsHover(m_p.backPos, m_p.backSize);
	const Math::Color plateHover = { 1.4f, 1.4f, 1.5f, 1.0f };

	const Math::Color backCol = Faded(hoverBack ? plateHover : kWhiteColor, ease);
	sprite.DrawTex(m_btnPlate, (int)m_p.backPos.x, (int)m_p.backPos.y,
		(int)(m_p.backSize.x * scale), (int)(m_p.backSize.y * scale), nullptr, &backCol);

	DrawTextWithShadow(m_btnBack, m_p.backPos, m_p.backTextSize * scale,
		hoverBack ? m_p.backHover : kWhiteColor, ease);
}

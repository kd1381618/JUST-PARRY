#include "KeyGuideUI.h"

void KeyGuideUI::Init()
{
	// 調整値をJSONで上書きする。ファイルが無ければ既定値のまま動く
	ParamIO::Load(m_p, "KeyGuideUI");

	m_icon[0] = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/Key/Row/Move.png");
	m_icon[1] = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/Key/Row/Jump.png");
	m_icon[2] = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/Key/Row/Parry.png");

	m_label[0] = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/Tutorial/MOVE.png");
	m_label[1] = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/Tutorial/JUMP.png");
	m_label[2] = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/Tutorial/PARRY.png");

	m_panel = KdAssets::Instance().m_textures.GetData("Asset/Textures/Black.png");
}

void KeyGuideUI::DrawSprite()
{
	KdSpriteShader& sprite = KdShaderManager::Instance().m_spriteShader;
	const Math::Color col = { 1.0f, 1.0f, 1.0f, m_p.alpha };

	// 一番広いものに合わせて板の幅を決める
	float labelW = 0.0f;
	for (const auto& label : m_label)
	{
		if (!label) { continue; }
		const float r = (float)label->GetWidth() / (float)std::max<UINT>(label->GetHeight(), 1);
		labelW = std::max(labelW, m_p.labelHeight * r);
	}

	// ---- 背景の板 ----
	// 中身の広がりから出す。行数や大きさを変えても合う
	{
		const float w = m_p.iconSize.x + m_p.labelGap + labelW + m_p.panelPad.x * 2.0f;
		const float h = m_p.lineSpan * (kRowNum - 1) + m_p.iconSize.y + m_p.panelPad.y * 2.0f;

		const float left = m_p.pos.x - m_p.iconSize.x * 0.5f - m_p.panelPad.x;
		const float cx = left + w * 0.5f;
		const float cy = m_p.pos.y - m_p.lineSpan * (kRowNum - 1) * 0.5f;

		sprite.DrawTex(m_panel, (int)cx, (int)cy, (int)w, (int)h, nullptr, &m_p.panelColor);
	}

	// 文字の左端。アイコンは全部同じ幅なので、どの行も同じ位置から始まる
	const float labelLeft = m_p.pos.x + m_p.iconSize.x * 0.5f + m_p.labelGap;

	for (int i = 0; i < kRowNum; i++)
	{
		const float y = m_p.pos.y - m_p.lineSpan * i;

		sprite.DrawTex(m_icon[i], (int)m_p.pos.x, (int)y,
			(int)m_p.iconSize.x, (int)m_p.iconSize.y, nullptr, &col);

		if (!m_label[i]) { continue; }

		// 幅は元絵の比率から出す。
		const float r = (float)m_label[i]->GetWidth() / (float)std::max<UINT>(m_label[i]->GetHeight(), 1);
		sprite.DrawTex(m_label[i], (int)labelLeft, (int)y,
			(int)(m_p.labelHeight * r), (int)m_p.labelHeight, nullptr, &col, { 0.0f, 0.5f });
	}
}

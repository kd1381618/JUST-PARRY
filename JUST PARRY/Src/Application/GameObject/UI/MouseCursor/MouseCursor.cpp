#include "MouseCursor.h"
#include"../../../Common/MousePos.h"
#include"../../../Scene/SceneManager.h"

void MouseCursor::Init()
{
	// 調整値をJSONで上書きする。ファイルが無ければ既定値のまま動く
	ParamIO::Load(m_p, "MouseCursor");

	m_tex = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/cursor.png");
}

void MouseCursor::DrawSprite()
{
	if (!m_tex) { return; }

	if (SceneManager::Instance().IsEditMode()) { return; }

	const Math::Vector2 pos = MousePos::Sprite();
	const auto s = (int)m_p.size;

	// DrawTexのpivotは左下が原点で上がプラス。
	// hotspotは絵と同じ左上原点なので、yだけ入れ替えて渡す
	const Math::Vector2 pivot = { m_p.hotspot.x, 1.0f - m_p.hotspot.y };

	KdSpriteShader& sprite = KdShaderManager::Instance().m_spriteShader;

	sprite.DrawTex(m_tex, (int)(pos.x + m_p.shadowOffset.x), (int)(pos.y + m_p.shadowOffset.y),
		s, s, nullptr, &m_p.shadowColor, pivot);

	sprite.DrawTex(m_tex, (int)pos.x, (int)pos.y, s, s, nullptr, &kWhiteColor, pivot);
}

#include "MedalUI.h"
#include"../../Camera/CameraBase.h"

void MedalUI::Init()
{
	// 調整値をJSONで上書きする。ファイルが無ければ既定値のまま動く
	ParamIO::Load(m_p, "MedalUI");

	m_medal = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/GoalUI/MedalIcon.png");
}

// index番目のスロットの中心。
Math::Vector2 MedalUI::SlotPos(int index)const
{
	return { m_p.hudPos.x + m_p.slotSpan * index, m_p.hudPos.y };
}

void MedalUI::OnTaken(const Math::Vector3& worldPos)
{
	// 前の1枚がまだ飛んでいたら、先に着かせる。
	if (m_flying) { Arrive(); }

	// 次に光らせるスロット。総数を超える呼び出しは無視する
	const int slot = m_lit;
	if (slot >= m_total) { return; }

	std::shared_ptr<CameraBase> spCamera = m_wpCamera.lock();
	if (!spCamera || !spCamera->GetCamera())
	{
		// カメラが無ければ飛ばせないので、その場で光らせる
		m_flyTarget = slot;
		m_flying = true;
		Arrive();
		return;
	}

	// 世界座標 → 画面座標。
	Math::Vector3 screen;
	spCamera->GetCamera()->ConvertWorldToScreenDetail(worldPos, screen);

	m_flyTarget = slot;
	m_flying = true;

	if (screen.z <= 0.0f)
	{
		// カメラの後ろで取った。飛ばさずに光らせる
		Arrive();
		return;
	}

	m_flyFrom = { screen.x, screen.y };
	m_flyTime = 0.0f;
}

// 飛んでいる1枚を飛び先に着かせて、スロットを光らせる
void MedalUI::Arrive()
{
	if (!m_flying) { return; }

	m_flying = false;

	// 光っている枚数は戻さない(同じスロットへ2回着いても減らさない)
	m_lit = std::max(m_lit, m_flyTarget + 1);

	m_popSlot = m_flyTarget;
	m_popTime = 0.0f;
}

void MedalUI::Update()
{
	// 光る演出の経過
	if (m_popTime >= 0.0f)
	{
		m_popTime += 1.0f;
		if (m_popTime > m_p.popFrames) { m_popTime = -1.0f; }
	}

	if (!m_flying) { return; }

	m_flyTime += 1.0f;
	if (m_flyTime >= m_p.flyFrames) { Arrive(); }
}

void MedalUI::DrawSprite()
{
	if (m_total <= 0 || !m_medal) { return; }

	KdSpriteShader& sprite = KdShaderManager::Instance().m_spriteShader;

	// ---- 左上のスロット ----
	for (int i = 0; i < m_total; i++)
	{
		const Math::Vector2 pos = SlotPos(i);
		const bool lit = (i < m_lit);

		float size = m_p.slotSize;

		// 着いた瞬間だけ大きくして、popFramesかけて元に戻す
		if (lit && i == m_popSlot && m_popTime >= 0.0f && m_p.popFrames > 0.0f)
		{
			const float t = m_popTime / m_p.popFrames;   // 0→1
			size *= 1.0f + (m_p.popScale - 1.0f) * (1.0f - t);
		}

		const Math::Color col = lit ? kWhiteColor : m_p.emptyColor;
		sprite.DrawTex(m_medal, (int)pos.x, (int)pos.y, (int)size, (int)size, nullptr, &col);
	}

	// ---- 飛んでいる1枚 ----
	if (!m_flying) { return; }
	
	float t = (m_p.flyFrames > 0.0f) ? (m_flyTime / m_p.flyFrames) : 1.0f;
	t = std::clamp(t, 0.0f, 1.0f);

	// 後半ほど速くする。
	const float ease = t * t * t;

	const Math::Vector2 to = SlotPos(m_flyTarget);
	const Math::Vector2 pos = m_flyFrom + (to - m_flyFrom) * ease;
	const float size = m_p.startSize + (m_p.slotSize - m_p.startSize) * ease;

	sprite.DrawTex(m_medal, (int)pos.x, (int)pos.y, (int)size, (int)size);
}

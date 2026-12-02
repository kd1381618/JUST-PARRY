#include "ClickEffect.h"
#include"../../../Common/MousePos.h"
#include"../../../Scene/SceneManager.h"
#include"../../../Common/GameSound.h"

void ClickEffect::Init()
{
	// 調整値をJSONで上書きする。ファイルが無ければ既定値のまま動く
	ParamIO::Load(m_p, "ClickEffect");

	m_tex = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/clickeffect.png");
}

void ClickEffect::Update()
{
	// 走っているものを進める
	for (One& e : m_list)
	{
		if (e.time >= 0.0f) { e.time += 1.0f; }
	}

	// 編集モードでは出さない
	if (SceneManager::Instance().IsEditMode()) { return; }
	if (!KdInputManager::Instance().IsPress("MouseL")) { return; }

	// 空きを探す。無ければ一番古いものを上書きする
	One* slot = nullptr;
	for (One& e : m_list)
	{
		if (e.time < 0.0f) { slot = &e; break; }
		if (!slot || e.time > slot->time) { slot = &e; }
	}
	if (!slot) { return; }

	slot->pos = MousePos::Sprite();
	slot->time = 0.0f;

	// 決定音
	if (std::shared_ptr<KdSoundInstance> se = KdAudioManager::Instance().Play(GameSound::Parry))
	{
		se->SetVolume(m_p.seVolume);
	}
}

void ClickEffect::DrawSprite()
{
	if (!m_tex) { return; }
	if (m_p.frameSpan <= 0.0f) { return; }

	KdSpriteShader& sprite = KdShaderManager::Instance().m_spriteShader;

	for (One& e : m_list)
	{
		if (e.time < 0.0f) { continue; }

		const auto frame = (int)(e.time / m_p.frameSpan);
		if (frame >= kFrames)
		{
			e.time = -1.0f;   // 最後まで出たので空きに戻す
			continue;
		}

		// 全体の進み具合。0で出た瞬間、1で消える直前
		const float t = e.time / (m_p.frameSpan * kFrames);

		// 進むほど少しだけ大きくする。
		const float scale = 1.0f + m_p.growth * t;

		// 後半だけ薄くする。
		float alpha = 1.0f;
		if (t > m_p.fadeStart && m_p.fadeStart < 1.0f)
		{
			alpha = 1.0f - (t - m_p.fadeStart) / (1.0f - m_p.fadeStart);
			alpha = std::clamp(alpha, 0.0f, 1.0f);
		}

		// 横一列のシートから、今のコマだけを切り出す
		const Math::Rectangle src = { frame * kCell, 0, kCell, kCell };
		const Math::Color col = { 1.0f, 1.0f, 1.0f, alpha };

		const auto s = (int)(m_p.size * scale);
		sprite.DrawTex(m_tex, (int)e.pos.x, (int)e.pos.y, s, s, &src, &col);
	}
}

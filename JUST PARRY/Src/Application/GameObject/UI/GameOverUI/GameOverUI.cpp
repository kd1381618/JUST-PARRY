#include "GameOverUI.h"
#include"../../../Common/GameSound.h"
#include"../../../Common/MousePos.h"

void GameOverUI::Init()
{
	// 調整値をJSONで上書きする。ファイルが無ければ既定値のまま動く
	ParamIO::Load(m_p, "GameOverUI");

	m_back = KdAssets::Instance().m_textures.GetData("Asset/Textures/Black.png");
	m_parryText = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/GameOverUI/ParryText.png");
	m_failedSlash = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/GameOverUI/FailedSlash_Sheet.png");
	m_failedShot = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/GameOverUI/FailedShot_Sheet.png");
	m_flash = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/GameOverUI/Flash.png");
	m_failedSink = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/GameOverUI/FailedSink_Sheet.png");
	m_waterBack = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/GameOverUI/WaterBack.png");
	m_waterDust = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/GameOverUI/WaterDust.png");
	m_waterBubble = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/GameOverUI/BubbleTile.png");


	m_btnPlate = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/GoalUI/BtnPlate.png");
	m_btnSelect = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/GoalUI/BtnSelect.png");
	m_btnRetry = KdAssets::Instance().m_textures.GetData("Asset/Textures/UI/GameOverUI/BtnRetry.png");

	m_result = Result::None;

	m_uvData.AddAnimation("failed", 0, 15);        // 今まで通り(斬られる/撃ち抜かれる)
	m_uvData.AddAnimation("sinkIn", 0, 8);       // 沈む: 導入 コマ0-8
	m_uvData.AddAnimation("sinkLoop", 8, 15);      // 沈む: ループ コマ8-15

	m_uvAnim.SetAnimation(m_uvData.GetAnimation(m_kind==FailedKind::Sink?"sinkIn":"failed"), false);
}

void GameOverUI::Update()
{
	m_time += 1.0f;
	m_waterT += 1.0f;

	// 斬られる演出が終わってからボタンを受け付ける。
	if (IsButtonReady() && m_result == Result::None
		&& KdInputManager::Instance().IsPress("MouseL"))
	{
		if (IsHover(m_p.btnRetryPos, m_p.btnSize)) { m_result = Result::Retry; }
		else if (IsHover(m_p.btnSelectPos, m_p.btnSize)) { m_result = Result::StageSelect; }
	}

	if (m_phase==Phase::Parry&&m_time > 30)
	{
		m_phase = Phase::Failed;
		m_time = 0;
	}
	if (m_phase == Phase::Failed&&m_time>60)
	{
		if (!m_flashFired)
		{
			m_flashFired = true;

			const char* se = nullptr;
			float vol = 1.0f;
			bool loop = false;

			switch (m_kind)
			{
			case FailedKind::Shot: break;
			case FailedKind::Sink:se = GameSound::Underwater ; vol = GameSound::VolUnderwater ; loop = true ; break;
			default:               m_flashAlpha = 1.0f; se = GameSound::Slash ; vol = GameSound::VolSlash ; break;
			}

			if (se)
			{
				m_se = KdAudioManager::Instance().Play(se, loop);
				if (m_se) { m_se->SetVolume(vol); }
			}
		}
		m_uvAnim.AdvanceTime(AnimSpeed());

		if (m_kind == FailedKind::Shot)
		{
			const int f = m_uvAnim.GetFrame();
			if (f != m_prevFrame)
			{
				m_prevFrame = f;
				if (f == 2 || f == 4|| f == 6)
				{
					m_flashAlpha = 1.0f;
					if (std::shared_ptr<KdSoundInstance> s = KdAudioManager::Instance().Play(GameSound::Gun))
					{
						s->SetVolume(GameSound::VolGun);
					}
				}
			}
		}
		if (m_uvAnim.IsAnimationEnd())
		{
			if (m_kind == FailedKind::Sink && !m_sinkLooping)
			{
				// 導入が終わったのでループへ乗り換える
				m_uvAnim.SetAnimation(m_uvData.GetAnimation("sinkLoop"), true );   // ループする?
				m_sinkLooping = true;
			}
			m_animDone = true;
		}

	}
	m_flashAlpha = std::max(m_flashAlpha - 0.08f, 0.0f);
}

void GameOverUI::DrawSprite()
{
	if (m_kind == FailedKind::Sink)
	{
		DrawWater();
	}
	else
	{
		KdShaderManager::Instance().m_spriteShader.DrawTex(m_back, 0, 0, &m_p.backRc, &m_p.backColor);
	}
	if (m_phase==Phase::Parry)
	{
		KdShaderManager::Instance().m_spriteShader.DrawTex(m_parryText, 0, 0, &m_p.parryTextRc,m_kind==FailedKind::Sink?&m_p.sinkParryColor:&kWhiteColor);
	}
	else
	{
		int f = m_uvAnim.GetFrame();          // 今のコマ(int)
		m_failedrc = { (f % 4) * 640, (f / 4) * 260, 640, 260 };
		KdShaderManager::Instance().m_spriteShader.DrawTex(FailedTex(), 0, 0, 640, 260, &m_failedrc);   // ← w,h指定の長い方
	}
	if (m_flashAlpha > 0)
	{
		m_p.flashColor = { 1,1,1,m_flashAlpha };
		KdShaderManager::Instance().m_spriteShader.DrawTex(m_flash, 0, 0, 1000, 1000, &m_p.flashRc, &m_p.flashColor);
	}
	// ---- ボタン ----
	// 斬られる演出が終わってから出す。
	if (IsButtonReady())
	{
		// カーソルが乗っている方だけ明るくする
		const bool hoverRetry = IsHover(m_p.btnRetryPos, m_p.btnSize);
		const bool hoverSel = IsHover(m_p.btnSelectPos, m_p.btnSize);

		const Math::Color plateHover = { 1.4f, 1.4f, 1.5f, 1.0f };

		KdShaderManager::Instance().m_spriteShader.DrawTex(m_btnPlate,
			(int)m_p.btnRetryPos.x, (int)m_p.btnRetryPos.y,
			(int)m_p.btnSize.x, (int)m_p.btnSize.y, nullptr,
			hoverRetry ? &plateHover : &kWhiteColor);
		DrawTextWithShadow(m_btnRetry, m_p.btnRetryPos, m_p.btnTextHeight,
			hoverRetry ? m_p.btnHover : kWhiteColor);

		KdShaderManager::Instance().m_spriteShader.DrawTex(m_btnPlate,
			(int)m_p.btnSelectPos.x, (int)m_p.btnSelectPos.y,
			(int)m_p.btnSize.x, (int)m_p.btnSize.y, nullptr,
			hoverSel ? &plateHover : &kWhiteColor);
		DrawTextWithShadow(m_btnSelect, m_p.btnSelectPos, m_p.btnTextHeight,
			hoverSel ? m_p.btnHover : kWhiteColor);
	}
}

// 高さだけ指定して描く。
void GameOverUI::DrawTextWithShadow(const std::shared_ptr<KdTexture>& tex,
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

bool GameOverUI::IsHover(const Math::Vector2& center, const Math::Vector2& size)const
{
	const Math::Vector2 m = MousePos::Sprite();

	return fabsf(m.x - center.x) <= size.x * 0.5f
		&& fabsf(m.y - center.y) <= size.y * 0.5f;
}

const std::shared_ptr<KdTexture>& GameOverUI::FailedTex()const
{
	switch (m_kind)
	{
	case FailedKind::Shot: return m_failedShot ;
	case FailedKind::Sink: return m_failedSink ;
	default:               return m_failedSlash ;
	}
}

float GameOverUI::AnimSpeed()const
{
	switch (m_kind)
	{
	case FailedKind::Shot: return m_p.shotAnimSpeed ;
	case FailedKind::Sink: return m_p.sinkAnimSpeed ;
	default:               return m_p.slashAnimSpeed ;
	}
}

void GameOverUI::DrawTiled(const std::shared_ptr<KdTexture>& tex, int size,
	float ox, float oy, const Math::Color& col)const
{
	if (!tex || size <= 0) { return; }

	const float sx = ox - floorf(ox / size) * size - size;
	const float sy = oy - floorf(oy / size) * size - size;

	for (float ty = sy; ty < 720.0f; ty += size)
	{
		for (float tx = sx; tx < 1280.0f; tx += size)
		{
			KdShaderManager::Instance().m_spriteShader.DrawTex(tex,
				(int)(tx + size * 0.5f) - 640,
				360 - (int)(ty + size * 0.5f),
				size, size, nullptr, &col);
		}
	}
}

void GameOverUI::DrawWater()const
{
	KdSpriteShader& sh = KdShaderManager::Instance().m_spriteShader;

	sh.DrawTex(m_waterBack, 0, 0, 1280, 720);

	DrawTiled(m_waterDust, m_p.dustTile, 0.0f, m_waterT * m_p.dustFlow, m_p.dustColor);
	DrawTiled(m_waterBubble, m_p.bubbleTile, 0.0f, -m_waterT*m_p.bubbleFlow , m_p.bubbleColor);
}

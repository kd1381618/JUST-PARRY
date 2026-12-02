#include "CountdownUI.h"
#include"../../Chara/Player/Player.h"
#include"../../../Common/GameSound.h"

void CountdownUI::Init()
{
	// 調整値をJSONで上書きする。ファイルが無ければ既定値のまま動く
	ParamIO::Load(m_p, "CountdownUI");

	static constexpr std::array<const char*, kStepNum> files =
	{
		"Asset/Textures/UI/Countdown/Count3.png",
		"Asset/Textures/UI/Countdown/Count2.png",
		"Asset/Textures/UI/Countdown/Count1.png",
		"Asset/Textures/UI/Countdown/Go.png",
	};

	for (int i = 0; i < kStepNum; i++)
	{
		m_tex[i] = KdAssets::Instance().m_textures.GetData(files[i]);
	}
}

void CountdownUI::Update()
{
	std::shared_ptr<Player> spPlayer = m_wpPlayer.lock();
	if (!spPlayer) { return; }

	const int left = spPlayer->GetWaitFrames();
	if (left <= 0)
	{
		m_shownStep = -1;   // 次の待機でまた最初から鳴らす
		return;
	}
	if (m_p.stepFrames <= 0) { return; }

	// 経過フレームを1つぶんの長さで割れば、何個目かが出る
	const int step = Passed(left) / m_p.stepFrames;
	if (step < 0 || step >= kStepNum) { return; }

	// 番号が変わった時だけ鳴らす
	if (step == m_shownStep) { return; }
	m_shownStep = step;

	// step は 0・1・2 が「3・2・1」、3 が「GO!」。
	const bool isGo = (step == kStepNum - 1);

	if (std::shared_ptr<KdSoundInstance> se =
		KdAudioManager::Instance().Play(isGo ? GameSound::CountGo : GameSound::Count321))
	{
		se->SetVolume(isGo ? m_p.goVolume : m_p.seVolume);
	}
}

void CountdownUI::DrawSprite()
{
	std::shared_ptr<Player> spPlayer = m_wpPlayer.lock();
	if (!spPlayer) { return; }

	const int left = spPlayer->GetWaitFrames();
	if (left <= 0) { return; }
	if (m_p.stepFrames <= 0) { return; }

	const int passed = Passed(left);

	// 経過を1つぶんの長さで割れば何個目か、余りがその中での経過になる
	const int step = passed / m_p.stepFrames;
	if (step < 0 || step >= kStepNum) { return; }
	if (!m_tex[step]) { return; }

	// この番号が出てからの進み具合。0で出た直後、1で次へ移る直前
	const int inStep = passed % m_p.stepFrames;
	float t = (float)inStep / (float)m_p.stepFrames;
	t = std::clamp(t, 0.0f, 1.0f);

	// 出た直後だけ大きく、すぐ等倍へ戻る
	const float scale = 1.0f + (m_p.popScale - 1.0f) * (1.0f - t) * (1.0f - t);

	// 後半だけ薄くする。
	float alpha = 1.0f;
	if (t > m_p.fadeStart && m_p.fadeStart < 1.0f)
	{
		alpha = 1.0f - (t - m_p.fadeStart) / (1.0f - m_p.fadeStart);
		alpha = std::clamp(alpha, 0.0f, 1.0f);
	}

	// 幅は元絵の比率から出す。
	const KdTexture& tex = *m_tex[step];
	const auto texH = (float)std::max<UINT>(tex.GetHeight(), 1);
	const float ratio = (float)tex.GetWidth() / texH;

	const float h = m_p.height * scale;
	const float w = h * ratio;

	KdSpriteShader& sprite = KdShaderManager::Instance().m_spriteShader;

	Math::Color shadow = m_p.shadowColor;
	shadow.A(shadow.A() * alpha);
	const Math::Color body = { 1.0f, 1.0f, 1.0f, alpha };

	sprite.DrawTex(m_tex[step], (int)(m_p.pos.x + m_p.shadowOffset.x),
		(int)(m_p.pos.y + m_p.shadowOffset.y), (int)w, (int)h, nullptr, &shadow);

	sprite.DrawTex(m_tex[step], (int)m_p.pos.x, (int)m_p.pos.y,
		(int)w, (int)h, nullptr, &body);
}

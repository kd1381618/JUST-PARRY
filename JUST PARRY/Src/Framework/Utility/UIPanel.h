#pragma once

// 枠のある板を大きさをかえてもゆがまないように描く
namespace UIPanel
{
	// col              … 色(フェードに使う)
	inline void Draw(const std::shared_ptr<KdTexture>& tex,
		float cx, float cy, float w, float h,
		float marginX, float marginY,
		const Math::Color& col = kWhiteColor)
	{
		if (!tex) { return; }

		KdSpriteShader& sprite = KdShaderManager::Instance().m_spriteShader;

		const float tw = (float)tex->GetWidth();
		const float th = (float)tex->GetHeight();
		if (tw < 1.0f || th < 1.0f) { return; }

		// 角が描く大きさに収まらない時は縮める。
		float mx = std::min({ marginX, tw * 0.5f, w * 0.5f });
		float my = std::min({ marginY, th * 0.5f, h * 0.5f });

		if (mx < 1.0f || my < 1.0f)
		{
			// 角を取れないほど小さい。普通に引き伸ばす
			sprite.DrawTex(tex, (int)cx, (int)cy, (int)w, (int)h, nullptr, &col);
			return;
		}

		// 切り出し元(左上原点・yは下向き)の区切り
		const float sx[4] = { 0.0f, mx, tw - mx, tw };
		const float sy[4] = { 0.0f, my, th - my, th };

		// 描き先の区切り。左上を0として考え、最後に中心へ寄せる
		const float dx[4] = { 0.0f, mx, w - mx, w };
		const float dy[4] = { 0.0f, my, h - my, h };

		const float left = cx - w * 0.5f;
		const float top = cy + h * 0.5f;      // スプライト座標はyが上向き

		for (int r = 0; r < 3; r++)
		{
			for (int c = 0; c < 3; c++)
			{
				const float dw = dx[c + 1] - dx[c];
				const float dh = dy[r + 1] - dy[r];
				if (dw < 0.5f || dh < 0.5f) { continue; }

				const Math::Rectangle src(
					(long)sx[c], (long)sy[r],
					(long)(sx[c + 1] - sx[c]), (long)(sy[r + 1] - sy[r]));

				// このマスの中心
				const float px = left + dx[c] + dw * 0.5f;
				const float py = top - dy[r] - dh * 0.5f;

				sprite.DrawTex(tex, (int)px, (int)py, (int)dw, (int)dh, &src, &col);
			}
		}
	}
}

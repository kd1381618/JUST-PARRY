#pragma once
#include"main.h"

// 枠のある板を、どんな大きさでも歪ませずに描く(9スライススケーリング)。
//
// 1枚の絵を引き伸ばすと、角の金具やリベットまで潰れる。
// 絵を9つに切り、角は原寸のまま、辺は片方向だけ、中だけ両方向に伸ばす。
//
//   +--+-----+--+   角     … 伸ばさない
//   +--+-----+--+   上下の辺 … 横だけ伸びる
//   |  |     |  |   左右の辺 … 縦だけ伸びる
//   +--+-----+--+   中      … 両方伸びる
//   +--+-----+--+
//
// Unityの9-slice、CSSのborder-imageと同じ仕組み。
// 窓の大きさを後から変えても角の見た目が変わらないので、
// ParamEditorで寸法を詰める今の作り方と相性がいい。
namespace UIPanel
{
	// tex              … 板の絵
	// cx, cy           … 中心(スプライト座標。中央原点・yは上向き)
	// w, h             … 描く大きさ
	// marginX, marginY … 角として扱う幅。絵の端からこの画素数ぶんが角になる。
	//                    角が正方形とは限らないので縦横を分けてある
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
		// 小さな窓に大きな角を置くと、辺の幅が負になって裏返る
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

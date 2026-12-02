#pragma once
#include"main.h"

// マウス座標の取り出し。
namespace MousePos
{
	// ウィンドウ内の座標(左上が原点・yは下向き)。
	// 3Dのピックはこの形で受け取る(GenerateRayInfoFromClientPos)
	inline POINT Client()
	{
		POINT mouse{};
		GetCursorPos(&mouse);   // 画面全体での位置

		ScreenToClient(Application::Instance().GetWindowHandle(), &mouse);

		return mouse;
	}

	// スプライトと同じ座標(画面中央が原点・yは上向き)。
	inline Math::Vector2 Sprite()
	{
		POINT mouse = Client();

		RECT client{};
		GetClientRect(Application::Instance().GetWindowHandle(), &client);

		const float w = (float)(client.right - client.left);
		const float h = (float)(client.bottom - client.top);
		if (w <= 0.0f || h <= 0.0f) { return Math::Vector2::Zero; }

		// 左上原点 → 中央原点
		float x = (float)mouse.x - w * 0.5f;
		float y = (float)mouse.y - h * 0.5f;

		// ウィンドウのyは下向き、スプライトのyは上向きなので反転する
		y *= -1.0f;

		return { x, y };
	}
}

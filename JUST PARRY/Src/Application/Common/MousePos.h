#pragma once
#include"../main.h"

// マウス座標の取り出し。
namespace MousePos
{
	// ウィンドウ内の座標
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

		const auto w = (float)(client.right - client.left);
		const auto h = (float)(client.bottom - client.top);
		if (w <= 0.0f || h <= 0.0f) { return Math::Vector2::Zero; }

		// 左上原点 → 中央原点
		float x = (float)mouse.x - w * 0.5f;
		float y = (float)mouse.y - h * 0.5f;

		// ウィンドウのyは下向き、スプライトのyは上向きなので反転する
		y *= -1.0f;

		return { x, y };
	}

	// 画面(クライアント領域)の中央。
	inline POINT Center()
	{
		HWND hwnd = Application::Instance().GetWindowHandle();

		RECT client{};
		GetClientRect(hwnd, &client);

		POINT p{};
		p.x = (client.right - client.left) / 2;
		p.y = (client.bottom - client.top) / 2;

		ClientToScreen(hwnd, &p);   // 窓の中の座標 → 画面座標
		return p;
	}

	// スプライト座標へカーソルを動かす。
	inline void SetSprite(const Math::Vector2& spritePos)
	{
		HWND hwnd = Application::Instance().GetWindowHandle();

		RECT client{};
		GetClientRect(hwnd, &client);

		const auto w = (float)(client.right - client.left);
		const auto h = (float)(client.bottom - client.top);
		if (w <= 0.0f || h <= 0.0f) { return; }

		POINT p{};
		p.x = (LONG)(spritePos.x + w * 0.5f);
		p.y = (LONG)(-spritePos.y + h * 0.5f);   // スプライトのyは上向き

		ClientToScreen(hwnd, &p);
		SetCursorPos(p.x, p.y);
	}
}

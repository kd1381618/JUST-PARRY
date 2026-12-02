#pragma once

// 開発中に使うデバッグ機能をまとめた ImGui ウィンドウ。
class DebugMenu :public KdGameObject
{
public:
	DebugMenu() {}
	~DebugMenu()override {}

	void Update()override;
	void DrawImGui()override;
};

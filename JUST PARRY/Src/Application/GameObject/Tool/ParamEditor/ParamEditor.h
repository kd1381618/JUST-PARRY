#pragma once

// 調整値(各クラスのParams)を触るウィンドウ。
//
// オブジェクトを回して仮想関数を呼ぶ。
// 保存されたら全個体にJSONを読み直させる
class ParamEditor : public KdGameObject
{
public:
	ParamEditor() = default;
	~ParamEditor()override = default;

	void Update()override;      // Tabで編集モードを切り替える
	void DrawImGui()override;
};

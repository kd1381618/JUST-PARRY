#include "DebugMenu.h"
#include "../../../Scene/SceneManager.h"

void DebugMenu::Update()
{
	if (KdInputManager::Instance().IsPress("Invincible"))
	{
		SceneManager& sm = SceneManager::Instance();
		sm.SetInvincible(!sm.IsInvincible());
	}
}

void DebugMenu::DrawImGui()
{
	// 編集モード中だけ出す。プレイ中に誤って押されないようにするため
	if (!SceneManager::Instance().IsEditMode()) { return; }

	ImGui::Begin("Debug Menu");

	// 当たり判定の表示。
	bool debugDraw = SceneManager::Instance().IsDebugDraw();
	if (ImGui::Checkbox("Collision Debug", &debugDraw))
	{
		SceneManager::Instance().SetDebugDraw(debugDraw);
	}

	// 無敵。キー(I)でも切り替わるので、ここは今の状態の表示も兼ねる
	bool invincible = SceneManager::Instance().IsInvincible();
	if (ImGui::Checkbox("Invincible (I)", &invincible))
	{
		SceneManager::Instance().SetInvincible(invincible);
	}
	ImGui::Separator();

	// ---- ステージ切り替え ----
	const int nowStage = SceneManager::Instance().GetStageNum();
	ImGui::Text("Stage %d", nowStage);

	ImGui::PushID("stage");
	for (int i = 1; i <= SceneManager::kStageMax; i++)
	{
		if (i > 1) { ImGui::SameLine(); }

		const std::string label = std::to_string(i);
		if (ImGui::Button(label.c_str()) && i != nowStage)
		{
			// 保存していない配置の編集は捨てられる
			SceneManager::Instance().SetStageNum(i);
			SceneManager::Instance().ReloadScene();
		}
	}
	ImGui::PopID();

	ImGui::End();
}

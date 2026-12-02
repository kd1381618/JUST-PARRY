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
	// 編集モード中だけ出す。
	if (!SceneManager::Instance().IsEditMode()) { return; }

	ImGui::SetNextWindowSize(ImVec2(140, 140), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowPos(ImVec2(0, 590), ImGuiCond_FirstUseEver);
	ImGui::Begin("Debug Menu");

	// 表示名。
	static const char* kDebugNames[] =
	{
		"Player", "Enemy", "Trap", "Weapon", "Gimmick"
	};

	// 当たり判定の表示。
	if (ImGui::TreeNode("Collision Debug"))
	{
		for (int i = 0; i < static_cast<int>(DebugDraw::Count); i++)
		{
			ImGui::Checkbox(kDebugNames[i],
				SceneManager::Instance().WorkDebugDraw(static_cast<DebugDraw>(i)));
		}
		ImGui::TreePop();
	}

	// 無敵。キー(I)でも切り替わるので、今の状態の表示も兼ねる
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

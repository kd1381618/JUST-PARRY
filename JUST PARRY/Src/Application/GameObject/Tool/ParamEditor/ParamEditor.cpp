#include "ParamEditor.h"
#include "../../../Scene/SceneManager.h"

// 編集モードの切り替え。
void ParamEditor::Update()
{
	if (KdInputManager::Instance().IsPress("Tab"))
	{
		SceneManager::Instance().ChangeEditMode();
	}
}

void ParamEditor::DrawImGui()
{
	if (!SceneManager::Instance().IsEditMode()) { return; }

	// 初回だけ。以降はユーザーが変えた大きさを覚える
	ImGui::SetNextWindowSize(ImVec2(360, 720), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowPos(ImVec2(920, 0),ImGuiCond_FirstUseEver);
	ImGui::Begin("Params");

	// 共通の一覧("EnemyBase"など)を2度出さないための記録を忘れさせる
	ParamIO::BeginFrame();

	std::unordered_set<std::string_view> shown;   // 出した名前。2体目以降を弾く
	bool saved = false;

	for (auto& obj : SceneManager::Instance().GetObjList())
	{
		const char* name = obj->GetParamName();
		if (!name) { continue; }                        // 調整値を持たないものは飛ばす
		if (!shown.insert(name).second) { continue; }   // 同じ種類の2体目以降

		if (obj->ShowParamGui()) { saved = true; }
	}

	// 保存された = JSONもキャッシュも新しくなった。
	// 全個体に読み直させて、表示していない個体にも反映する
	if (saved)
	{
		for (auto& obj : SceneManager::Instance().GetObjList())
		{
			obj->ReloadParams();
		}
	}

	ImGui::End();
}

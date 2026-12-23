#include "ObjectEditor.h"
#include"../../../Common/MousePos.h"
#include"../../Trap/Blade/Blade.h"
#include"../../../Scene/SceneManager.h"
#include"../../Camera/CameraBase.h"
#include"../../Chara/Enemy/Swordsman/Swordsman.h"
#include"../../Chara/Enemy/Ninja/Ninja.h"
#include"../../Chara/Enemy/Gunner/Gunner.h"
#include"../../Trap/Rocket/Rocket.h"
#include"../../Gimmick/Spawner/Spawner.h"
#include"../../Gimmick/Goal/Goal.h"
#include"../../Stage/Terrains/TerrainBlock/TerrainBlock.h"
#include"../../Gimmick/Checkpoint/Checkpoint.h"
#include"../../Gimmick/Medal/Medal.h"

void ObjectEditor::Init()
{
	m_pDebugWire = std::make_unique<DebugWireFrame>();

	//オブジェクト登録  // ↓m_wpTargetを使うためのキャプチャ
	m_factory["Blade"] = [this](const ObjectData& d) 
	{
	auto blade = std::make_shared<BladeTrap>();
	blade->SetPos(d.pos);
	blade->SetBaseRot(d.rot);
	blade->Init();
	blade->SetTarget(m_wpTarget.lock());
	return blade;
	};
	m_factory["Swordman"] = [this](const ObjectData& d)
	{
	auto swordman = std::make_shared<Swordsman>();
	swordman->SetPos(d.pos);
	swordman->SetBaseRot(d.rot);
	swordman->SetSpawnGroup(d.group);
	swordman->SetSpawnDelay(d.delay);
	swordman->Init();
	swordman->SetTarget(m_wpTarget.lock());
	return swordman;
	};
	m_factory["Ninja"] = [this](const ObjectData& d)
		{
			auto ninja = std::make_shared<Ninja>();
			ninja->SetPos(d.pos);
			ninja->SetBaseRot(d.rot);
			ninja->SetSpawnGroup(d.group);
			ninja->SetSpawnDelay(d.delay);
			ninja->Init();
			ninja->SetTarget(m_wpTarget.lock());
			return ninja;
		};
	m_factory["Gunner"] = [this](const ObjectData& d)
		{
			auto gunner = std::make_shared<Gunner>();
			gunner->SetPos(d.pos);
			gunner->SetBaseRot(d.rot);
			gunner->SetSpawnGroup(d.group);
			gunner->SetSpawnDelay(d.delay);
			gunner->Init();
			gunner->SetTarget(m_wpTarget.lock());
			return gunner;
		};
	m_factory["Spawner"] = [this](const ObjectData& d)
		{
			auto spawner = std::make_shared<Spawner>();
			spawner->SetPos(d.pos);
			spawner->SetSpawnGroup(d.group == 0 ? 1 : d.group);   // 0は「起こす相手なし」になるので1に寄せる
			spawner->SetBaseSize(d.size);
			spawner->Init();
			spawner->SetTarget(m_wpTarget.lock());
			return spawner;
		};
	m_factory["Rocket"] = [this](const ObjectData& d)
		{
			auto rocket = std::make_shared<RocketTrap>();
			rocket->SetPos(d.pos);
			rocket->SetBaseRot(d.rot);
			rocket->Init();
			rocket->SetTarget(m_wpTarget.lock());
			return rocket;
		};
	m_factory["Goal"] = [this](const ObjectData& d)
		{
			auto goal = std::make_shared<Goal>();
			goal->SetPos(d.pos);
			goal->Init();
			goal->SetTarget(m_wpTarget.lock());
			return goal;
		};
	// 地形ブロック。sizeは各軸の半分の大きさ(Spawnerと同じ意味)
	m_factory["Block"] = [](const ObjectData& d)
		{
			auto block = std::make_shared<TerrainBlock>();
			block->SetPos(d.pos);
			block->SetBaseRot(d.rot);
			block->SetBaseSize(d.size);
			block->Init();
			return block;
		};
	// チェックポイント。sizeは判定の箱の半分の大きさ
	m_factory["Checkpoint"] = [this](const ObjectData& d)
		{
			auto cp = std::make_shared<Checkpoint>();
			cp->SetPos(d.pos);
			cp->SetBaseSize(d.size);
			cp->Init();
			cp->SetTarget(m_wpTarget.lock());
			return cp;
		};
	// メダル。取らなくても進める収集物
	m_factory["Medal"] = [this](const ObjectData& d)
		{
			auto medal = std::make_shared<Medal>();
			medal->SetPos(d.pos);
			medal->Init();
			medal->SetTarget(m_wpTarget.lock());
			return medal;
		};
	//表のキーから一覧を作る
	for (const auto& [typeName, maker] : m_factory)
	{
		// タブごとの一覧に振り分ける
		if (IsTerrainType(typeName)) { m_terrainTypeNames.push_back(typeName.c_str()); }
		else { m_objTypeNames.push_back(typeName.c_str()); }
	}

	// 配置データを読む。
	if (!m_dataPath.empty())
	{
		LoadFromJson(m_dataPath);
		m_loaded = true;
	}
}

void ObjectEditor::Update()
{
	// パスを渡す前にInitを呼ばれた場合の保険
	if (m_loaded == false)
	{
		LoadFromJson(m_dataPath);
		m_loaded = true;
	}
	if (SceneManager::Instance().IsEditMode())
	{
		m_pDebugWire->AddDebugSphere(m_addPos, 0.3f,kRedColor);
	}
}

void ObjectEditor::DrawImGui()
{
	if (!SceneManager::Instance().IsEditMode())return;

	ImGui::SetNextWindowSize(ImVec2(320, 300), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowPos(ImVec2(0, 0), ImGuiCond_FirstUseEver);
	ImGui::Begin("Object Editor");
	// スライダーの幅を固定する。
	ImGui::PushItemWidth(180.0f);

	DrawEditTabs();
	DrawGizmo();
	HandleMousePick();
	DrawTeleport();
	DrawEditButtons();

	ImGui::End();
}

// 触る対象をタブで分ける。
void ObjectEditor::DrawEditTabs()
{
	if (!ImGui::BeginTabBar("EditTarget")) { return; }

	if (ImGui::BeginTabItem("Objects"))
	{
		if (m_editTerrain) { m_selected = -1; }   // 対象が変わるので選択を外す
		m_editTerrain = false;

		DrawSelectedFields();
		DrawAddRow(m_objTypeNames, m_addType);
		ImGui::EndTabItem();
	}
	if (ImGui::BeginTabItem("Terrain"))
	{
		if (!m_editTerrain) { m_selected = -1; }
		m_editTerrain = true;

		DrawSelectedFields();
		DrawAddRow(m_terrainTypeNames, m_addTypeTerrain);
		ImGui::EndTabItem();
	}
	ImGui::EndTabBar();
}

// CreateFromYawPitchRoll(Z→X→Y順)で作った行列から、同じ順のオイラー角(度)を取り出す。
// ImGuizmoのDecomposeMatrixToComponentsはX→Y→Z順なので、使うと向きが変わる
static Math::Vector3 ExtractRotDegrees(const Math::Matrix& m)
{
	const float s = std::clamp(-m._32, -1.0f, 1.0f);
	const float pitch = asinf(s);

	float yaw = 0.0f;
	float roll = 0.0f;
	if (fabsf(s) < 0.99999f)
	{
		yaw = atan2f(m._31, m._33);
		roll = atan2f(m._12, m._22);
	}
	else
	{
		// pitchが±90度。yawとrollが分離できないのでyawに寄せる
		yaw = atan2f(-m._13, m._11);
	}

	return { DirectX::XMConvertToDegrees(pitch),
			 DirectX::XMConvertToDegrees(yaw),
			 DirectX::XMConvertToDegrees(roll) };
}

// 選択中のものをギズモで動かす(m_gizmoModeで移動・回転・拡大を切り替える)
void ObjectEditor::DrawGizmo()
{
	if (m_selected < 0) { return; }

	// このフレームのギズモ開始& 描画範囲(画面全体)
	ImGuizmo::BeginFrame();
	ImGuizmo::SetOrthographic(false);
	ImGuizmo::SetRect(0, 0, ImGui::GetIO().DisplaySize.x, ImGui::GetIO().DisplaySize.y);

	auto spCam = m_wpCamera.lock();
	if (!spCam) { return; }

	// カメラからビュー行列・射影行列を取る
	Math::Matrix view = spCam->GetCamera()->GetCameraMatrix().Invert();
	Math::Matrix proj = spCam->GetCamera()->GetProjMatrix();

	ObjectData& d = m_objDatas[m_selected];
	const int editable = m_objs[m_selected]->GetEditParams();

	// 通常は移動。回転・拡大縮小のときは、その成分を行列に入れる
	Math::Matrix world = Math::Matrix::CreateTranslation(d.pos);
	ImGuizmo::OPERATION operation = ImGuizmo::TRANSLATE;
	ImGuizmo::MODE mode = ImGuizmo::WORLD;

	switch (m_gizmoMode)
	{
	case GizmoMode::Rotate:
		// ドラッグ中は作り直さない。
		if (!ImGuizmo::IsUsing())
		{
			m_gizmoWorld = Math::Matrix::CreateFromYawPitchRoll(ConvertToRadian(d.rot)) * world;
		}
		world = m_gizmoWorld;

		// 回せる軸の輪だけ出す。
		operation = (ImGuizmo::OPERATION)0;
		if (editable & KdGameObject::EditRotX) { operation = operation | ImGuizmo::ROTATE_X; }
		if (editable & KdGameObject::EditRotY) { operation = operation | ImGuizmo::ROTATE_Y; }
		if (editable & KdGameObject::EditRotZ) { operation = operation | ImGuizmo::ROTATE_Z; }
		mode = ImGuizmo::WORLD;
		break;

	case GizmoMode::Scale:
		world = Math::Matrix::CreateScale(d.size) * world;
		operation = ImGuizmo::SCALE;
		mode = ImGuizmo::LOCAL;
		break;

	default:
		break;
	}

	ImGuizmo::Manipulate(&view._11, &proj._11, operation, mode, &world._11);

	if (!ImGuizmo::IsUsing()) { return; }

	switch (m_gizmoMode)
	{
	case GizmoMode::Rotate:
		m_gizmoWorld = world;                 // 次のフレームへ持ち越す
		d.rot = ExtractRotDegrees(world);
		m_objs[m_selected]->SetBaseRot(d.rot);
		break;

	case GizmoMode::Scale:
	{
		// 行列から位置・回転・拡大を分解して取り出す(拡大だけ使う)
		float t[3], r[3], s[3];
		ImGuizmo::DecomposeMatrixToComponents(&world._11, t, r, s);
		d.size = { std::max(s[0], 0.1f), std::max(s[1], 0.1f), std::max(s[2], 0.1f) };

		m_objs[m_selected]->SetBaseSize(d.size);   // 基底のvirtual。大きさを持たない型では何も起きない
		break;
	}
	default:
		d.pos = world.Translation();          // 行列から位置を直接取り出す
		m_objs[m_selected]->SetPos(d.pos);
		break;
	}
}

// 左クリックで、配置物を選ぶ。何も無ければ地面の位置をm_addPosにする
void ObjectEditor::HandleMousePick()
{
	// 左クリックした瞬間 & ギズモ操作中でない & ImGuiパネル上でない
	if (!KdInputManager::Instance().IsPress("MouseL")) { return; }
	if (ImGuizmo::IsUsing() || ImGui::GetIO().WantCaptureMouse) { return; }

	// ここでreturnしてもImGui::End()は呼び出し元で必ず呼ばれる
	auto spCam = m_wpCamera.lock();
	if (!spCam) { return; }

	// マウス座標を取得。
	// 3Dのピックはウィンドウ内の座標(左上が原点)で受け取る
	POINT mouse = MousePos::Client();
	Math::Vector3 rayPos;
	Math::Vector3 rayDir;
	float range = 2000.0f;
	spCam->GetCamera()->GenerateRayInfoFromClientPos(mouse, rayPos, rayDir, range);

	float nearest = FLT_MAX;
	int hitIndex = PickObject(rayPos, rayDir, range, nearest);
	if (hitIndex >= 0)
	{
		m_selected = hitIndex;
		return;
	}
	PickGround(rayPos, rayDir, range, nearest);
}

// 開いているタブの配置物のうち、レイに一番近いもののインデックス(無ければ-1)
int ObjectEditor::PickObject(const Math::Vector3& rayPos, const Math::Vector3& rayDir, float range, float& nearest)
{
	KdCollider::RayInfo ray(KdCollider::TypeDebug, rayPos, rayDir, range);
	int hitIndex = -1;
	for (int i = 0; i < (int)m_objs.size(); i++)
	{
		// 開いているタブの対象だけを拾う。
		if (IsTerrainType(m_objDatas[i].type) != m_editTerrain) { continue; }

		Math::Vector3 hitPos;
		if (FindNearestHit(*m_objs[i], ray, rayPos, nearest, hitPos)) { hitIndex = i; }
	}
	return hitIndex;
}

// 地面のうち、レイに一番近い位置をm_addPosにする
void ObjectEditor::PickGround(const Math::Vector3& rayPos, const Math::Vector3& rayDir, float range, float& nearest)
{
	KdCollider::RayInfo groundray(KdCollider::TypeGround, rayPos, rayDir, range);
	for (auto& obj : SceneManager::Instance().GetObjList())
	{
		Math::Vector3 hitPos;
		if (FindNearestHit(*obj, groundray, rayPos, nearest, hitPos)) { m_addPos = hitPos; }
	}
}

// objにレイを当て、nearestより手前に当たったらnearestとhitPosを更新してtrueを返す
bool ObjectEditor::FindNearestHit(KdGameObject& obj, const KdCollider::RayInfo& ray,
	const Math::Vector3& rayPos, float& nearest, Math::Vector3& hitPos)
{
	std::list<KdCollider::CollisionResult> results;
	if (!obj.Intersects(ray, &results)) { return false; }

	bool updated = false;
	for (auto& r : results)
	{
		float dist = Math::Vector3::Distance(rayPos, r.m_hitPos); // 手前ほど小さい
		if (dist < nearest)
		{
			nearest = dist;
			hitPos = r.m_hitPos;
			updated = true;
		}
	}
	return updated;
}

// ---- テレポート ----
// 地面をクリックして決めた位置(m_addPos:赤い球)へプレイヤーを飛ばす。
// デバッグ用
void ObjectEditor::DrawTeleport()
{
	ImGui::Separator();
	ImGui::Text("Teleport To: %.1f, %.1f, %.1f", m_addPos.x, m_addPos.y, m_addPos.z);
	if (ImGui::Button("Teleport"))
	{
		if (auto spTarget = m_wpTarget.lock())
		{
			spTarget->SetPos(m_addPos);
		}
	}
	ImGui::Separator();
}

// Save / Copy / Delete
void ObjectEditor::DrawEditButtons()
{
	if (ImGui::Button("Save"))
	{
		SaveToJson(m_dataPath);
	}

	if (m_selected < 0) { return; }

	// 選択中のものを、同じ場所にそのまま複製する。
	if (ImGui::Button("Copy"))
	{
		ObjectData d = m_objDatas[m_selected];
		SpawnObject(d);
		m_selected = (int)m_objs.size() - 1;
	}

	if (ImGui::Button("Delete"))
	{
		m_objs[m_selected]->Destroy();
		m_objDatas.erase(m_objDatas.begin() + m_selected);
		m_objs.erase(m_objs.begin() + m_selected);
		m_selected = -1;
	}
}

void ObjectEditor::LoadFromJson(const std::string& path)
{
	nlohmann::json j;
	std::ifstream ifs(path);
	if (ifs)                       // ファイルが開けた時だけ
	{
		ifs >> j;                  // パース(失敗すると例外を投げる)
		for (auto& t : j["objects"])
		{
			std::string type = t["type"].get<std::string>();
			
			ObjectData d;
			d.type = type;
			d.pos = Math::Vector3(
			t["pos"][0].get<float>(),
			t["pos"][1].get<float>(),
			t["pos"][2].get<float>()
			);
			d.rot = Math::Vector3(
			t["rot"][0].get<float>(),
			t["rot"][1].get<float>(),
			t["rot"][2].get<float>()
			);
			// キーが無ければ既定値。古いJSONもそのまま読める(次のSaveで書き足される)
			d.group = t.value("group", 0);
			d.delay = t.value("delay", 0);
			if (t.contains("size"))
			{
				d.size = Math::Vector3(
					t["size"][0].get<float>(),
					t["size"][1].get<float>(),
					t["size"][2].get<float>()
				);
			}
			SpawnObject(d);
			
		}
	}
}

void ObjectEditor::SaveToJson(const std::string& path)
{
	nlohmann::json j;
	for (auto& d : m_objDatas)
	{
		nlohmann::json t;
		t["type"] = d.type;
		t["pos"] = { d.pos.x,d.pos.y,d.pos.z };
		t["rot"]= { d.rot.x,d.rot.y,d.rot.z };
		t["group"] = d.group;
		t["delay"] = d.delay;
		t["size"] = { d.size.x,d.size.y,d.size.z };
		j["objects"].push_back(t);
	}
	//インデント4で整形して上書き保存
	std::ofstream ofs(path);
	ofs << j.dump(4);
}

// 選択中のものの値を出す。
// 出す項目はタブで変える。
void ObjectEditor::DrawSelectedFields()
{
	if (m_selected < 0) { return; }

	ObjectData& d = m_objDatas[m_selected];
	std::shared_ptr<KdGameObject>& obj = m_objs[m_selected];

	const int editable = obj->GetEditParams();

	ImGui::Text("%s", d.type.c_str());

	ImGui::DragFloat3("pos", &d.pos.x);
	obj->SetPos(d.pos);

	DrawRotFields(d, *obj, editable);
	DrawSpawnFields(d);

	// 大きさを持つ型だけ。
	const bool hasSize = (editable & KdGameObject::EditSize) != 0;
	if (hasSize)
	{
		ImGui::DragFloat3("half size", &d.size.x, 0.1f, 0.1f, 50.0f);
		obj->SetBaseSize(d.size);
	}

	DrawGizmoTabs(editable);
}

// 回転。3軸そろっている型はまとめて、1軸だけの型はその軸だけ出す
void ObjectEditor::DrawRotFields(ObjectData& d, KdGameObject& obj, int editable)
{
	if ((editable & KdGameObject::EditRot) == 0) { return; }

	if ((editable & KdGameObject::EditRot) == KdGameObject::EditRot)
	{
		ImGui::DragFloat3("rot", &d.rot.x);          // 3軸そろっていればまとめて
	}
	else
	{
		if (editable & KdGameObject::EditRotX) { ImGui::DragFloat("rot X", &d.rot.x); }
		if (editable & KdGameObject::EditRotY) { ImGui::DragFloat("rot Y", &d.rot.y); }
		if (editable & KdGameObject::EditRotZ) { ImGui::DragFloat("rot Z", &d.rot.z); }
	}

	obj.SetBaseRot(d.rot);
}

// スポーン制御。敵とスポナーだけが使う。
void ObjectEditor::DrawSpawnFields(ObjectData& d)
{
	if (m_editTerrain) { return; }   // 地形タブでは出さない

	ImGui::DragInt("group", &d.group, 0.1f, 0, 16);
	ImGui::DragInt("delay(F)", &d.delay, 1.0f, 0, 600);
}

// ギズモの切り替え。
void ObjectEditor::DrawGizmoTabs(int editable)
{
	const bool hasRot = (editable & KdGameObject::EditRot) != 0;
	const bool hasSize = (editable & KdGameObject::EditSize) != 0;

	if (ImGui::BeginTabBar("GizmoMode"))
	{
		if (ImGui::BeginTabItem("Move"))
		{
			m_gizmoMode = GizmoMode::Move;
			ImGui::EndTabItem();
		}
		// 回転・大きさを持たない型ではタブ自体を出さない
		if (hasRot && ImGui::BeginTabItem("Rotate"))
		{
			m_gizmoMode = GizmoMode::Rotate;
			ImGui::EndTabItem();
		}
		if (hasSize && ImGui::BeginTabItem("Scale"))
		{
			m_gizmoMode = GizmoMode::Scale;
			ImGui::EndTabItem();
		}
		ImGui::EndTabBar();
	}

	// タブが消えた時に取り残されないように
	if (!hasRot && m_gizmoMode == GizmoMode::Rotate) { m_gizmoMode = GizmoMode::Move; }
	if (!hasSize && m_gizmoMode == GizmoMode::Scale) { m_gizmoMode = GizmoMode::Move; }
}

// 種類を選んで、赤い球の位置に置く
void ObjectEditor::DrawAddRow(const std::vector<const char*>& names, int& index)
{
	if (names.empty()) { return; }
	if (index >= (int)names.size()) { index = 0; }

	ImGui::Separator();
	ImGui::Combo("Type", &index, names.data(), (int)names.size());

	if (!ImGui::Button("Add")) { return; }

	ObjectData d;
	d.type = names[index];
	d.pos = m_addPos;
	d.rot = { 0,0,0 };
	// ブロックは床として使うことが多いので、既存ステージの足場に合わせる。
	if (d.type == "Block") { d.size = { 5.0f, 0.5f, 5.0f }; }
	// チェックポイントは通路の幅いっぱい
	if (d.type == "Checkpoint") { d.size = { 5.0f, 3.0f, 1.0f }; }

	SpawnObject(d);
	m_selected = (int)m_objs.size() - 1;
}

int ObjectEditor::GetMedalTotal()const
{
	int count = 0;
	for (const ObjectData& d : m_objDatas)
	{
		if (d.type == "Medal") { count++; }
	}
	return count;
}

void ObjectEditor::Reset()
{
	// 今の配置データを退避してから実体を消す
	std::vector<ObjectData> datas = m_objDatas;

	for (auto& obj : m_objs)
	{
		if (obj) { obj->Destroy(); }   // PreUpdateでシーンから除去される
	}
	m_objs.clear();
	m_objDatas.clear();
	m_selected = -1;

	// 退避したデータから作り直す=敵は眠り状態から、罠も初期状態で再配置される
	for (auto& d : datas)
	{
		SpawnObject(d);
	}
}

void ObjectEditor::SpawnObject(const ObjectData& d)
{
	auto it = m_factory.find(d.type);
	if (it == m_factory.end())return;//未知のtypeは無視

	//表からd.typeに対応する生成関数を取り出して実行する
	auto obj = it->second(d);
	//全種類共通の処理
	m_objDatas.push_back(d);
	m_objs.push_back(obj);
	SceneManager::Instance().AddObject(obj);
}

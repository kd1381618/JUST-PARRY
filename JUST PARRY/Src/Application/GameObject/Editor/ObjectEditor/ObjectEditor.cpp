#include "ObjectEditor.h"
#include"../../Trap/Blade/Blade.h"
#include"../../../Scene/SceneManager.h"
#include"../../Camera/CameraBase.h"
#include"../../Chara/Enemy/Swordsman/Swordsman.h"
#include"../../Chara/Enemy/Ninja/Ninja.h"
#include"../../Trap/Crystal/Crystal.h"
#include"../../Spawner/Spawner.h"
#include"../../Goal/Goal.h"

void ObjectEditor::Init()
{
	m_pDebugWire = std::make_unique<KdDebugWireFrame>();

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
	m_factory["Crystal"] = [this](const ObjectData& d)
		{
			auto crystal = std::make_shared<CrystalTrap>();
			crystal->SetPos(d.pos);
			crystal->SetBaseRot(d.rot);
			crystal->Init();
			crystal->SetTarget(m_wpTarget.lock());
			return crystal;
		};
	m_factory["Goal"] = [this](const ObjectData& d)
		{
			auto goal = std::make_shared<Goal>();
			goal->SetPos(d.pos);
			goal->Init();
			goal->SetTarget(m_wpTarget.lock());
			return goal;
		};
	//表のキーから一覧を作る
	for (const auto& it : m_factory)
	{
		m_typeNames.push_back(it.first.c_str());
	}
}

void ObjectEditor::Update()
{
	if (m_loaded == false)
	{
		LoadFromJson(m_dataPath);
		m_loaded = true;
	}
	if (KdInputManager::Instance().IsPress("Tab"))
	{
		SceneManager::Instance().ChangeEditMode();
	}
	if (SceneManager::Instance().IsEditMode())
	{
		m_pDebugWire->AddDebugSphere(m_addPos, 0.3,kRedColor);
	}
}

void ObjectEditor::DrawImGui()
{
	if (!SceneManager::Instance().IsEditMode())return;
	ImGui::Begin("Object Editor");

	if (m_selected >= 0)
	{
		ObjectData& d = m_objDatas[m_selected];
		std::shared_ptr<KdGameObject>& obj = m_objs[m_selected];

		const int editable = obj->GetEditParams();

		ImGui::DragFloat3("pos", &d.pos.x);
		obj->SetPos(d.pos);

		if (editable & KdGameObject::EditRot)
		{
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
			obj->SetBaseRot(d.rot);
		}

		// ---- スポーン制御 ----
		// 反映するには保存して起動し直す
		ImGui::DragInt("group", &d.group, 0.1f, 0, 16);
		ImGui::DragInt("delay(F)", &d.delay, 1.0f, 0, 600);

		// 大きさを持つ型だけ。眠り状態と無関係なので、その場で実体に反映してよい(箱が即変わる)
		if (editable & KdGameObject::EditSize)
		{
			ImGui::DragFloat3("size", &d.size.x, 0.1f, 0.1f, 50.0f);
			ImGui::Checkbox("Scale Gizmo", &m_gizmoScale);   // ギズモを拡大縮小に切り替える
			obj->SetBaseSize(d.size);
		}
		else
		{
			m_gizmoScale = false;   // 大きさを持たない型を選んだら移動ギズモに戻す
		}
	}
	if (m_selected >= 0)
	{
		// このフレームのギズモ開始& 描画範囲(画面全体)
		ImGuizmo::BeginFrame();
		ImGuizmo::SetOrthographic(false);
		ImGuizmo::SetRect(0, 0, ImGui::GetIO().DisplaySize.x, ImGui::GetIO().DisplaySize.y);

		auto spCam = m_wpCamera.lock();
		if (spCam)
		{
			// カメラからビュー行列・射影行列を取る
			Math::Matrix view = spCam->GetCamera()->GetCameraMatrix().Invert();
			Math::Matrix proj = spCam->GetCamera()->GetProjMatrix();

			ObjectData& d = m_objDatas[m_selected];

			// 拡大縮小のときは大きさを行列に入れる
			Math::Matrix world = m_gizmoScale
				? Math::Matrix::CreateScale(d.size) * Math::Matrix::CreateTranslation(d.pos)
				: Math::Matrix::CreateTranslation(d.pos);

			ImGuizmo::Manipulate(&view._11, &proj._11,
				m_gizmoScale ? ImGuizmo::SCALE : ImGuizmo::TRANSLATE,
				m_gizmoScale ? ImGuizmo::LOCAL : ImGuizmo::WORLD,
				&world._11);

			if (ImGuizmo::IsUsing())
			{
				if (m_gizmoScale)
				{
					// 行列から位置・回転・拡大を分解して取り出す(拡大だけ使う)
					float t[3], r[3], s[3];
					ImGuizmo::DecomposeMatrixToComponents(&world._11, t, r, s);
					d.size = { std::max(s[0], 0.1f), std::max(s[1], 0.1f), std::max(s[2], 0.1f) };

					m_objs[m_selected]->SetBaseSize(d.size);   // 基底のvirtual。大きさを持たない型では何も起きない
				}
				else
				{
					d.pos = world.Translation();          // 行列から位置を直接取り出す
					m_objs[m_selected]->SetPos(d.pos);    // 位置だけ反映(回転はスライダー)
				}
			}
		}

	}
	// 編集モード & 左クリックした瞬間 & ギズモ操作中でない & ImGuiパネル上でない
	if (SceneManager::Instance().IsEditMode()
		&& KdInputManager::Instance().IsPress("MouseL")
		&& !ImGuizmo::IsUsing()
		&& !ImGui::GetIO().WantCaptureMouse)
	{
		//マウス座標を取得
		POINT mouse;
		GetCursorPos(&mouse);
		ScreenToClient(GetActiveWindow(), &mouse);
		Math::Vector3 rayPos;
		Math::Vector3 rayDir;
		float range = 2000.0f;
		auto spCam = m_wpCamera.lock();
		if (!spCam) { return; }
		spCam->GetCamera()->GenerateRayInfoFromClientPos(mouse, rayPos, rayDir, range);

		KdCollider::RayInfo ray(KdCollider::TypeDebug, rayPos, rayDir, range);
		int   hitIndex = -1;
		float nearest = FLT_MAX;
		for (int i = 0; i < (int)m_objs.size(); i++)
		{
			std::list<KdCollider::CollisionResult> results;
			if (m_objs[i]->Intersects(ray, &results))
			{
				for (auto& r : results)
				{
					float dist = Math::Vector3::Distance(rayPos, r.m_hitPos); // 手前ほど小さい
					if (dist < nearest) { nearest = dist; hitIndex = i; }
				}
			}
		}
		if (hitIndex >= 0) { m_selected = hitIndex; }
		else
		{
			KdCollider::RayInfo groundray(KdCollider::TypeGround, rayPos, rayDir, range);
			for (auto &obj:SceneManager::Instance().GetObjList())
			{
				std::list<KdCollider::CollisionResult> results;
				if (obj->Intersects(groundray, &results))
				{
					for (auto& r : results)
					{
						float dist = Math::Vector3::Distance(rayPos, r.m_hitPos); 
						if (dist < nearest) { nearest = dist;m_addPos=r.m_hitPos ; }
					}
				}
			}
		}
	}
	// ---- テレポート ----
	// 地面をクリックして決めた位置(m_addPos:赤い球)へプレイヤーを飛ばす。
	// デバッグ用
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

	if (ImGui::Button("Save"))
	{
		SaveToJson(m_dataPath);
	}

	ImGui::Combo("Object", &m_addType, m_typeNames.data(),(int)m_typeNames.size());

	if (ImGui::Button("Add"))
	{
		ObjectData d;
		d.type = m_typeNames[m_addType];
		d.pos =	m_addPos;
		d.rot = { 0,0,0 };
		SpawnObject(d);
		m_selected = (int)m_objs.size() - 1;
	}

	if (m_selected>=0&&ImGui::Button("Delete"))
	{

		m_objs[m_selected]->Destroy(); 
		m_objDatas.erase(m_objDatas.begin() + m_selected);
		m_objs.erase(m_objs.begin() + m_selected);
		m_selected = -1;
	}
	ImGui::End();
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

void ObjectEditor::Reset()
{
	// 今の配置データを退避してから実体を消す(SpawnObjectがm_objDatasを積み直すのでコピーを持つ)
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

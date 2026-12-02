#pragma once

class BladeTrap;
class CameraBase;

struct ObjectData {
	std::string type;
	Math::Vector3 pos;
	Math::Vector3 rot;

	// ---- スポーン制御(敵とSpawnerが使う) ----
	int   group = 0;        // 敵:0=最初から出現/1以上=このgroupのSpawnerで起きる  Spawner:起こすgroup
	int   delay = 0;        // 敵:起こされてから現れるまでのフレーム数(ズラして湧かせる)
	Math::Vector3 size = { 4.0f, 4.0f, 4.0f };  // Spawner:発動範囲(各軸の半分の大きさ)
};
//type名->実体を生成する関数の型
using ObjectFactory= std::function < std::shared_ptr<KdGameObject>(const ObjectData&)>;
class ObjectEditor:public KdGameObject
{
public:
	
	void Init()override;
	void Update()override;
	void DrawImGui()override;

	void SetTarget(const std::shared_ptr<KdGameObject>& t) { m_wpTarget = t; }
	void SetCamera(const std::shared_ptr<CameraBase>& c) { m_wpCamera = c; }

	// 読み書きする配置データ。ステージごとに分かれるので外から渡す。
	void SetDataPath(std::string_view path) { m_dataPath = path; }

	// 配置物(敵・罠・スポナー)をすべて初期状態に戻す。
	void Reset();

	// ステージに置いてあるメダルの枚数。
	// 取ると実体は消えるので、配置データの方を数える
	int GetMedalTotal()const;

private:

	void LoadFromJson(const std::string& path);
	void SaveToJson(const std::string& path);
	void SpawnObject(const ObjectData& d);

	// 選択中のものの値を出す。開いているタブによって出す項目が変わる
	void DrawSelectedFields();

	// ---- DrawSelectedFields の中身 ----
	// 項目の種類ごとに分けてある。editable は、その型が何をいじらせるかのフラグ
	void DrawRotFields(ObjectData& d, KdGameObject& obj, int editable);
	void DrawSpawnFields(ObjectData& d);   // group と delay
	void DrawGizmoTabs(int editable);      // Move / Rotate / Scale の切り替え
	// 種類を選んで置く行。タブごとに一覧とインデックスが違う
	void DrawAddRow(const std::vector<const char*>& names, int& index);

	// DrawImGuiの中身を役割ごとに分けたもの
	void DrawEditTabs();
	void DrawGizmo();
	void HandleMousePick();
	int  PickObject(const Math::Vector3& rayPos, const Math::Vector3& rayDir, float range, float& nearest);
	void PickGround(const Math::Vector3& rayPos, const Math::Vector3& rayDir, float range, float& nearest);
	bool FindNearestHit(KdGameObject& obj, const KdCollider::RayInfo& ray,
		const Math::Vector3& rayPos, float& nearest, Math::Vector3& hitPos);
	void DrawTeleport();
	void DrawEditButtons();

	// その型を今のタブで触れるか。タブの切り替えとピックの絞り込みで使う
	bool IsTerrainType(std::string_view type)const { return type == "Block"; }

	std::weak_ptr<KdGameObject> m_wpTarget;
	std::weak_ptr<CameraBase> m_wpCamera;

	std::string m_dataPath;   // 配置データのパス(既定値なし:渡し忘れたらその場で分かる)

	//同じインデックスが対応する
	std::vector<ObjectData> m_objDatas;//編集する元データ
	std::vector<std::shared_ptr<KdGameObject>> m_objs;//対応する実体（編集を反映する先）

	std::map<std::string, ObjectFactory> m_factory;//type名->生成関数の登録表。追加はInit
	// タブごとのAdd一覧。地形と配置物で混ざらないように分けてある
	std::vector<const char*>m_objTypeNames;      // 敵・罠・スポナー・ゴール
	std::vector<const char*>m_terrainTypeNames;  // Block

	Math::Vector3 m_addPos = { 0,0,0 };//地面クリックで決まる、Addされたときに出現する場所
	int m_selected = -1;//ImGuiで選択中のインデックス
	bool m_loaded = false;
	int m_addType = 0;//m_objTypeNamesのインデックス（addされる種類）
	int m_addTypeTerrain = 0;//m_terrainTypeNamesのインデックス
	// 地形タブを開いているか。
	bool m_editTerrain = false;
	// ギズモで何を操作するか。タブで切り替える
	enum class GizmoMode { Move, Rotate, Scale };
	GizmoMode m_gizmoMode = GizmoMode::Move;

	// 回転ドラッグの間だけ持ち越す行列。毎フレーム作り直すと二重に回る
	Math::Matrix m_gizmoWorld;
};

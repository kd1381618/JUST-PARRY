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
	void SetDataPath(const std::string& path) { m_dataPath = path; }

	// 配置物(敵・罠・スポナー)をすべて初期状態に戻す。
	void Reset();

private:

	void LoadFromJson(const std::string& path);
	void SaveToJson(const std::string& path);
	void SpawnObject(const ObjectData& d);

	std::weak_ptr<KdGameObject> m_wpTarget;
	std::weak_ptr<CameraBase> m_wpCamera;

	std::string m_dataPath;   // 配置データのパス(既定値なし:渡し忘れたらその場で分かる)

	//同じインデックスが対応する
	std::vector<ObjectData> m_objDatas;//編集する元データ
	std::vector<std::shared_ptr<KdGameObject>> m_objs;//対応する実体（編集を反映する先）

	std::map<std::string, ObjectFactory> m_factory;//type名->生成関数の登録表。追加はInit
	std::vector<const char*>m_typeNames;//Comboに渡す一覧、m_factoryのキーから作る

	Math::Vector3 m_addPos = { 0,0,0 };//地面クリックで決まる、Addされたときに出現する場所
	int m_selected = -1;//ImGuiで選択中のインデックス
	bool m_loaded = false;
	int m_addType = 0;//m_typeNamesのインデックス（addされる種類）
	bool m_gizmoScale = false;//trueならギズモが拡大縮小になる(Spawnerの範囲を変えるとき)
};

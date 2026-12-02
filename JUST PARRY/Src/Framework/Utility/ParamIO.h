#pragma once

#include "tinygltf/json.hpp"

// 調整値(各クラスの Params)を JSON から読む / JSON へ書く / ImGuiで触る。
//
// Params 側は Each にフィールドを1回だけ並べる。
//   f("moveSpeed", moveSpeed);
// この f に Loader / Saver / GuiDrawer のどれかが渡ってくる。
namespace ParamIO
{
	inline std::string PathOf(const std::string& name)
	{
		return "Asset/Data/Params/" + name + ".json";
	}

	// --- 1フレームにもう出した名前 ---
	inline std::unordered_set<std::string_view>& ShownNames()
	{
		static std::unordered_set<std::string_view> s;
		return s;
	}

	// 毎フレーム、一覧を出し始める前に呼ぶ
	inline void BeginFrame() { ShownNames().clear(); }

	// --- 読み込み ---
	// JSONの値を Params に入れる。キーが無ければ何もしない = 既定値が残る
	struct Loader
	{
		const nlohmann::json& j; // 読み込み元

		// operator() は関数呼び出し演算子。loader(k, v) と書くとこれが呼ばれる。
		//第2引数の型からコンパイラが選ぶ
		//オーバーロード。
		void operator()(const char* k, float& v)const
		{
			if (j.contains(k)) { v = j[k].get<float>(); }
		}
		void operator()(const char* k, int& v)const
		{
			if (j.contains(k)) { v = j[k].get<int>(); }
		}
		void operator()(const char* k, bool& v)const
		{
			if (j.contains(k)) { v = j[k].get<bool>(); }
		}
		void operator()(const char* k, Math::Vector2& v)const
		{
			if (!j.contains(k)) { return; }
			v = Math::Vector2(j[k][0].get<float>(), j[k][1].get<float>());
		}
		void operator()(const char* k, Math::Vector3& v)const
		{
			if (!j.contains(k)) { return; }
			v = Math::Vector3(j[k][0].get<float>(), j[k][1].get<float>(), j[k][2].get<float>());
		}
		void operator()(const char* k, Math::Color& v)const
		{
			if (!j.contains(k)) { return; }
			v = Math::Color(j[k][0].get<float>(), j[k][1].get<float>(),
							j[k][2].get<float>(), j[k][3].get<float>());
		}
		void operator()(const char* k, Math::Rectangle& v)const
		{
			if (!j.contains(k)) { return; }
			v = Math::Rectangle(j[k][0].get<long>(), j[k][1].get<long>(),
								j[k][2].get<long>(), j[k][3].get<long>());
		}
	};

	// --- 書き込み ---
	// Params の値を JSON に入れる
	struct Saver
	{
		nlohmann::json& j; // 書き込み先

		void operator()(const char* k, float v)const { j[k] = v; }// 値渡し。Loaderは参照なので書き換わる
		void operator()(const char* k, int v)const { j[k] = v; }
		void operator()(const char* k, bool v)const { j[k] = v; }
		void operator()(const char* k, const Math::Vector2& v)const { j[k] = { v.x, v.y }; }
		void operator()(const char* k, const Math::Vector3& v)const { j[k] = { v.x, v.y, v.z }; }
		void operator()(const char* k, const Math::Color& v)const { j[k] = { v.x, v.y, v.z, v.w }; }
		void operator()(const char* k, const Math::Rectangle& v)const
		{
			j[k] = { v.x, v.y, v.width, v.height };
		}
	};

	// --- ImGui ---
	// Params の値を ImGui に出す。動かすと Params が直接変わる
	struct GuiDrawer
	{
		// 値の桁に合わせて、動かす刻みと表示桁数を決める。
		static void DragSetting(float mag, float& speed, const char*& format)
		{
			const float a = fabsf(mag);
			if (a < 1e-6f) { speed = 0.001f;  format = "%.4f"; }   // 0。どちらにも伸ばせる中間
			else if (a < 0.01f) { speed = 0.0001f; format = "%.5f"; }
			else if (a < 1.0f) { speed = 0.001f;  format = "%.4f"; }
			else { speed = 0.01f;   format = "%.3f"; }
		}

		void operator()(const char* k, float& v)const
		{
			float speed; const char* format;
			DragSetting(v, speed, format);
			ImGui::DragFloat(k, &v, speed, 0.0f, 0.0f, format);
		}
		void operator()(const char* k, int& v)const { ImGui::DragInt(k, &v); }
		void operator()(const char* k, bool& v)const { ImGui::Checkbox(k, &v); }
		void operator()(const char* k, Math::Vector2& v)const
		{
			// 一番大きい成分に揃える
			float speed; const char* format;
			DragSetting((std::max)(fabsf(v.x), fabsf(v.y)), speed, format);
			ImGui::DragFloat2(k, &v.x, speed, 0.0f, 0.0f, format);
		}
		void operator()(const char* k, Math::Vector3& v)const
		{
			float speed; const char* format;
			DragSetting((std::max)({ fabsf(v.x), fabsf(v.y), fabsf(v.z) }), speed, format);
			ImGui::DragFloat3(k, &v.x, speed, 0.0f, 0.0f, format);
		}
		void operator()(const char* k, Math::Color& v)const { ImGui::ColorEdit4(k, &v.x); }
		void operator()(const char* k, Math::Rectangle& v)const
		{
			// Rectangle は long なので、int の一時変数を通す
			int tmp[4] = { (int)v.x, (int)v.y, (int)v.width, (int)v.height };
			if (ImGui::DragInt4(k, tmp))
			{
				v = Math::Rectangle(tmp[0], tmp[1], tmp[2], tmp[3]);
			}
		}
	};

	// --- 入口 ---
	// ここから下はクラスに依存しない。どの Params でも同じものが使える

	// 一度読んだ内容は覚えておく。
	inline std::unordered_map<std::string, nlohmann::json>& Cache()
	{
		// 初回の呼び出しで1回だけ作られ、以降は同じものが返る
		static std::unordered_map<std::string, nlohmann::json> cache;
		return cache;
	}

	// JSONを読んで返す。2回目からはキャッシュを返す。
	// ファイルが無い / 壊れている時は空を返す = 既定値のまま動く
	inline const nlohmann::json& FetchJson(const std::string& name)
	{
		std::unordered_map<std::string, nlohmann::json>& cache = Cache();

		std::unordered_map<std::string, nlohmann::json>::iterator it = cache.find(name);
		if (it != cache.end()) { return it->second; } // 2回目以降はここで返る

		nlohmann::json j = nlohmann::json::object();   // 空 = 上書きする値が無い
		std::ifstream ifs(PathOf(name));
		if (ifs)// 開けなければ空のまま
		{
			try { ifs >> j; }
			catch (const nlohmann::json::exception&) { j = nlohmann::json::object(); }// 壊れていたら空に戻す
		}
		// 表に入れて、入れたものを返す。
		return cache.emplace(name, std::move(j)).first->second;
	}

	// JSONにあるキーだけを上書きする
		// T は引数から決まる(型推論)。
	// T ごとに専用の関数がコンパイル時に作られる
	template<class T>
	void Load(T& params, const std::string& name)
	{
		// 読み込み係を作って渡す。Each もテンプレートなので、係ごとに別の版が作られる
		params.Each(Loader{ FetchJson(name) });
	}

	// 既定値と違う値だけを書き出す。
	// 既定値は T を素で作って取るので、ヘッダを直せば比較対象も追従する
	template<class T>
	void Save(T& params, const std::string& name)
	{
		T def;// 素の Params。既定値の比較用
		nlohmann::json jDef, jCur;
		def.Each(Saver{ jDef });// 既定値をJSON化
		params.Each(Saver{ jCur });// 今の値をJSON化

		nlohmann::json out;
		for (auto& item : jCur.items()) // key() がキー名、value() が中身
		{
			// 既定と同じなら書かない
			if (jDef.contains(item.key()) && jDef[item.key()] == item.value()) { continue; }
			out[item.key()] = item.value();
		}

		std::ofstream ofs(PathOf(name));
		if (!ofs) { return; }
		ofs << out.dump(4);

		// 書いた内容でキャッシュを差し替える。
		Cache()[name] = out;
	}

	// ImGuiに一覧を出し、「保存」でJSONへ書き出す。
	// 保存した時だけ true。呼び出し側はそれを見て、他の個体に配り直す
	template<class T>
	bool ShowGui(T& params, const char* name)
	{
		// 同じ名前はこのフレームでもう出した
		if (!ShownNames().insert(name).second) { return false; }

		// 畳まれている時は中身を出さない。
		if (!ImGui::TreeNode(name)) { return false; }

		// スライダーの幅を固定する。
		ImGui::PushItemWidth(180.0f);

		// 表示係。持ち歩くものが無いので空で作る
		params.Each(GuiDrawer{});

		ImGui::PopItemWidth();

		bool saved = false;
		if (ImGui::Button("Save"))
		{
			Save(params, name);
			saved = true;
		}
		ImGui::TreePop();
		return saved;
	}
}

#pragma once

// セーブデータ。ステージごとの成績を持つ。
class GameData
{
public:

	static GameData& Instance()
	{
		static GameData instance;
		return instance;
	}

	// 起動時に1回読む。ファイルが無ければ全部0のまま
	void Load();
	// 書き出す。ゴールに触れて成績が変わった時に呼ぶ
	void Save();

	// ---- メダル ----
	int  GetMedal(int stage)const;
	// 多い方を残す。2周目で少なく取っても、前回の記録が消えない
	void SetMedal(int stage, int count);

	// ---- クリア状況 ----
	bool IsCleared(int stage)const;
	void SetCleared(int stage);

	// 全ステージの合計。タイトルやセレクトで出す用
	int GetTotalMedal()const;

private:

	GameData() {}
	~GameData() {}

	// 添字が範囲内か。ステージ番号は1始まりなので、そのまま配列に使えない
	bool IsValidStage(int stage)const;

	static constexpr int kStageMax = 4;   // SceneManager::kStageMax と揃えること

	int  m_medals[kStageMax] = {};
	bool m_cleared[kStageMax] = {};
};

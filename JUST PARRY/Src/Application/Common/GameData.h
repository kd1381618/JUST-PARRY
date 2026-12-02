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

	// 起動時に1回読む。
	void Load();
	// 書き出す。
	void Save();

	// ---- メダル ----
	int  GetMedal(int stage)const;
	// 多い方を残す。
	void SetMedal(int stage, int count);

	// ---- クリア状況 ----
	bool IsCleared(int stage)const;
	void SetCleared(int stage);

	// 全ステージの合計。タイトルやセレクトで表示用
	int GetTotalMedal()const;

private:

	GameData() = default;
	~GameData() = default;

	// 添字が範囲内か。
	bool IsValidStage(int stage)const;

	static constexpr int kStageMax = 4;   

	int  m_medals[kStageMax] = {};
	bool m_cleared[kStageMax] = {};
};

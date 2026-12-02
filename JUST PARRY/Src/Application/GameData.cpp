#include "GameData.h"

namespace
{
	const char* const kSavePath = "Asset/Data/Save.json";
}

bool GameData::IsValidStage(int stage)const
{
	return stage >= 1 && stage <= kStageMax;
}

void GameData::Load()
{
	std::ifstream ifs(kSavePath);
	if (!ifs) { return; }   // 初回起動。全部0のままでよい

	nlohmann::json j;
	// 壊れていても起動はさせる。成績が消えるだけで、遊べなくなる方が困る
	try { ifs >> j; }
	catch (...) { return; }

	for (int i = 1; i <= kStageMax; i++)
	{
		const std::string key = std::to_string(i);
		if (!j.contains(key)) { continue; }

		m_medals[i - 1] = j[key].value("medal", 0);
		m_cleared[i - 1] = j[key].value("cleared", false);
	}
}

void GameData::Save()
{
	nlohmann::json j;
	for (int i = 1; i <= kStageMax; i++)
	{
		const std::string key = std::to_string(i);
		j[key]["medal"] = m_medals[i - 1];
		j[key]["cleared"] = m_cleared[i - 1];
	}

	std::ofstream ofs(kSavePath);
	if (!ofs) { return; }
	ofs << j.dump(4);
}

int GameData::GetMedal(int stage)const
{
	if (!IsValidStage(stage)) { return 0; }
	return m_medals[stage - 1];
}

void GameData::SetMedal(int stage, int count)
{
	if (!IsValidStage(stage)) { return; }
	if (count <= m_medals[stage - 1]) { return; }   // 多い方を残す

	m_medals[stage - 1] = count;
}

bool GameData::IsCleared(int stage)const
{
	if (!IsValidStage(stage)) { return false; }
	return m_cleared[stage - 1];
}

void GameData::SetCleared(int stage)
{
	if (!IsValidStage(stage)) { return; }
	m_cleared[stage - 1] = true;
}

int GameData::GetTotalMedal()const
{
	int total = 0;
	for (int m : m_medals) { total += m; }
	return total;
}

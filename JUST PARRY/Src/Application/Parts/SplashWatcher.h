#pragma once
#include"../GameObject/Stage/Sea/Sea.h"
#include"../Scene/SceneManager.h"

// 水面を割ったら1度だけしぶきを出す係。落ちる物が1個ずつ持つ。
class SplashWatcher
{
public:

	// 外から海を渡す
	// ParamEditorで海面を動かすとその場で追従する
	void SetSea(const std::shared_ptr<Sea>& sea) { m_wpSea = sea; }

	// 毎フレーム呼ぶ。海面より下に入った最初の1回だけ海に頼む
	void Update(const Math::Vector3& pos)
	{
		std::shared_ptr<Sea> spSea = m_wpSea.lock();
		if (!spSea)
		{
			// 渡されていなければ自分で探す。
			if (m_searched) { return; }
			m_searched = true;

			for (auto& obj : SceneManager::Instance().GetObjList())
			{
				spSea = std::dynamic_pointer_cast<Sea>(obj);
				if (spSea) { m_wpSea = spSea; break; }
			}
			if (!spSea) { return; }
		}

		if (!spSea->IsUnder(pos))
		{
			// 水面より上に戻ったら、また出せるようにする(リトライ用)
			m_played = false;
			return;
		}
		if (m_played) { return; }

		spSea->Splash(pos);
		m_played = true;
	}

private:
	std::weak_ptr<Sea> m_wpSea;
	bool m_played = false;     // この沈みでもう出したか
	bool m_searched = false;   // 海を一度探したか
};

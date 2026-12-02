#pragma once
#include"../main.h"

// 足元に出す丸影(ブロブシャドウ)。
class BlobShadow
{
public:

	// 板を作る。
	void Init(const std::string& texPath = kDefaultTex)
	{
		m_poly = std::make_shared<KdSquarePolygon>();
		m_poly->SetMaterial(texPath);
	}

	// 真下の床を探す。
	void Update(const Math::Vector3& footPos, float range, float lift,
		const std::list<std::shared_ptr<KdGameObject>>& objList)
	{
		if (!m_poly) { Init(); }

		m_found = false;

		KdCollider::RayInfo ray;
		ray.m_pos = footPos;
		ray.m_pos.y += 0.2f;     
		ray.m_dir = { 0.0f, -1.0f, 0.0f };
		ray.m_range = range;
		ray.m_type = KdCollider::TypeGround;

		// 一番近い床を選ぶ。
		KdCollider::CollisionResult hit;
		m_found = PickDeepestHit(objList, ray, hit);
		if (!m_found) { return; }

		m_pos = hit.m_hitPos;

		m_pos.y += lift;
		m_height = std::max(0.0f, footPos.y - m_pos.y);
	}

	// size        … 接地している時の直径
	// fadeHeight  … この高さまで上がると消える
	// minScale    … 一番高い所での大きさの倍率
	// alpha       … 濃さの倍率
	void Draw(float size, float fadeHeight, float minScale, float alpha)const
	{
		if (!m_found || !m_poly) { return; }

		// 0で接地、1で消える高さ。
		float t = (fadeHeight > 0.0f) ? (m_height / fadeHeight) : 1.0f;
		t = std::clamp(t, 0.0f, 1.0f);

		const float scale = size * (1.0f + (minScale - 1.0f) * t);
		const Math::Color col = { 1.0f, 1.0f, 1.0f, (1.0f - t) * alpha };
		if (col.w <= 0.001f) { return; }

		m_poly->SetScale({ scale, scale });

		// 寝かせて床に貼る
		const Math::Matrix mat =
			Math::Matrix::CreateRotationX(DirectX::XMConvertToRadians(-90.0f))
			* Math::Matrix::CreateTranslation(m_pos);

		// 半透明なので深度には書かない。
		KdShaderManager::Instance().ChangeBlendState(KdBlendState::Alpha);
		KdShaderManager::Instance().ChangeDepthStencilState(KdDepthStencilState::ZWriteDisable);

		KdShaderManager::Instance().m_StandardShader.DrawPolygon(*m_poly, mat, col);

		// スタックに積まれるので、変えた分は必ず戻す
		KdShaderManager::Instance().UndoDepthStencilState();
		KdShaderManager::Instance().UndoBlendState();
	}

	bool  IsFound()const { return m_found; }
	float GetHeight()const { return m_height; }

private:

	static constexpr const char* kDefaultTex = "Asset/Textures/Shadow/Blob.png";

	std::shared_ptr<KdSquarePolygon> m_poly = nullptr;
	Math::Vector3 m_pos = {};        // 影を置く位置(床の上)
	float m_height = 0.0f;           // 床からの高さ
	bool  m_found = false;           // 真下に床が見つかったか
};

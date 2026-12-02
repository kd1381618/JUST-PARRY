#pragma once

// 敵の攻撃予兆に出す、縮んでいくリング。
class SignRing
{
public:

	SignRing()
	{
		m_poly = std::make_shared<KdSquarePolygon>();
		m_poly->SetMaterial("Asset/Textures/Effect/SignRing.png");
		m_poly->SetPivot(KdSquarePolygon::PivotType::Center_Middle);
	}

	// pos       … 出す場所(ワールド)
	// t         … 0=出始め(一番大きい) 1=攻撃の瞬間(点になる)
	// startSize … 出始めの直径(m)
	// endSize   … 点になった時の直径
	void Draw(const Math::Vector3& pos, float t,
		float startSize, float endSize, const Math::Color& col)const
	{
		if (!m_poly) { return; }

		t = std::clamp(t, 0.0f, 1.0f);
		const float size = std::lerp(startSize,endSize,t);
		m_poly->SetScale({ size, size });

		// カメラの回転だけ借りて板を立てる。
		// ビュー行列の逆がカメラのワールド行列なので、位置だけ差し替える
		Math::Matrix mat = KdShaderManager::Instance().GetCameraCB().mView.Invert();
		mat.Translation(pos);

		KdShaderManager::Instance().m_StandardShader.DrawPolygon(*m_poly, mat, col);
	}

private:

	std::shared_ptr<KdSquarePolygon> m_poly = nullptr;
};

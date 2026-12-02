#include "Crystal.h"
#include"../../Chara/Player/Player.h"
#include"../../../Scene/SceneManager.h"

void CrystalTrap::Init()
{
	// 調整値をJSONで上書きする。ファイルが無ければ既定値のまま動く
	ParamIO::Load(m_p, "CrystalTrap");

	m_pDebugWire = std::make_unique<KdDebugWireFrame>();

	m_model = KdAssets::Instance().m_modeldatas.GetData("Asset/Models/Trap/Crystal/Crystal.gltf");

	BuildHitProfile();

	// エディタのクリック選択用
	m_pCollider = std::make_unique<KdCollider>();
	m_pCollider->RegisterCollisionShape("Crystal", m_model, KdCollider::TypeDebug);

	UpdateWorldMatrix();
}

// モデルの頂点を走査して「高さ→半径」の表を作る。
void CrystalTrap::BuildHitProfile()
{
	m_profile.assign(kProfileBins, -1.0f);
	m_profileMinY = 0.0f;
	m_profileMaxY = 0.0f;
	if (!m_model) { return; }

	float minY = 0.0f;
	float maxY = 0.0f;
	if (!CalcHeightRange(minY, maxY)) { return; }

	m_profileMinY = minY;
	m_profileMaxY = maxY;

	RecordMaxRadius(minY, maxY);
	FillEmptyBins();
}

// モデルの全頂点を、モデル原点基準の座標にしてfへ渡す。
// モデルが無ければ1回も呼ばない
void CrystalTrap::ForEachModelVertex(const std::function<void(const Math::Vector3&)>& f)const
{
	if (!m_model) { return; }

	for (auto& node : m_model->GetOriginalNodes())
	{
		if (!node.m_spMesh) { continue; }
		for (auto& v : node.m_spMesh->GetVertexPositions())
		{
			// ノードの行列を掛けてモデル原点基準へ(ノードに拡大縮小が残っていても正しくなる)
			f(Math::Vector3::Transform(v, node.m_worldTransform));
		}
	}
}

// ----高さの範囲を調べる ----
// メッシュが無い・高さが無いときはfalse
bool CrystalTrap::CalcHeightRange(float& minY, float& maxY)const
{
	minY = FLT_MAX;
	maxY = -FLT_MAX;
	ForEachModelVertex([&](const Math::Vector3& p)
		{
			minY = std::min(minY, p.y);
			maxY = std::max(maxY, p.y);
		});

	if (minY > maxY) { return false; }          // メッシュが1つも無い
	if (maxY - minY < 0.0001f) { return false; } // 高さが無い
	return true;
}

// ----区間ごとの最大半径を記録 ----
void CrystalTrap::RecordMaxRadius(float minY, float maxY)
{
	const float span = maxY - minY;
	ForEachModelVertex([&](const Math::Vector3& p)
		{
			int idx = (int)((p.y - minY) / span * (kProfileBins - 1) + 0.5f);
			idx = std::clamp(idx, 0, kProfileBins - 1);

			float r = sqrtf(p.x * p.x + p.z * p.z);
			m_profile[idx] = std::max(m_profile[idx], r);
		});
}

// ---- 頂点が無かった区間を、前後の区間から補間して埋める ----
void CrystalTrap::FillEmptyBins()
{
	for (int i = 0; i < kProfileBins; i++)
	{
		if (m_profile[i] >= 0.0f) { continue; }

		int prev = FindFilledBin(i, -1);
		int next = FindFilledBin(i, +1);

		if (prev < 0 && next < 0) { m_profile[i] = 0.0f; }
		else if (prev < 0) { m_profile[i] = m_profile[next]; }
		else if (next < 0) { m_profile[i] = m_profile[prev]; }
		else
		{
			float t = (float)(i - prev) / (float)(next - prev);
			m_profile[i] = m_profile[prev] + (m_profile[next] - m_profile[prev]) * t;
		}
	}
}

// fromからstep(-1か+1)の向きへ進み、値の入っている区間を探す(無ければ-1)
int CrystalTrap::FindFilledBin(int from, int step)const
{
	for (int j = from + step; j >= 0 && j < kProfileBins; j += step)
	{
		if (m_profile[j] >= 0.0f) { return j; }
	}
	return -1;
}

// ローカル高さ y における断面の半径。表を線形補間して返す
float CrystalTrap::RadiusAtY(float y)const
{
	if (m_profile.empty()) { return 0.0f; }
	if (y < m_profileMinY || y > m_profileMaxY) { return 0.0f; }

	const float span = m_profileMaxY - m_profileMinY;
	float f = (y - m_profileMinY) / span * (kProfileBins - 1);

	int i0 = (int)f;
	if (i0 < 0) { i0 = 0; }
	if (i0 > kProfileBins - 2) { i0 = kProfileBins - 2; }
	float t = f - i0;

	float r = m_profile[i0] + (m_profile[i0 + 1] - m_profile[i0]) * t;
	return r * m_p.hitScale;
}

bool CrystalTrap::IsHitShape(const Math::Vector3& playerPos)const
{
	// プレイヤー座標をクリスタルのローカル空間へ:傾いた形状をまっすぐに戻して1式で判定する
	Math::Matrix invWorld = m_mWorld.Invert();

	//足元、胴体、頭の3点で当たり判定
	Math::Vector3 samples[3] = {
		playerPos,
		playerPos + Math::Vector3(0, 0.9f, 0),
		playerPos + Math::Vector3(0, 1.8f, 0),
	};

	for (auto& s : samples)
	{
		Math::Vector3 lp = Math::Vector3::Transform(s, invWorld);

		float r = RadiusAtY(lp.y);
		if (r <= 0.0f) { continue; }

		// XZ平面の距離がその高さの半径以内か
		float distSqr = lp.x * lp.x + lp.z * lp.z;
		if (distSqr <= r * r) { return true; }
	}
	return false;
}

// 回転しないので、配置時の向き(m_baseRot)だけで行列を作る
void CrystalTrap::UpdateWorldMatrix()
{
	Math::Matrix rotMat = Math::Matrix::CreateFromYawPitchRoll(ConvertToRadian(m_baseRot));
	m_mWorld = rotMat * Math::Matrix::CreateTranslation(m_pos);
}

void CrystalTrap::Update()
{
	// 操作説明を読ませている間は止まる。
	if (SceneManager::Instance().IsReadPause()) { return; }

	if (m_cooldown > 0) { m_cooldown--; }

	UpdateWorldMatrix();
}

void CrystalTrap::PostUpdate()
{
	// デバッグ表示は編集モード中も出す
	if (SceneManager::Instance().IsDebugDraw())
	{
		// 判定の可視化
		for (int i = 0; i < kProfileBins; i += 4)
		{
			float t = i / (float)(kProfileBins - 1);
			float y = m_profileMinY + (m_profileMaxY - m_profileMinY) * t;
			float r = RadiusAtY(y);
			if (r <= 0.0f) { continue; }
			Math::Vector3 wp = Math::Vector3::Transform(Math::Vector3(0, y, 0), m_mWorld);
			m_pDebugWire->AddDebugSphere(wp, r, kGreenColor);
		}
		// 先端の向き(飛ぶ方向)
		m_pDebugWire->AddDebugLine(m_pos, m_mWorld.Up(), 3.0f, kRedColor);
	}

	// 編集モード中は当たり判定を止める
	if (SceneManager::Instance().IsEditMode()) { return; }
	if (m_cooldown > 0) { return; }

	std::shared_ptr<KdGameObject> spTarget = m_wpTarget.lock();
	std::shared_ptr<Player> spPlayer = std::dynamic_pointer_cast<Player>(spTarget);
	if (!spPlayer) { return; }

	if (!IsHitShape(spPlayer->GetPos())) { return; }

	if (spPlayer->IsParrying())
	{
		// 先端の向き = ローカル+Yをワールドへ。m_mWorldに拡大縮小が無いので基底ベクトルがそのまま使える
		Math::Vector3 dir = m_mWorld.Up();
		dir.Normalize();

		spPlayer->OnParrySuccess(m_pos);
		spPlayer->Launch(dir * m_p.power);
		//SceneManager::Instance().RequestHitStop(m_p.hitStopFrames);  

		// 重なっている間に毎フレーム発動しないよう間を空ける
		m_cooldown = m_p.cooldownFrames;
	}
	else
	{
		spPlayer->OnHit();
	}
}

void CrystalTrap::DrawLit()
{
	KdShaderManager::Instance().m_StandardShader.DrawModel(*m_model, m_mWorld);
}

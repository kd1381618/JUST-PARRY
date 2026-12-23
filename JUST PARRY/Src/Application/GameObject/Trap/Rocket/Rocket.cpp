#include "Rocket.h"
#include"../../Chara/Player/Player.h"
#include"../../../Scene/SceneManager.h"
#include"../../../Common/GameSound.h"

void RocketTrap::Init()
{
	// 調整値をJSONで上書きする。ファイルが無ければ既定値のまま動く
	ParamIO::Load(m_p, "RocketTrap");

	m_pDebugWire = std::make_unique<DebugWireFrame>();

	m_model = KdAssets::Instance().m_modeldatas.GetData("Asset/Models/Trap/Rocket/rocket.gltf");

	BuildHitProfile();

	// エディタのクリック選択用
	m_pCollider = std::make_unique<KdCollider>();
	m_pCollider->RegisterCollisionShape("Rocket", m_model, KdCollider::TypeDebug);

	m_trail.SetMaterial("Asset/Textures/Trail/TrailBullet.png");
	m_trail.SetPattern(KdTrailPolygon::Trail_Pattern::eBillboard);
	m_trail.SetLength((UINT)m_p.trailLength);

	UpdateWorldMatrix();
}

// モデルの辺を刻んだ点から「高さ→半径」の表を作る。
void RocketTrap::BuildHitProfile()
{
	m_profile.assign(kProfileBins, -1.0f);
	m_profileMinY = 0.0f;
	m_profileMaxY = 0.0f;
	m_profileMaxR = 0.0f;
	if (!m_model) { return; }

	float minY = 0.0f;
	float maxY = 0.0f;
	if (!CalcHeightRange(minY, maxY)) { return; }

	m_profileMinY = minY;
	m_profileMaxY = maxY;

	RecordMaxRadius(minY, maxY);
	FillEmptyBins();

	for (float r : m_profile) { m_profileMaxR = std::max(m_profileMaxR, r); }
}

// 辺の上を刻んでfへ渡す
static void EmitEdge(const Math::Vector3& a, const Math::Vector3& b, int div,
	const std::function<void(const Math::Vector3&)>& f)
{
	for (int i = 0; i <= div; i++)
	{
		f(Math::Vector3::Lerp(a, b, i / (float)div));
	}
}

// モデルの表面上の点を、モデル原点基準の座標にしてfへ渡す。
// モデルが無ければ1回も呼ばない
void RocketTrap::ForEachModelPoint(const std::function<void(const Math::Vector3&)>& f)const
{
	if (!m_model) { return; }

	for (auto& node : m_model->GetOriginalNodes())
	{
		if (!node.m_spMesh) { continue; }

		const std::vector<Math::Vector3>& pos = node.m_spMesh->GetVertexPositions();

		for (const KdMeshFace& face : node.m_spMesh->GetFaces())
		{
			// ノードの行列を掛けてモデル原点基準へ(ノードに拡大縮小が残っていても正しくなる)
			const Math::Vector3 v0 = Math::Vector3::Transform(pos[face.Idx[0]], node.m_worldTransform);
			const Math::Vector3 v1 = Math::Vector3::Transform(pos[face.Idx[1]], node.m_worldTransform);
			const Math::Vector3 v2 = Math::Vector3::Transform(pos[face.Idx[2]], node.m_worldTransform);

			// 辺をたどる(頂点だけだと筒の途中の高さが抜ける)
			EmitEdge(v0, v1, kProfileBins, f);
			EmitEdge(v1, v2, kProfileBins, f);
			EmitEdge(v2, v0, kProfileBins, f);
		}
	}
}

// ----高さの範囲を調べる ----
// メッシュが無い・高さが無いときはfalse
bool RocketTrap::CalcHeightRange(float& minY, float& maxY)const
{
	minY = FLT_MAX;
	maxY = -FLT_MAX;
	// CalcHeightRange
	ForEachModelPoint([&minY, &maxY](const Math::Vector3& p)
		{
			minY = std::min(minY, p.y);
			maxY = std::max(maxY, p.y);
		});

	if (minY > maxY) { return false; }          // メッシュが1つも無い
	if (maxY - minY < 0.0001f) { return false; } // 高さが無い
	return true;
}

// ----区間ごとの最大半径を記録 ----
void RocketTrap::RecordMaxRadius(float minY, float maxY)
{
	const float span = maxY - minY;
	// RecordMaxRadius
	ForEachModelPoint([this, minY, span](const Math::Vector3& p)
		{
			auto idx = (int)((p.y - minY) / span * (kProfileBins - 1) + 0.5f);
			idx = std::clamp(idx, 0, kProfileBins - 1);

			float r = sqrtf(p.x * p.x + p.z * p.z);
			m_profile[idx] = std::max(m_profile[idx], r);
		});
}

// ---- 頂点が無かった区間を、前後の区間から補間して埋める ----
void RocketTrap::FillEmptyBins()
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
int RocketTrap::FindFilledBin(int from, int step)const
{
	for (int j = from + step; j >= 0 && j < kProfileBins; j += step)
	{
		if (m_profile[j] >= 0.0f) { return j; }
	}
	return -1;
}

// ローカル高さ y における断面の半径。表を線形補間して返す
void RocketTrap::AddDebugRing(float y, float r, int div, const Math::Color& col)
{
	Math::Vector3 prev;

	for (int i = 0; i <= div; i++)
	{
		const float rad = i / (float)div * 2.0f * DirectX::XM_PI;
		const Math::Vector3 lp(cosf(rad) * r, y, sinf(rad) * r);
		const Math::Vector3 wp = Math::Vector3::Transform(lp, m_mWorld);

		if (i > 0) { m_pDebugWire->AddDebugLine(prev, wp, col); }
		prev = wp;
	}
}

float RocketTrap::RadiusAtY(float y)const
{
	if (m_profile.empty()) { return 0.0f; }
	if (y < m_profileMinY || y > m_profileMaxY) { return 0.0f; }

	const float span = m_profileMaxY - m_profileMinY;
	float f = (y - m_profileMinY) / span * (kProfileBins - 1);

	auto i0 = (int)f;
	if (i0 < 0) { i0 = 0; }
	if (i0 > kProfileBins - 2) { i0 = kProfileBins - 2; }
	float t = f - i0;

	float r = m_profile[i0] + (m_profile[i0 + 1] - m_profile[i0]) * t;
	return r * m_p.hitScale;
}

bool RocketTrap::IsHitShape(const Math::Vector3& playerPos, float radiusAdd)const
{
	if (m_profile.empty()) { return false; }

	const float span = m_profileMaxY - m_profileMinY;
	if (span < 0.0001f) { return false; }

	// プレイヤーのカプセルをローカル空間へ
	const Math::Matrix invWorld = m_mWorld.Invert();
	const Math::Vector3 a = Math::Vector3::Transform(playerPos + Math::Vector3(0, 0.3f, 0), invWorld);
	const Math::Vector3 b = Math::Vector3::Transform(playerPos + Math::Vector3(0, 1.5f, 0), invWorld);

	const float rAdd = radiusAdd + 0.3f;

	// ---- 全体を囲む円柱で除外 ----
	if (!IntersectsSegmentCylinder(a, b,
		(m_profileMinY + m_profileMaxY) * 0.5f,    // 全体の中心の高さ
		span*0.5f+rAdd ,						   // 全体の半分の高さ + rAdd
		m_profileMaxR*m_p.hitScale+rAdd ))         // 最大半径 * hitScale + rAdd
	{
		return false;
	}

	// ---- 段ごとに判定 ----
	const float step = span / (kProfileBins - 1);   // 1段の高さ

	for (int i = 0; i + 1 < kProfileBins; i++)
	{
		const float yLo = m_profileMinY + step * i;

		if (IntersectsSegmentCylinder(a, b,
			yLo+step*0.5f,													 // この段の中心の高さ
			step*0.5f+rAdd ,												 // 1段の半分の高さ + rAdd
			std::max(m_profile[i], m_profile[i + 1]) * m_p.hitScale + rAdd)) // この段の半径 * hitScale + rAdd
		{
			return true;
		}
	}
	return false;
}

// 回転しないので、配置時の向き(m_baseRot)だけで行列を作る
void RocketTrap::UpdateWorldMatrix()
{
	Math::Matrix rotMat = Math::Matrix::CreateFromYawPitchRoll(ConvertToRadian(m_baseRot));
	m_mWorld = rotMat * Math::Matrix::CreateTranslation(m_pos);
}

void RocketTrap::Update()
{
	// 操作説明の間は止まる。
	if (SceneManager::Instance().IsReadPause()) { return; }

	if (m_launched)
	{
		m_pos += m_flyDir * m_p.flySpeed;
		UpdateWorldMatrix();

		if (m_spFlySound) { m_spFlySound->SetPos(m_pos); }

		Math::Matrix mTrail = Math::Matrix::Identity;
		mTrail.Right(Math::Vector3(m_p.trailWidth, 0.0f, 0.0f));
		mTrail.Translation(Math::Vector3::Transform(
			Math::Vector3(0.0f, m_profileMinY, 0.0f), m_mWorld));
		m_trail.AddPoint(mTrail);

		m_flyTime += 1.0f;
		if (m_flyTime >= m_p.flyLifeFrames) { Destroy(); }
		return;
	}

	if (m_cooldown > 0) { m_cooldown--; }

	UpdateWorldMatrix();
}

void RocketTrap::PostUpdate()
{
	// デバッグ表示は編集モード中も出す
	if (SceneManager::Instance().IsDebugDraw(DebugDraw::Trap))
	{
		// 判定の可視化
		for (int i = 0; i < kProfileBins; i++)
		{
			const float t = i / (float)(kProfileBins - 1);
			const float y = m_profileMinY + (m_profileMaxY - m_profileMinY) * t;
			const float r = RadiusAtY(y);
			if (r <= 0.0f) { continue; }

			AddDebugRing(y, r, 16, kGreenColor);
		}
		// 先端の向き(飛ぶ方向)
		m_pDebugWire->AddDebugLine(m_pos, m_mWorld.Up(), 3.0f, kRedColor);
	}

	// 編集モード中は当たり判定を止める
	if (SceneManager::Instance().IsEditMode()) { ClearRing(); return; }
	if (m_launched) { ClearRing(); return; }

	std::shared_ptr<KdGameObject> spTarget = m_wpTarget.lock();
	std::shared_ptr<Player> spPlayer = std::dynamic_pointer_cast<Player>(spTarget);
	if (!spPlayer) { ClearRing(); return; }

	UpdateRing(*spPlayer);

	if (m_cooldown > 0) { return; }

	if (!IsHitShape(spPlayer->GetPos())) { return; }

	if (spPlayer->IsParrying())
	{
		// 先端の向き = ローカル+Yをワールドへ。
		Math::Vector3 dir = m_mWorld.Up();
		dir.Normalize();

		spPlayer->OnParrySuccess(m_pos);
		spPlayer->Launch(dir * m_p.power);

		m_flyDir = dir;
		m_launched = true;
		m_flyTime = 0.0f;

		m_spFlySound = KdAudioManager::Instance().Play3D(GameSound::Rocket, m_pos);
		if (m_spFlySound) { m_spFlySound->SetVolume(GameSound::VolRocket); }

		// 重なっている間に毎フレーム発動しないよう間を空ける
		m_cooldown = m_p.cooldownFrames;
	}
	else
	{
		spPlayer->OnHit();
	}
}

void RocketTrap::DrawLit()
{
	KdShaderManager::Instance().m_StandardShader.DrawModel(*m_model, m_mWorld);
}

void RocketTrap::DrawBright()
{
	if (m_launched)
	{
		KdShaderManager::Instance().m_StandardShader.DrawPolygon(
			m_trail, Math::Matrix::Identity, m_p.trailColor);
		return;
	}

	if (m_ringT < 0.0f) { return; }
	if (!IsNearestRocket()) { return; }

	const Math::Vector3 ringPos = RingPos();

	m_ring.Draw(ringPos, m_ringT, m_p.ringStart, m_p.ringEnd, m_p.ringColor);

	if (m_p.flareEnable && !m_flareDone && m_remain <= m_p.flareLeadFrames)
	{
		m_flareDone = true;

		KdEffekseerManager::GetInstance().Play("trapsign.efk", ringPos,
			m_p.flareSize, m_p.flareSpeed, false);

		if (std::shared_ptr<KdSoundInstance3D> se =
			KdAudioManager::Instance().Play3D(GameSound::Sign, ringPos))
		{
			se->SetVolume(GameSound::VolSign);
		}
	}
}

Math::Vector3 RocketTrap::RingPos()const
{
	const float midY = (m_profileMinY + m_profileMaxY) * 0.5f;
	return Math::Vector3::Transform(Math::Vector3(0.0f, midY, 0.0f), m_mWorld);
}

void RocketTrap::ClearRing()
{
	m_ringT = -1.0f;
	m_flareDone = false;
}

// 他にもっと接触が近いロケットがあるか。
bool RocketTrap::IsNearestRocket()const
{
	for (auto& obj : SceneManager::Instance().GetObjList())
	{
		const auto* other = dynamic_cast<const RocketTrap*>(obj.get());
		if (!other || other == this) { continue; }

		if (other->RingRemain() < m_remain) { return false; }
	}
	return true;
}

// nフレーム後まで当たり判定を回して、何フレーム後に触れるかを出す。
void RocketTrap::UpdateRing(const Player& player)
{
	if (!m_p.ringEnable || m_p.ringLeadFrames <= 0.0f) { ClearRing(); return; }

	// 届かない所にあるロケットは、判定を丸ごと省く
	const float halfHeight = (m_profileMaxY - m_profileMinY) * 0.5f;
	if (!player.PredictBoxTouches(RingPos(), std::max(m_profileMaxR, halfHeight)))
	{
		ClearRing();
		return;
	}

	// 一度出した後は広めに見る。
	const float margin = (m_ringT >= 0.0f) ? m_p.ringKeepMargin : 0.0f;

	const auto lead = static_cast<int>(m_p.ringLeadFrames);
	for (int n = 0; n <= lead; n++)
	{
		if (!IsHitShape(player.PredictPos(n), margin)) { continue; }

		m_remain = static_cast<float>(n);
		m_ringT = std::clamp(1.0f - m_remain / m_p.ringLeadFrames, 0.0f, 1.0f);
		return;
	}

	m_ringT = -1.0f;
	m_flareDone = false;
}

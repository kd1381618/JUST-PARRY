#include "Blade.h"
#include"../../Chara/Player/Player.h"
#include"../../../Scene/SceneManager.h"
#include"../../../Common/GameColor.h"
#include"../../../Common/GameSound.h"

void BladeTrap::Init()
{
	// 調整値をJSONで上書きする。ファイルが無ければ既定値のまま動く
	ParamIO::Load(m_p, "BladeTrap");

	m_pDebugWire = std::make_unique<KdDebugWireFrame>();
	//モデルの読み込み
	//ポインタのままでは使い物にならないので、実体化
	m_model=KdAssets::Instance().m_modeldatas.GetData("Asset/Models/Trap/Blade/Blade.gltf");

	KdModelData::Node* node = m_model->FindNode("ShurikenWave");
	if (node && node->m_spMesh)
	{
		//メッシュの頂点を囲むBoxを取得する
		const DirectX::BoundingBox& aabb = node->m_spMesh->GetBoundingBox();
		Math::Vector3 center = aabb.Center;//メッシュ中心(ローカル)
		Math::Vector3 extents = aabb.Extents;//各軸の半サイズ
		                               
		m_radius = std::max(extents.x, extents.z);//円盤の半径
		m_halfHeight = extents.y;//円柱の半分の高さ
		m_centerLocalY = center.y;//中心の高さ(ローカル0)
	}
	m_trail.SetMaterial("Asset/Textures/Trail/TrailBladeEdge.png");
	m_trail.SetLength(360 / m_p.rotSpeed);
	m_trailRootLocal = { -m_radius,m_centerLocalY,0 };
	m_trailTipLocal = { m_radius,m_centerLocalY,0 };
	m_pCollider = std::make_unique<KdCollider>();
	m_pCollider->RegisterCollisionShape("Blade", m_model, KdCollider::TypeDebug);

	UpdateWorldMatrix();
}

// 調整値と現在の角度から行列を作り直す
void BladeTrap::UpdateWorldMatrix()
{
	Math::Matrix transMat = Math::Matrix::CreateTranslation(m_pos);
	Math::Matrix rotateYMat = Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(m_angle));
	Math::Matrix baseMat = Math::Matrix::CreateFromYawPitchRoll(ConvertToRadian(m_baseRot));
	m_mWorld = rotateYMat * baseMat * transMat;
}

void BladeTrap::Update()
{
	// 操作説明の間は止まる。
	if (SceneManager::Instance().IsReadPause()) { return; }

	if (m_stopTimer > 0) { m_stopTimer--; }
	else { m_angle += m_p.rotSpeed; }

	UpdateWorldMatrix();

	Math::Vector3 rootPos = Math::Vector3::Transform(m_trailRootLocal,m_mWorld);
	Math::Vector3 tipPos = Math::Vector3::Transform(m_trailTipLocal, m_mWorld);

	Math::Matrix mTrail = Math::Matrix::Identity;

	mTrail.Right((tipPos - rootPos) * 2.0f);

	mTrail.Translation((rootPos + tipPos) * 0.5f);

	m_trail.AddPoint(mTrail);
}	

void BladeTrap::PostUpdate()
{
	// デバッグ表示は編集モード中も出す(配置しながら判定範囲を確認したいため)
	if (SceneManager::Instance().IsDebugDraw(DebugDraw::Trap))
	{
		Math::Matrix dbgMat = Math::Matrix::CreateTranslation(0, m_centerLocalY, 0) * m_mWorld;
		m_pDebugWire->AddDebugBox(dbgMat, Math::Vector3(m_radius, m_halfHeight, m_radius),
			Math::Vector3::Zero, true, kGreenColor);
	}

	if (SceneManager::Instance().IsEditMode())
	{
		m_viewFade = 1.0f;   // 配置中は薄くしない
		ClearRing();
		return;
	}

	std::shared_ptr<KdGameObject> spTarget = m_wpTarget.lock();
	std::shared_ptr<Player> spPlayer = std::dynamic_pointer_cast<Player>(spTarget);
	if (!spPlayer) { ClearRing(); return; }

	UpdateViewFade(spPlayer->GetPos());
	UpdateSound(spPlayer->GetPos());
	UpdateRing(*spPlayer);

	if (m_stopTimer > 0) { return; }   // 停止中は当たり判定スキップ

	if (WouldHit(spPlayer->GetPos()))
	{
		if (spPlayer->IsParrying())
		{
			m_stopTimer = m_p.stopFrames;          // 回転ストップ
			spPlayer->OnParrySuccess(m_pos);     // 受付リフレッシュ+エフェクト(流用)
			spPlayer->LaunchUp(m_p.launchPower);   // 飛び上がる
		}
		else
		{
			spPlayer->OnHit();
		}
	}
}

// 回転音。プレイヤーが近い時だけ鳴らす。
void BladeTrap::UpdateSound(const Math::Vector3& playerPos)
{
	// 止まっている間は鳴らさない。
	const bool want = (m_stopTimer <= 0)
		&& ((playerPos - m_pos).LengthSquared() <= m_p.soundRange * m_p.soundRange);

	if (want)
	{
		if (!m_spSound)
		{
			m_spSound = KdAudioManager::Instance().Play3D(GameSound::Blade, m_pos, true);   // true=ループ
			if (m_spSound)
			{
				m_spSound->SetVolume(GameSound::VolBlade);
				m_spSound->SetPitch(GameSound::PitchBlade);
			}
		}
		return;
	}

	if (m_spSound)
	{
		m_spSound->Stop();
		m_spSound = nullptr;
	}
}

// カメラとプレイヤーの間に刃が入っているかを調べ、不透明度を目標値へ寄せる
void BladeTrap::UpdateViewFade(const Math::Vector3& playerPos)
{
	const Math::Vector3 camPos =
		KdShaderManager::Instance().GetCameraCB().mView.Invert().Translation();

	// 円盤のローカル空間へ移す
	const Math::Matrix invWorld = m_mWorld.Invert();
	const Math::Vector3 p0 = Math::Vector3::Transform(camPos, invWorld);
	const Math::Vector3 p1 = Math::Vector3::Transform(
		playerPos + Math::Vector3(0, 1.0f, 0), invWorld);   // 足元ではなく胴を見る

	bool blocking = false;

	// 平面1枚として扱う
	const float dy = p1.y - p0.y;
	if (fabsf(dy) > 0.0001f)                      // 線分が円盤と平行なときは除く
	{
		const float t = (m_centerLocalY - p0.y) / dy;
		if (t >= 0.0f && t <= 1.0f)               // 交点がカメラとプレイヤーの間にあるか
		{
			const Math::Vector3 q = p0 + (p1 - p0) * t;
			blocking = (q.x * q.x + q.z * q.z) <= m_radius * m_radius;
		}
	}

	// 目標値へ少しずつ寄せる。
	const float target = blocking ? m_p.viewFadeMin : 1.0f;
	if (m_viewFade < target) { m_viewFade = std::min(m_viewFade + m_p.viewFadeSpeed, target); }
	else                     { m_viewFade = std::max(m_viewFade - m_p.viewFadeSpeed, target); }
}

void BladeTrap::DrawLit()
{
	if (m_viewFade >= 0.999f)
	{
		KdShaderManager::Instance().m_StandardShader.DrawModel(*m_model, m_mWorld);
		return;
	}

	KdShaderManager::Instance().ChangeBlendState(KdBlendState::Alpha);
	KdShaderManager::Instance().ChangeDepthStencilState(KdDepthStencilState::ZWriteDisable);

	KdShaderManager::Instance().m_StandardShader.DrawModel(
		*m_model, m_mWorld, Math::Color(1.0f, 1.0f, 1.0f, m_viewFade));

	// スタックに積まれるので、変えた分は必ず戻す
	KdShaderManager::Instance().UndoDepthStencilState();
	KdShaderManager::Instance().UndoBlendState();
}

void BladeTrap::DrawBright()
{
	Math::Color col = TrapColor;
	col.w *= m_viewFade;

	KdShaderManager::Instance().m_StandardShader.DrawPolygon(m_trail, Math::Matrix::Identity, col);

	// 接触の合図。刃の中心に出す。
	// 一番近いものだけ出す
	if (m_ringT < 0.0f) { return; }
	if (!IsNearestBlade()) { return; }

	const Math::Vector3 ringPos = Math::Vector3::Transform(
		Math::Vector3(0.0f, m_centerLocalY, 0.0f), m_mWorld);

	Math::Color ringCol = m_p.ringColor;
	ringCol.w *= m_viewFade;   // カメラに被っている時は輪も薄くする

	m_ring.Draw(ringPos, m_ringT, m_p.ringStart, m_p.ringEnd, ringCol);

	// 閃光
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

// その位置にプレイヤーが居たら当たるか。
bool BladeTrap::WouldHit(const Math::Vector3& playerPos, float radiusAdd)const
{
	const Math::Matrix invWorld = m_mWorld.Invert();
	const float r = m_radius + radiusAdd;

	const std::array samples = {
		playerPos,
		playerPos + Math::Vector3(0, 0.9f, 0),
		playerPos + Math::Vector3(0, 1.8f, 0),
	};

	return std::ranges::any_of(samples,
		[&](const Math::Vector3& s)
		{
			const Math::Vector3 lp = Math::Vector3::Transform(s, invWorld);

			// XZ平面の中心からの距離と、Y(厚み方向)の両方が収まっていれば円柱の中
			const float distSqr = lp.x * lp.x + lp.z * lp.z;
			const float dy = lp.y - m_centerLocalY;

			return distSqr <= r * r && fabsf(dy) <= m_halfHeight + radiusAdd;
		});
}

// 合図を消す。
void BladeTrap::ClearRing()
{
	m_ringT = -1.0f;
	m_flareDone = false;
}

// 他にもっと接触が近い刃があるか。
bool BladeTrap::IsNearestBlade()const
{
	return std::ranges::none_of(SceneManager::Instance().GetObjList(),
		[this](const auto& obj)
		{
			const auto* other = dynamic_cast<const BladeTrap*>(obj.get());
			if (!other || other == this) { return false; }

			return other->RingRemain() < m_remain;
		});
}

// nフレーム後まで当たり判定を回して、何フレーム後に触れるかを出す。
void BladeTrap::UpdateRing(const Player& player)
{
	if (!m_p.ringEnable || m_p.ringLeadFrames <= 0.0f) { ClearRing(); return; }

	// 届かない所にある刃は、判定を丸ごと省く
	const Math::Vector3 center = Math::Vector3::Transform(
		Math::Vector3(0.0f, m_centerLocalY, 0.0f), m_mWorld);
	if (!player.PredictBoxTouches(center, std::max(m_radius, m_halfHeight)))
	{
		ClearRing();
		return;
	}

	// 一度出した後は広めに見る。
	const float margin = (m_ringT >= 0.0f) ? m_p.ringKeepMargin : 0.0f;

	const auto lead = static_cast<int>(m_p.ringLeadFrames);
	for (int n = 0; n <= lead; n++)
	{
		if (!WouldHit(player.PredictPos(n), margin)) { continue; }

		m_remain = static_cast<float>(n);
		m_ringT = std::clamp(1.0f - m_remain / m_p.ringLeadFrames, 0.0f, 1.0f);
		return;
	}

	// この先 lead フレームでは当たらない
	m_ringT = -1.0f;
	m_flareDone = false;
}


#include "TerrainBlock.h"

void TerrainBlock::Init()
{
	// マテリアル(草・土)と当たり判定の形を借りる。中身は1m立方
	m_model = KdAssets::Instance().m_modeldatas.GetData("Asset/Models/Terrains/Block/Block.gltf");

	BuildMesh();
	UpdateWorldMatrix();

	m_pCollider = std::make_unique<KdCollider>();
	if (m_model)
	{
		m_pCollider->RegisterCollisionShape("Block", m_model, KdCollider::TypeGround|KdCollider::TypeDebug);
	}
}

void TerrainBlock::SetBaseSize(const Math::Vector3& half)
{
	// 0以下だと面が潰れてUVも作れないので下限を設ける
	m_half = { std::max(half.x, 0.1f), std::max(half.y, 0.1f), std::max(half.z, 0.1f) };

	BuildMesh();          // 大きさが変わったのでUVを焼き直す
	UpdateWorldMatrix();
}

void TerrainBlock::UpdateWorldMatrix()
{
	Math::Matrix scaleMat = Math::Matrix::CreateScale(m_half * 2.0f);   // 半分の大きさを全体に直す
	Math::Matrix rotMat   = Math::Matrix::CreateFromYawPitchRoll(ConvertToRadian(m_rot));
	Math::Matrix transMat = Math::Matrix::CreateTranslation(m_pos);

	m_mWorld = scaleMat * rotMat * transMat;
}

void TerrainBlock::DrawLit()
{
	if (!m_mesh || !m_model) { return; }

	KdShaderManager::Instance().m_StandardShader.DrawMesh(
		m_mesh.get(), m_mWorld, m_model->GetMaterials(),
		Math::Vector4(1, 1, 1, 1), Math::Vector3::Zero);
}

// メッシュを組み立てる。
// UVは実寸から計算する

void TerrainBlock::BuildMesh()
{
	const Math::Vector3 size = m_half * 2.0f;

	// 面の定義。頂点は外から見て時計回りに並べる。
	// 上面だけ草、それ以外は土
	struct Face
	{
		Math::Vector3 n;            // 外向きの法線
		Math::Vector3 tangent;      // UVのu方向
		std::array<Math::Vector3, 4> corner;
		int uAxis;           // UVに使う軸(0=x 1=y 2=z)
		int vAxis;
	};
	static const std::array<Face, 6> kFaces =
	{ {
		// +Y 上面(草)。ここだけ先頭に置く(マテリアルでまとめるため)
		{ {0,1,0}, {1,0,0},
		  { { {-0.5f, 0.5f,-0.5f}, {-0.5f, 0.5f, 0.5f}, { 0.5f, 0.5f, 0.5f}, { 0.5f, 0.5f,-0.5f} } }, 0, 2 },
		// -Y 底面
		{ {0,-1,0}, {1,0,0},
		  { { {-0.5f,-0.5f,-0.5f}, { 0.5f,-0.5f,-0.5f}, { 0.5f,-0.5f, 0.5f}, {-0.5f,-0.5f, 0.5f} } }, 0, 2 },
		// +X
		{ {1,0,0}, {0,0,1},
		  { { { 0.5f,-0.5f,-0.5f}, { 0.5f, 0.5f,-0.5f}, { 0.5f, 0.5f, 0.5f}, { 0.5f,-0.5f, 0.5f} } }, 2, 1 },
		// -X
		{ {-1,0,0}, {0,0,1},
		  { { {-0.5f,-0.5f,-0.5f}, {-0.5f,-0.5f, 0.5f}, {-0.5f, 0.5f, 0.5f}, {-0.5f, 0.5f,-0.5f} } }, 2, 1 },
		// +Z
		{ {0,0,1}, {1,0,0},
		  { { {-0.5f,-0.5f, 0.5f}, { 0.5f,-0.5f, 0.5f}, { 0.5f, 0.5f, 0.5f}, {-0.5f, 0.5f, 0.5f} } }, 0, 1 },
		// -Z
		{ {0,0,-1}, {1,0,0},
		  { { {-0.5f,-0.5f,-0.5f}, {-0.5f, 0.5f,-0.5f}, { 0.5f, 0.5f,-0.5f}, { 0.5f,-0.5f,-0.5f} } }, 0, 1 },
	} };

	const std::array axisSize = { size.x, size.y, size.z };

	std::vector<KdMeshVertex> vertices;
	std::vector<KdMeshFace>   faces;
	vertices.reserve(24);
	faces.reserve(12);

	for (const Face& f : kFaces)
	{
		const auto base = (UINT)vertices.size();

		for (int i = 0; i < 4; i++)
		{
			KdMeshVertex v;
			v.Pos = f.corner[i];
			v.Normal = f.n;
			v.Tangent = f.tangent;
			v.Color = 0xFFFFFFFF;

			// 頂点は±0.5なので、実寸を掛けてメートルに直してから割る
			const std::array local = { f.corner[i].x, f.corner[i].y, f.corner[i].z };
			v.UV =
			{
				local[f.uAxis] * axisSize[f.uAxis] / kTexMeters,
				local[f.vAxis] * axisSize[f.vAxis] / kTexMeters,
			};
			vertices.push_back(v);
		}

		faces.push_back({ base + 0, base + 1, base + 2 });
		faces.push_back({ base + 0, base + 2, base + 3 });
	}

	// マテリアルごとのまとまり。0=草(上面の2枚) 1=土(残り10枚)
	std::vector<KdMeshSubset> subsets(2);
	subsets[0].MaterialNo = 0; subsets[0].FaceStart = 0; subsets[0].FaceCount = 2;
	subsets[1].MaterialNo = 1; subsets[1].FaceStart = 2; subsets[1].FaceCount = 10;

	m_mesh = std::make_unique<KdMesh>();
	m_mesh->Create(vertices, faces, subsets, false);
}

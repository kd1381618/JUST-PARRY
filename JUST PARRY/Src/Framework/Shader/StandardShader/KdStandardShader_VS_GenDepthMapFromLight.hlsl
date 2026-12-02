#include "inc_KdStandardShader.hlsli"
#include "../inc_KdCommon.hlsli"

//================================
// 頂点シェーダ：影深度
//================================
VSOutputGenShadow main(
	float4 pos : POSITION,			// 頂点座標
	float2 uv : TEXCOORD0,			// テクスチャUV座標
	float4 color : COLOR,			// 頂点カラー
	float3 normal : NORMAL,			// 法線
	float3 tangent : TANGENT,		// 接線
	uint4 skinIndex : SKININDEX,	// スキンメッシュのボーンインデックス
	float4 skinWeight : SKINWEIGHT	// ボーンの影響度
)
{
	// スキニング---------------->
	// これが無いと、影だけがバインドポーズ(Tポーズ)で落ちる。
	// 通常描画(KdStandardShader_VS_Lit.hlsl)と同じ処理をここでもやる必要がある。
	// 法線は影の深度には使わないので、座標だけ動かせばよい
	if (g_IsSkinMeshObj)
	{
		row_major float4x4 mBones = 0;
		[unroll]
		for (int i = 0; i < 4; i++)
		{
			mBones += g_mBones[skinIndex[i]] * skinWeight[i];
		}

		pos = mul(pos, mBones);
	}
	// <----------------スキニング

	VSOutputGenShadow Out;

	// キャラクターの座標変換 : ローカル座標系 -> ワールド座標系へ変換
	Out.Pos = mul(pos, g_mWorld);
	
	// カメラの逆向きに変換 : ワールド座標系 -> ビュー座標系 -> 射影座標系へ変換
	Out.Pos = mul(Out.Pos, g_DL_mLightVP);

	// 射影行列を変換されないように保存
	Out.pPos = Out.Pos;
	
	// UV座標
	Out.UV = uv;

	Out.Color = color;

	// 出力
	return Out;
}

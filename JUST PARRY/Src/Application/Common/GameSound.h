#pragma once

// 効果音のファイルパスをここにまとめる。
namespace GameSound
{
	// ---- プレイヤー ----
	inline const char* const Jump = "Asset/Sounds/SE/Jump.wav";
	inline const char* const Parry = "Asset/Sounds/SE/Parry.wav";
	inline const char* const Hit = "Asset/Sounds/SE/Hit.wav";

	// 足音
	inline const char* const Walk  = "Asset/Sounds/SE/Walk.wav";
	inline const char* const Run   = "Asset/Sounds/SE/Run.wav";

	inline const char* const Fall = "Asset/Sounds/SE/Fall.wav";

	// ---- 敵・環境 ----
	inline const char* const Sword = "Asset/Sounds/SE/Sword.wav";
	inline const char* const Throw = "Asset/Sounds/SE/Throw.wav";
	inline const char* const Summon = "Asset/Sounds/SE/Summon.wav";
	inline const char* const Sign = "Asset/Sounds/SE/sign.wav";
	// ブレード
	inline const char* const Blade = "Asset/Sounds/SE/Blade.wav";
	// ロケット花火が飛んでいく音
	inline const char* const Rocket = "Asset/Sounds/SE/Fireworks.wav";
	// 銃声。
	inline const char* const Gun = "Asset/Sounds/SE/gun.wav";

	// ---- UI ----
	inline const char* const Slash = "Asset/Sounds/SE/Slash.wav";
	inline const char* const Underwater = "Asset/Sounds/SE/Underwater.wav";
	// 開始前のカウント
	// カーソルがボタンに乗った瞬間
	inline const char* const Button = "Asset/Sounds/SE/Button.wav";
	inline const char* const Count321 = "Asset/Sounds/SE/321.wav";
	inline const char* const CountGo = "Asset/Sounds/SE/Go.wav";

	// チェックポイント通過
	inline const char* const Checkpoint = "Asset/Sounds/SE/Checkpoint.wav";

	// ---- その他 ----
	// ゴール音
	inline const char* const Warp = "Asset/Sounds/SE/Warp.wav";
	// しぶき
	inline const char* const Splash = "Asset/Sounds/SE/Splash.wav";
	// メダル。
	inline const char* const Medal = "Asset/Sounds/SE/Medal.wav";

	// ---- BGM ----
	inline const char* const TitleBgm = "Asset/Sounds/BGM/TitleBGM.wav";
	inline const char* const GameBgm = "Asset/Sounds/BGM/GameBGM.wav";

	// ---- 音量 ----
	inline constexpr float VolFootstep = 0.35f;   
	inline constexpr float VolParry = 0.9f;    
	inline constexpr float VolJump = 0.5f;
	inline constexpr float VolEnemyDown = 2.0f;
	inline constexpr float VolPlayerDown = 0.9f;
	inline constexpr float VolSword = 3.0f;
	inline constexpr float VolThrow = 2.0f;
	inline constexpr float VolGoal = 0.9f;
	inline constexpr float VolFall = 0.8f;
	inline constexpr float VolSummon = 0.2f;
	inline constexpr float VolSlash = 0.8f;
	inline constexpr float VolUnderwater = 0.4f;
	inline constexpr float VolSign = 3.0f;
	inline constexpr float VolGun = 2.0f;
	inline constexpr float VolBlade = 1.0f;
	inline constexpr float VolRocket = 3.0f;
	// 刃の回転音を低くする。
	inline constexpr float PitchBlade = -0.4f;
	inline constexpr float VolButton = 0.5f;
	inline constexpr float VolCheckpoint = 0.9f;
	// 着地。
	inline constexpr float VolLand = 0.9f;
	inline constexpr float PitchLand = -0.5f;
	inline constexpr float VolMedal = 0.9f;
	inline constexpr float VolSplash = 0.9f;

	//3D音声の距離減衰
	inline constexpr float Distance3D = 15.0f;

	inline constexpr float VolTitleBgm = 0.20f;
	inline constexpr float VolGameBgm = 0.20f;

	// プレイヤーの死亡音は敵撃破と同じ素材を使い回す。
	inline constexpr float PitchPlayerDown = -0.4f;
}

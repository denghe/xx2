#pragma once
#include "game.h"

// code gen by gemini4 neon

namespace Test12 {

	struct Tank;
	struct Bullet;
	struct Particle;

	struct Scene : xx::SceneBase {
		static constexpr XY cArenaHalfSize{ 560.f, 300.f };
		static constexpr float cArenaWallMargin{ 44.f };

		xx::Shared<xx::Node> ui;
		xx::Shared<xx::Label> lblScore;
		xx::Camera cam;
		xx::Shaker shaker;

		float time{}, timePool{}, timeScale{ 1.f };
		std::array<int32_t, 2> scores{};

		std::array<xx::Shared<Tank>, 2> tanks;
		xx::List<xx::Shared<Bullet>> bullets;
		xx::List<xx::Shared<Particle>> particles;

		void Init();
		void ResetMatch();
		void RefreshScoreUI();
		void SpawnSparks(XY pos_, xx::RGB8 color_, int32_t count_, float speedMin_, float speedMax_, float scaleMin_, float scaleMax_, float lifeSec_);
		void DrawArena();
		void Update() override;
		void FixedUpdate();
		void Draw() override;
		void OnResize(bool modeChanged_) override;
	};

	/*****************************************************************************************/
	/*****************************************************************************************/

	struct Tank {
		// constexpr sprite dimensions from tp2
		static constexpr float cRoundBoxSize{ gg.tp2._data_pics_roundbox48.uvRect.h };
		static constexpr float cTurretSize{ gg.tp2._data_pics_circle64.uvRect.h };
		static constexpr float cBarrelHeight{ gg.tp2._data_pics_barrel32.uvRect.h };

		// tank visual geometry (logic units)
		static constexpr float cHullWidth{ 64.f };
		static constexpr float cHullHeight{ 50.f };
		static constexpr XY cHullScale{ cHullWidth / cRoundBoxSize, cHullHeight / cRoundBoxSize };

		static constexpr float cTrackWidth{ 72.f };
		static constexpr float cTrackHeight{ 14.f };
		static constexpr float cTrackOffsetY{ 23.f };
		static constexpr XY cTrackScale{ cTrackWidth / cRoundBoxSize, cTrackHeight / cRoundBoxSize };

		static constexpr float cFrontMarkWidth{ 10.f };
		static constexpr float cFrontMarkHeight{ 24.f };
		static constexpr float cFrontMarkOffsetX{ 22.f };
		static constexpr XY cFrontMarkScale{ cFrontMarkWidth / cRoundBoxSize, cFrontMarkHeight / cRoundBoxSize };

		static constexpr float cTurretScale{ 0.68f };
		static constexpr float cBarrelScale{ 0.72f };

		// black border scales (matching Test3 Draw1 / Draw2 style)
		static constexpr float cBorderWidth{ 4.f };
		static constexpr XY cBorderScale_Hull{ (cHullWidth + cBorderWidth * 2.f) / cRoundBoxSize, (cHullHeight + cBorderWidth * 2.f) / cRoundBoxSize };
		static constexpr XY cBorderScale_Track{ (cTrackWidth + cBorderWidth * 2.f) / cRoundBoxSize, (cTrackHeight + cBorderWidth * 2.f) / cRoundBoxSize };
		static constexpr float cBorderScale_Turret{ (cTurretSize * cTurretScale + cBorderWidth * 2.f) / cTurretSize };
		static constexpr float cBorderScale_Barrel{ (cBarrelHeight * cBarrelScale + cBorderWidth * 2.f) / cBarrelHeight };

		// barrel recoil distances
		static constexpr float cBarrelMinDistance{ 14.f };
		static constexpr float cBarrelMaxDistance{ 28.f };
		static constexpr float cBarrelMoveDistance{ cBarrelMaxDistance - cBarrelMinDistance };
		static constexpr float cBarrelMuzzleOffset{ 15.f };

		// combat & recoil timings (Test3 style)
		static constexpr float cShootCooldownMin{ 0.45f };
		static constexpr float cShootCooldownMax{ 0.85f };
		static constexpr float cShootStartupDuration{ 0.04f };
		static constexpr float cShootStunDuration{ 0.09f };
		static constexpr float cShootRecoveryDuration{ 0.35f };
		static constexpr float cBarrelStartupMoveStep{ cBarrelMoveDistance / (gg.cFps * cShootStartupDuration) };
		static constexpr int32_t cBarrelShootStunCount{ int32_t(gg.cFps * cShootStunDuration) };
		static constexpr float cBarrelRecoveryMoveStep{ cBarrelMoveDistance / (gg.cFps * cShootRecoveryDuration) };

		// movement, turning & durability
		static constexpr float cHitRadius{ 32.f };
		static constexpr float cMinTankSeparation{ 110.f };
		static constexpr float cMoveSpeed{ 170.f };
		static constexpr float cMoveFrameStep{ cMoveSpeed * gg.cDelta };
		static constexpr float cBodyTurnSpeed{ 3.4f };
		static constexpr float cBodyTurnFrameStep{ cBodyTurnSpeed * gg.cDelta };
		static constexpr float cTurretTurnSpeed{ 4.5f };
		static constexpr float cTurretTurnFrameStep{ cTurretTurnSpeed * gg.cDelta };
		static constexpr float cAimShootThreshold{ 0.16f };
		static constexpr float cRecoilKick{ 2.6f };
		static constexpr float cHitKnockback{ 5.5f };

		static constexpr int32_t cMaxHp{ 10 };
		static constexpr int32_t cRespawnWaitFrames{ int32_t(gg.cFps * 1.4f) };
		static constexpr int32_t cSpawnInvulnFrames{ int32_t(gg.cFps * 0.8f) };
		static constexpr float cFadeStep{ 1.f / (0.3f * gg.cFps) };
		static constexpr float cHitFlashPeak{ 2.6f };
		static constexpr float cHitFlashDecayStep{ (cHitFlashPeak - 1.f) / (0.12f * gg.cFps) };

		// identity & team colors
		int32_t teamId{};
		xx::RGB8 hullColor{};
		xx::RGB8 turretColor{};
		xx::RGB8 trackColor{ 64, 72, 82 };
		xx::RGB8 frontMarkColor{};
		xx::RGB8 bulletColor{};

		// runtime transform & status
		XY pos{}, vel{}, impulse{}, barrelPos{};
		XY targetPos{};
		float bodyRadians{};
		float turretRadians{};
		float aimErrorOffset{};
		float aimDiff{};
		float barrelDistance{ cBarrelMaxDistance };
		float nextShootTime{};
		float alpha{ 1.f };
		float colorplus{ 1.f };
		int32_t hp{ cMaxHp };
		int32_t invulnFrames{};
		bool alive{ true };
		bool shooting{};
		bool hitFlashing{};
		bool dodging{};

		// stackless coroutine states (XX_BEGIN)
		int32_t _life{}, _lifeCounter{};
		int32_t _move{}, _moveCounter{}, _moveTimeout{};
		int32_t _shoot{}, _shootCounter{};
		int32_t _hit{};

		Scene* scene{};
		xx::Weak<Tank> enemy;

		void Init(Scene* scene_, int32_t teamId_, XY spawnPos_, float facingRadians_, xx::RGB8 hullColor_, xx::RGB8 turretColor_, xx::RGB8 frontMarkColor_, xx::RGB8 bulletColor_);
		void ResetAt(XY spawnPos_, float facingRadians_);
		bool CanBeHit() const { return alive && invulnFrames <= 0; }

		void OnHit(Bullet* bullet_);
		bool TryFindDodgeTarget(XY& outTarget_) const;
		XY ChooseTacticalTarget() const;
		XY ChooseRespawnPos() const;
		void ClampAndSeparate();
		void UpdateAim();
		void MakeBullet();

		// XX_BEGIN coroutines
		void LifeStep();
		void MoveStep();
		void ShootStep();
		void HitFlashStep();

		void Update();
		void DrawBody1();
		void DrawBody2();
		void DrawTurret1();
		void DrawTurret2();
		void DrawHPBar();
	};

	/*****************************************************************************************/
	/*****************************************************************************************/

	struct Bullet {
		// constexpr prepare (Test3 style)
		static constexpr float cBodyHeight{ gg.tp2._data_pics_circle32.uvRect.h };
		static constexpr float cScale{ 0.65f };
		static constexpr float cHitRadius{ 11.f };

		// for draw black border
		static constexpr float cBorderWidth{ 4.f };
		static constexpr float cBorderScale_Body{ (cBodyHeight * cScale + cBorderWidth * 2.f) / cBodyHeight };

		static constexpr float cMaxLife{ 2.2f };
		static constexpr float cSpeed{ 480.f };
		static constexpr float cMoveFrameDistance{ cSpeed * gg.cDelta };
		static constexpr float cAlphaStep{ 1.f / (0.35f * gg.cFps) };
		static constexpr float cDampingMul{ 0.96f };

		int32_t _1{};
		int32_t teamId{};
		XY pos{}, inc{};
		float radians{};
		float deadTime{};
		float alpha{};
		xx::RGB8 baseColor{ xx::RGB8_White };
		xx::RGBA8 color{};

		Scene* scene{};
		xx::Weak<Tank> shooter;

		void Init(Tank* shooter_);
		void Step();
		int32_t Update();
		void Draw1();
		void Draw2();
	};

	/*****************************************************************************************/
	/*****************************************************************************************/

	struct Particle {
		static constexpr float cBodyHeight{ gg.tp2._data_pics_circle32.uvRect.h };
		static constexpr float cBorderWidth{ 3.f };

		int32_t _1{};
		XY pos{}, inc{};
		float scale{};
		float damping{ 0.93f };
		float alpha{ 1.f };
		float alphaStep{};
		xx::RGB8 baseColor{ xx::RGB8_White };
		xx::RGBA8 color{};

		Scene* scene{};

		void Init(Scene* scene_, XY pos_, XY inc_, float scale_, xx::RGB8 baseColor_, float lifeSec_, float damping_ = 0.93f);
		void Step();
		int32_t Update();
		void Draw1();
		void Draw2();
	};

}

#pragma once
#include "game.h"

// code gen by opus 5.5

namespace Test11 {

	struct Tank;
	struct Bullet;

	struct Scene : xx::SceneBase {
		static constexpr XY cArenaHalfSize{ 400, 210 };
		static constexpr float cArenaBorder{ 36 };

		xx::Shared<xx::Node> ui;
		xx::Weak<xx::Label> scoreLabel;
		xx::Camera cam;

		float time{}, timePool{}, timeScale{ 1 };

		xx::List<xx::Shared<Tank>> tanks;
		xx::List<xx::Shared<Bullet>> bullets;

		void Init();
		void UpdateScoreLabel();
		void Update() override;
		void FixedUpdate();
		void Draw() override;
		void OnResize(bool modeChanged_) override;
	};

	/*****************************************************************************************/
	/*****************************************************************************************/

	struct Tank {
		// constexpr prepare
		static constexpr float cBoxWidth{ gg.tp2._data_pics_roundbox48.uvRect.w };
		static constexpr float cBoxHeight{ gg.tp2._data_pics_roundbox48.uvRect.h };
		static constexpr float cTurretHeight{ gg.tp2._data_pics_circle64.uvRect.h };
		static constexpr float cBarrelWidth{ gg.tp2._data_pics_barrel32.uvRect.w };
		static constexpr float cBarrelHeight{ gg.tp2._data_pics_barrel32.uvRect.h };

		static constexpr XY cHullScale{ 1.2f, 0.9f };
		static constexpr float cTurretScale{ 0.6f };
		static constexpr XY cBarrelScale{ 0.85f, 0.6f };

		// for draw black border
		static constexpr float cBorderWidth{ 4 };
		static constexpr XY cBorderScale_Hull{ (cBoxWidth * cHullScale.x + cBorderWidth * 2) / cBoxWidth, (cBoxHeight * cHullScale.y + cBorderWidth * 2) / cBoxHeight };
		static constexpr float cBorderScale_Turret{ (cTurretHeight * cTurretScale + cBorderWidth * 2) / cTurretHeight };
		static constexpr XY cBorderScale_Barrel{ (cBarrelWidth * cBarrelScale.x + cBorderWidth * 2) / cBarrelWidth, (cBarrelHeight * cBarrelScale.y + cBorderWidth * 2) / cBarrelHeight };

		static constexpr float cBarrelMinDistance{ 16 };
		static constexpr float cBarrelMaxDistance{ 30 };
		static constexpr float cBarrelMoveDistance{ cBarrelMaxDistance - cBarrelMinDistance };

		static constexpr float cShootDelay{ 0.7f };
		static constexpr float cShootStartupDuration{ 0.04f };
		static constexpr float cShootStunDuration{ 0.08f };
		static constexpr float cShootRecoveryDuration{ 0.3f };
		static constexpr float cBarrelStartupMoveStep{ cBarrelMoveDistance / (gg.cFps * cShootStartupDuration) };
		static constexpr int32_t cBarrelShootStunCount{ int32_t(gg.cFps * cShootStunDuration) };
		static constexpr float cBarrelRecoveryMoveStep{ cBarrelMoveDistance / (gg.cFps * cShootRecoveryDuration) };

		static constexpr float cMoveSpeed{ 100 };
		static constexpr float cMoveStep{ cMoveSpeed * gg.cDelta };
		static constexpr float cBodyTurnSpeed{ 3.5f };
		static constexpr float cBodyTurnStep{ cBodyTurnSpeed * gg.cDelta };
		static constexpr float cTurretTurnSpeed{ 4.f };
		static constexpr float cTurretTurnStep{ cTurretTurnSpeed * gg.cDelta };
		static constexpr float cAimTolerance{ 0.12f };
		static constexpr float cHitRadius{ 26 };
		static constexpr float cMinTankDistance{ 80 };

		static constexpr float cMaxHp{ 100 };
		static constexpr float cHitFlashDuration{ 0.08f };
		static constexpr float cRespawnDelay{ 1 };
		static constexpr float cDeadShrinkStep{ 1.f / (0.35f * gg.cFps) };
		static constexpr float cSpawnGrowStep{ 1.f / (0.25f * gg.cFps) };

		XY pos{}, lastPos{}, inc{}, spawnPos{}, barrelPos{}, moveTargetPos{};
		float bodyRadians{}, turretRadians{};
		float scale{ 1 };
		float hp{ cMaxHp };
		int32_t kills{};
		bool dead{}, shooting{};
		float nextShootTime{};
		float moveEndTime{}, pauseEndTime{};
		float hitFlashEndTime{};
		float respawnTime{};
		float barrelDistance{ cBarrelMaxDistance };
		xx::RGBA8 color{}, bulletColor{};
		int32_t _1{}, _2{}, _2i{}, _3{};

		void MoveStep();
		void Shoot();
		void ShootStep();
		void DeadStep();
		void MakeBullet();
		bool Hit(float dmg_);

		Scene* scene{};
		xx::Weak<Tank> target;
		void Init(Scene* scene_, XY pos_, float radians_, xx::RGBA8 color_, xx::RGBA8 bulletColor_);
		void Update();
		void Draw1();
		void Draw2();
		void DrawHPBar();
	};

	/*****************************************************************************************/
	/*****************************************************************************************/

	struct Bullet {
		// constexpr prepare
		static constexpr float cBodyHeight{ gg.tp2._data_pics_circle32.uvRect.h };
		static constexpr float cBodyScale{ 0.5f };
		static constexpr float cHitRadius{ cBodyHeight * cBodyScale * 0.5f };

		// for draw black border
		static constexpr float cBorderWidth{ 3 };
		static constexpr float cBorderScale_Body{ (cBodyHeight * cBodyScale + cBorderWidth * 2) / cBodyHeight };

		static constexpr float cDamage{ 20 };
		static constexpr float cMaxLife{ 2 };
		static constexpr float cSpeed{ 320 };
		static constexpr float cMoveFrameDistance{ cSpeed * gg.cDelta };
		static constexpr float cAlphaStep{ 1. / (0.4 * gg.cFps) };
		static constexpr float cHitAlphaStep{ 1. / (0.15 * gg.cFps) };
		static constexpr float cHitScaleStep{ 1.5f / (0.15f * gg.cFps) };
		static constexpr float cDampingMul{ 0.95f };

		int32_t _1{};
		XY pos{}, inc{};
		float radians{};
		float deadTime{};
		float scale{ cBodyScale };
		float alpha{};
		bool hit{};
		xx::RGB8 baseColor{};
		xx::RGBA8 color{};

		Scene* scene{};
		xx::Weak<Tank> shooter;
		void Init(Tank* shooter_);
		void Step();
		int32_t Update();
		void Draw1();
		void Draw2();
	};

}

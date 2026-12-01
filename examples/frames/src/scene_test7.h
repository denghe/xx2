#pragma once
#include "game.h"

// code gen by gemini4 neon

namespace Test7 {

	struct Tank;
	struct Bullet;
	struct Obstacle;

	struct Scene : xx::SceneBase {
		static constexpr XY cArenaHalfSize{ 400, 210 };
		static constexpr int32_t cMaxEnemies{ 10000 };
		static constexpr int32_t cSpawnPerFrame{ 500 };

		// spatial grid for O(1) neighbor & bullet collision queries
		static constexpr float cGridCellSize{ 6.f };
		static constexpr float cGridOriginX{ -cArenaHalfSize.x - 40.f };
		static constexpr float cGridOriginY{ -cArenaHalfSize.y - 40.f };
		static constexpr int32_t cGridCols{ 148 };
		static constexpr int32_t cGridRows{ 84 };

		xx::Shared<xx::Node> ui;
		xx::Weak<xx::Label> scoreLabel1, scoreLabel2, perfLabel;
		xx::Camera cam;

		float time{}, timePool{}, timeScale{ 1 };
		float fpsTimePool{};
		int32_t fpsCount{}, lastFps{};
		int32_t blueKills{}, redKills{}, lastDrawCall{};
		int32_t _1{};

		std::array<int32_t, cGridCols * cGridRows> gridHead{};
		xx::List<Obstacle> obstacles;
		xx::List<xx::Shared<Tank>> tanks;
		xx::List<xx::Shared<Bullet>> bullets;

		void Init();
		void MakeUI();
		void SpawnStep();
		void SpawnEnemy();
		void RebuildTankGrid();
		xx::XYi PosToCell(XY p_) const;
		int32_t PosToCellIndex(XY p_) const;
		void UpdateScoreLabel();
		void UpdatePerfLabel();
		bool IsPosBlocked(XY p_, float radius_) const;
		bool IsPosTooCloseToTanks(XY p_, float minDist_) const;
		bool HasLineOfSight(XY a_, XY b_) const;
		void Update() override;
		void FixedUpdate();
		void Draw() override;
		void OnResize(bool modeChanged_) override;
	};

	/*****************************************************************************************/
	/*****************************************************************************************/

	struct Obstacle {
		static constexpr float cBoxWidth{ gg.tp2._data_pics_roundbox48.uvRect.w };
		static constexpr float cBoxHeight{ gg.tp2._data_pics_roundbox48.uvRect.h };
		static constexpr float cCornerRatio{ 10.f / 24.f };	// roundbox48 has 10px corner radius on 48px (half = 24px)
		static constexpr float cBorderWidth{ 4.f };
		static constexpr xx::RGBA8 cColor{ 125, 130, 140, 255 };
		static constexpr xx::RGBA8 cInnerColor{ 90, 95, 105, 255 };

		XY pos{}, size{}, halfSize{}, innerHalf{}, scale{}, borderScale{};
		float cornerRadius{};

		void Init(XY pos_, XY size_);
		bool ContainsCircle(XY p_, float radius_) const;
		void ResolveCircle(XY& p_, float radius_) const;
		void Draw1(xx::Camera const& cam_);
		void Draw2(xx::Camera const& cam_);
	};

	/*****************************************************************************************/
	/*****************************************************************************************/

	struct Tank {
		// 1/10 tank scale for 1000-enemy performance test
		static constexpr float cTankScale{ 0.1f };

		// constexpr prepare
		static constexpr float cBoxWidth{ gg.tp2._data_pics_roundbox48.uvRect.w };
		static constexpr float cBoxHeight{ gg.tp2._data_pics_roundbox48.uvRect.h };
		static constexpr float cTurretHeight{ gg.tp2._data_pics_circle64.uvRect.h };
		static constexpr float cBarrelWidth{ gg.tp2._data_pics_barrel32.uvRect.w };
		static constexpr float cBarrelHeight{ gg.tp2._data_pics_barrel32.uvRect.h };

		static constexpr XY cHullScale{ 1.25f * cTankScale, 0.9f * cTankScale };
		static constexpr XY cTrackScale{ 1.32f * cTankScale, 0.25f * cTankScale };
		static constexpr float cTurretScale{ 0.65f * cTankScale };
		static constexpr XY cBarrelScale{ 0.85f * cTankScale, 0.6f * cTankScale };
		static constexpr float cTrackOffsetY{ 21.f * cTankScale };

		// for draw black border
		static constexpr float cBorderWidth{ 4.f * cTankScale };
		static constexpr XY cBorderScale_Hull{ (cBoxWidth * cHullScale.x + cBorderWidth * 2) / cBoxWidth, (cBoxHeight * cHullScale.y + cBorderWidth * 2) / cBoxHeight };
		static constexpr XY cBorderScale_Track{ (cBoxWidth * cTrackScale.x + cBorderWidth * 2) / cBoxWidth, (cBoxHeight * cTrackScale.y + cBorderWidth * 2) / cBoxHeight };
		static constexpr float cBorderScale_Turret{ (cTurretHeight * cTurretScale + cBorderWidth * 2) / cTurretHeight };
		static constexpr XY cBorderScale_Barrel{ (cBarrelWidth * cBarrelScale.x + cBorderWidth * 2) / cBarrelWidth, (cBarrelHeight * cBarrelScale.y + cBorderWidth * 2) / cBarrelHeight };

		static constexpr float cBarrelMinDistance{ 16.f * cTankScale };
		static constexpr float cBarrelMaxDistance{ 30.f * cTankScale };
		static constexpr float cBarrelMoveDistance{ cBarrelMaxDistance - cBarrelMinDistance };

		static constexpr float cShootDelay{ 4.0f };
		static constexpr float cShootStartupDuration{ 0.04f };
		static constexpr float cShootStunDuration{ 0.08f };
		static constexpr float cShootRecoveryDuration{ 0.25f };
		static constexpr float cBarrelStartupMoveStep{ cBarrelMoveDistance / (gg.cFps * cShootStartupDuration) };
		static constexpr int32_t cBarrelShootStunCount{ int32_t(gg.cFps * cShootStunDuration) };
		static constexpr float cBarrelRecoveryMoveStep{ cBarrelMoveDistance / (gg.cFps * cShootRecoveryDuration) };

		static constexpr float cMoveSpeed{ 36.f };
		static constexpr float cMoveStep{ cMoveSpeed * gg.cDelta };
		static constexpr float cPlayerMoveSpeed{ 100.f };
		static constexpr float cPlayerMoveStep{ cPlayerMoveSpeed * gg.cDelta };
		static constexpr float cPlayerShootDelay{ 0.06f };
		static constexpr float cBodyTurnSpeed{ 4.5f };
		static constexpr float cBodyTurnStep{ cBodyTurnSpeed * gg.cDelta };
		static constexpr float cPlayerBodyTurnSpeed{ 10.f };
		static constexpr float cPlayerBodyTurnStep{ cPlayerBodyTurnSpeed * gg.cDelta };
		static constexpr float cTurretTurnSpeed{ 4.5f };
		static constexpr float cTurretTurnStep{ cTurretTurnSpeed * gg.cDelta };
		static constexpr float cPlayerTurretTurnSpeed{ 5.f };
		static constexpr float cPlayerTurretTurnStep{ cPlayerTurretTurnSpeed * gg.cDelta };
		static constexpr float cHitRadius{ 28.f * cTankScale };
		static constexpr float cMinTankDist{ 62.f * cTankScale };
		static constexpr float cEnemySizeMul{ 0.5f };

		static constexpr double cEnemyMaxHp{ 20.0 };
		static constexpr double cPlayerMaxHp{ 500.0 * 1000000.0 };
		static constexpr float cHitFlashDuration{ 0.08f };
		static constexpr float cRespawnDelay{ 0.8f };
		static constexpr float cDeadShrinkStep{ 1.f / (0.25f * gg.cFps) };
		static constexpr float cSpawnGrowStep{ 1.f / (0.2f * gg.cFps) };

		XY pos{}, vel{}, spawnPos{}, barrelPos{}, trackOffset{}, moveTargetPos{}, lastMousePos{};
		float bodyRadians{}, turretRadians{};
		float baseScale{ 1.f };
		float hitRadius{ cHitRadius };
		float scale{ 1.f };
		double hp{ cEnemyMaxHp };
		double maxHp{ cEnemyMaxHp };
		bool isPlayer{};
		bool mouseAim{ true };
		bool dead{};
		bool removed{};
		bool shooting{};
		float shootDelay{ cShootDelay };
		float nextShootTime{};
		float moveEndTime{};
		float pauseEndTime{};
		float hitFlashEndTime{};
		float respawnTime{};
		float barrelDistance{ cBarrelMaxDistance };
		int32_t gridNext{ -1 };

		xx::RGBA8 hullColor{ xx::RGBA8_White };
		xx::RGBA8 turretColor{ xx::RGBA8_White };
		xx::RGBA8 bulletColor{ xx::RGBA8_White };
		static constexpr xx::RGBA8 cTrackColor{ 70, 75, 85, 255 };

		int32_t _1{}, _2{}, _2i{}, _3{};
		void Step();
		void PlayerStep();
		void Shoot();
		void ShootStep();
		void DeadStep();
		void MakeBullet();
		bool Hit(float dmg_);
		void ResolveObstacles();
		void ResolveTanks();

		Scene* scene{};
		xx::Weak<Tank> target;
		void Init(Scene* scene_, XY pos_, float radians_, xx::RGBA8 hullColor_, xx::RGBA8 turretColor_, xx::RGBA8 bulletColor_, bool isPlayer_ = false, float initScale_ = 1.f);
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
		static constexpr float cBulletScale{ 0.1f };

		// for draw black border
		static constexpr float cBorderWidth{ 0.45f };
		static constexpr float cBorderScale_Body{ (cBodyHeight * cBulletScale + cBorderWidth * 2) / cBodyHeight };

		static constexpr float cHitRadius{ 1.6f };
		static constexpr float cDamage{ 20.f };
		static constexpr float cMaxLife{ 2.0f };
		static constexpr float cSpeed{ 180.f };
		static constexpr float cMoveFrameDistance{ cSpeed * gg.cDelta };
		static constexpr float cAlphaStep{ 1.f / (0.25f * gg.cFps) };
		static constexpr float cHitAlphaStep{ 1.f / (0.12f * gg.cFps) };
		static constexpr float cDampingMul{ 0.95f };

		int32_t _1{};
		XY pos{}, inc{};
		float radians{};
		float scale{ cBulletScale };
		float deadTime{};
		float alpha{};
		bool hit{};
		bool fromPlayer{};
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

}

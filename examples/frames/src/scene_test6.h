#pragma once
#include "game.h"

// code gen by gemini 4

namespace Test6 {

	struct Tank;
	struct Bullet;
	struct Obstacle;

	struct Scene : xx::SceneBase {
		static constexpr XY cArenaHalfSize{ 400, 210 };

		xx::Shared<xx::Node> ui;
		xx::Weak<xx::Label> scoreLabel1, scoreLabel2;
		xx::Camera cam;

		float time{}, timePool{}, timeScale{ 1 };

		xx::List<Obstacle> obstacles;
		xx::List<xx::Shared<Tank>> tanks;
		xx::List<xx::Shared<Bullet>> bullets;

		void Init();
		void UpdateScoreLabel();
		bool IsPosBlocked(XY p_, float radius_) const;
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
		static constexpr float cBorderWidth{ 4.f };
		static constexpr xx::RGBA8 cColor{ 125, 130, 140, 255 };
		static constexpr xx::RGBA8 cInnerColor{ 90, 95, 105, 255 };

		XY pos{}, size{}, halfSize{}, scale{}, borderScale{};

		void Init(XY pos_, XY size_);
		void Draw(xx::Camera const& cam_);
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

		static constexpr XY cHullScale{ 1.25f, 0.9f };
		static constexpr XY cTrackScale{ 1.32f, 0.25f };
		static constexpr float cTurretScale{ 0.65f };
		static constexpr XY cBarrelScale{ 0.85f, 0.6f };
		static constexpr float cTrackOffsetY{ 21.f };

		// for draw black border
		static constexpr float cBorderWidth{ 4 };
		static constexpr XY cBorderScale_Hull{ (cBoxWidth * cHullScale.x + cBorderWidth * 2) / cBoxWidth, (cBoxHeight * cHullScale.y + cBorderWidth * 2) / cBoxHeight };
		static constexpr XY cBorderScale_Track{ (cBoxWidth * cTrackScale.x + cBorderWidth * 2) / cBoxWidth, (cBoxHeight * cTrackScale.y + cBorderWidth * 2) / cBoxHeight };
		static constexpr float cBorderScale_Turret{ (cTurretHeight * cTurretScale + cBorderWidth * 2) / cTurretHeight };
		static constexpr XY cBorderScale_Barrel{ (cBarrelWidth * cBarrelScale.x + cBorderWidth * 2) / cBarrelWidth, (cBarrelHeight * cBarrelScale.y + cBorderWidth * 2) / cBarrelHeight };

		static constexpr float cBarrelMinDistance{ 16 };
		static constexpr float cBarrelMaxDistance{ 30 };
		static constexpr float cBarrelMoveDistance{ cBarrelMaxDistance - cBarrelMinDistance };

		static constexpr float cShootDelay{ 0.55f };
		static constexpr float cShootStartupDuration{ 0.04f };
		static constexpr float cShootStunDuration{ 0.08f };
		static constexpr float cShootRecoveryDuration{ 0.25f };
		static constexpr float cBarrelStartupMoveStep{ cBarrelMoveDistance / (gg.cFps * cShootStartupDuration) };
		static constexpr int32_t cBarrelShootStunCount{ int32_t(gg.cFps * cShootStunDuration) };
		static constexpr float cBarrelRecoveryMoveStep{ cBarrelMoveDistance / (gg.cFps * cShootRecoveryDuration) };

		static constexpr float cMoveSpeed{ 95.f };
		static constexpr float cMoveStep{ cMoveSpeed * gg.cDelta };
		static constexpr float cPlayerMoveSpeed{ 140.f };
		static constexpr float cPlayerMoveStep{ cPlayerMoveSpeed * gg.cDelta };
		static constexpr float cPlayerShootDelay{ 0.35f };
		static constexpr float cBodyTurnSpeed{ 3.5f };
		static constexpr float cBodyTurnStep{ cBodyTurnSpeed * gg.cDelta };
		static constexpr float cPlayerBodyTurnSpeed{ 8.f };
		static constexpr float cPlayerBodyTurnStep{ cPlayerBodyTurnSpeed * gg.cDelta };
		static constexpr float cTurretTurnSpeed{ 4.5f };
		static constexpr float cTurretTurnStep{ cTurretTurnSpeed * gg.cDelta };
		static constexpr float cPlayerTurretTurnSpeed{ 4.5f };
		static constexpr float cPlayerTurretTurnStep{ cPlayerTurretTurnSpeed * gg.cDelta };
		static constexpr float cHitRadius{ 28.f };
		static constexpr float cMinTankDist{ 90.f };

		static constexpr float cMaxHp{ 100.f };
		static constexpr float cHitFlashDuration{ 0.08f };
		static constexpr float cRespawnDelay{ 0.8f };
		static constexpr float cDeadShrinkStep{ 1.f / (0.35f * gg.cFps) };
		static constexpr float cSpawnGrowStep{ 1.f / (0.25f * gg.cFps) };

		XY pos{}, spawnPos{}, barrelPos{}, moveTargetPos{}, lastMousePos{};
		float bodyRadians{}, turretRadians{};
		float scale{ 1.f };
		float hp{ cMaxHp };
		int32_t kills{};
		bool isPlayer{};
		bool mouseAim{ true };
		bool dead{};
		bool shooting{};
		float shootDelay{ cShootDelay };
		float nextShootTime{};
		float moveEndTime{};
		float pauseEndTime{};
		float hitFlashEndTime{};
		float respawnTime{};
		float barrelDistance{ cBarrelMaxDistance };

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

		Scene* scene{};
		xx::Weak<Tank> target;
		void Init(Scene* scene_, XY pos_, float radians_, xx::RGBA8 hullColor_, xx::RGBA8 turretColor_, xx::RGBA8 bulletColor_, bool isPlayer_ = false);
		void Update();
		void Draw();
		void DrawHPBar();
	};

	/*****************************************************************************************/
	/*****************************************************************************************/

	struct Bullet {
		// constexpr prepare
		static constexpr float cBodyHeight{ gg.tp2._data_pics_circle32.uvRect.h };
		static constexpr float cBulletScale{ 0.7f };

		// for draw black border
		static constexpr float cBorderWidth{ 3 };
		static constexpr float cBorderScale_Body{ (cBodyHeight * cBulletScale + cBorderWidth * 2) / cBodyHeight };

		static constexpr float cHitRadius{ 10.f };
		static constexpr float cDamage{ 20.f };
		static constexpr float cMaxLife{ 2.5f };
		static constexpr float cSpeed{ 260.f };
		static constexpr float cMoveFrameDistance{ cSpeed * gg.cDelta };
		static constexpr float cAlphaStep{ 1.f / (0.35f * gg.cFps) };
		static constexpr float cHitAlphaStep{ 1.f / (0.15f * gg.cFps) };
		static constexpr float cDampingMul{ 0.95f };

		int32_t _1{};
		XY pos{}, inc{};
		float radians{};
		float scale{ cBulletScale };
		float deadTime{};
		float alpha{};
		bool hit{};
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

#pragma once
#include "game.h"

// code gen by gpt61

namespace Test5 {

	struct Tank;
	struct Bullet;

	struct Scene : xx::SceneBase {
		xx::Shared<xx::Node> ui;
		xx::Camera cam;

		float time{}, timePool{}, timeScale{ 1 };

		xx::Shared<Tank> tank1, tank2;
		xx::List<xx::Shared<Bullet>> bullets;

		void Init();
		void Update() override;
		void FixedUpdate();
		void Draw() override;
		void OnResize(bool modeChanged_) override;
	};

	/*****************************************************************************************/
	/*****************************************************************************************/

	struct Tank {
		static constexpr float cBodyHeight{ gg.tp2._data_pics_circle64.uvRect.h };
		static constexpr float cHullHeight{ gg.tp2._data_pics_roundbox48.uvRect.h };
		static constexpr float cBarrelHeight{ gg.tp2._data_pics_barrel32.uvRect.h };

		static constexpr float cBorderWidth{ 5 };
		static constexpr float cBorderScale_Body{ (cBodyHeight + cBorderWidth * 2) / cBodyHeight };
		static constexpr float cBorderScale_Hull{ (cHullHeight + cBorderWidth * 2) / cHullHeight };
		static constexpr float cBorderScale_Barrel{ (cBarrelHeight + cBorderWidth * 2) / cBarrelHeight };
		static constexpr float cHullScaleX{ 1.55f };
		static constexpr float cHullScaleY{ 1.f };
		static constexpr float cHullInnerScaleX{ 1.28f };
		static constexpr float cHullInnerScaleY{ 0.64f };
		static constexpr float cTurretScale{ 0.65f };
		static constexpr float cTurretTopScale{ 0.9f };
		static constexpr float cBarrelDrawScale{ 0.8f };

		static constexpr float cBarrelMinDistance{ 20 };
		static constexpr float cBarrelMaxDistance{ 40 };
		static constexpr float cBarrelMoveDistance{ cBarrelMaxDistance - cBarrelMinDistance };
		static constexpr float cShootDelay{ 0.8f };
		static constexpr float cShootStartupDuration{ 0.04f };
		static constexpr float cShootRecoveryDuration{ 0.25f };
		static constexpr float cBarrelStartupMoveStep{ cBarrelMoveDistance / (gg.cFps * cShootStartupDuration) };
		static constexpr float cBarrelRecoveryMoveStep{ cBarrelMoveDistance / (gg.cFps * cShootRecoveryDuration) };
		static constexpr float cPlayerMoveSpeed{ 220 };
		static constexpr float cAIMoveSpeed{ 90 };
		static constexpr float cPreferredDistance{ 210 };
		static constexpr float cMaxRadialSpeed{ 28 };
		static constexpr float cOrbitSpeed{ 38 };

		XY pos{}, barrelPos{};
		Tank* target{};
		xx::RGB8 bodyColor{};
		float radians{}, hullRadians{};
		float nextShootTime{};
		float barrelDistance{ cBarrelMaxDistance };
		float hitTime{ -1 };
		bool playerControlled{}, shooting{};
		int32_t _1{};

		Scene* scene{};
		void Init(Scene* scene_, XY pos_, xx::RGB8 bodyColor_);
		void Shoot();
		void ShootStep();
		void MakeBullet();
		void Update();
		void Hit();
		void Draw1();
		void Draw2();
	};

	/*****************************************************************************************/
	/*****************************************************************************************/

	struct Bullet {
		static constexpr float cBodyHeight{ gg.tp2._data_pics_circle32.uvRect.h };
		static constexpr float cBorderWidth{ 4 };
		static constexpr float cBorderScale_Body{ (cBodyHeight + cBorderWidth * 2) / cBodyHeight };
		static constexpr float cDrawScale{ 0.55f };

		static constexpr float cMaxLife{ 2 };
		static constexpr float cSpeed{ 180 };
		static constexpr float cMoveFrameDistance{ cSpeed * gg.cDelta };
		static constexpr float cAlphaStep{ 1. / (0.5 * gg.cFps) };
		static constexpr float cDampingMul{ 0.98f };

		int32_t _1{};
		XY pos{}, inc{};
		float deadTime{};
		float alpha{};
		xx::RGB8 bodyColor{};
		xx::RGBA8 color{};

		Scene* scene{};
		Tank* target{};
		void Init(Tank* shooter_);
		void Step();
		int32_t Update();
		void Draw1();
		void Draw2();
	};

}

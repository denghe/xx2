#include "pch.h"
#include "scene_test5.h"
#include "scene_mainmenu.h"

namespace Test5 {

	void Scene::Init() {
		ui.Emplace()->InitRoot(gg.scale);
		ui->Make<xx::Label>()->Init(2, gg.p7 + XY{ 24, -24 }, gg.a7, 24.f)("WASD: move   Mouse: aim   LMB / Space: fire   ESC: back");
		cam.Init(gg.scale, 2.f, 0);

		gg.SetDefaultGLClearColor({ 24, 28, 36, 255 });
		tank1.Emplace()->Init(this, { -160, 0 }, { 70, 210, 120 });
		tank2.Emplace()->Init(this, { 160, 0 }, { 100, 160, 255 });
		tank1->playerControlled = true;
		tank1->target = tank2.pointer;
		tank2->target = tank1.pointer;
	}

	void Scene::Update() {
		if (gg.keyboard[GLFW_KEY_ESCAPE](0.2f)) {
			gg.MakeScene<Scene_MainMenu>()->Init();
			return;
		}

		auto d = float(std::min((float)gg.delta, gg.cMaxDelta) * timeScale);
		timePool += d;
		while (timePool >= gg.cDelta) {
			time += gg.cDelta;
			timePool -= gg.cDelta;
			FixedUpdate();
		}
	}

	void Scene::FixedUpdate() {
		for (int32_t i = bullets.len - 1; i >= 0; --i) {
			if (bullets[i]->Update()) {
				bullets.SwapRemoveAt(i);
			}
		}
		tank1->Update();
		tank2->Update();
	}

	void Scene::Draw() {
		for (int32_t i = 0, e = bullets.len; i < e; ++i) {
			bullets[i]->Draw1();
		}
		tank1->Draw1();
		tank2->Draw1();

		for (int32_t i = 0, e = bullets.len; i < e; ++i) {
			bullets[i]->Draw2();
		}
		tank1->Draw2();
		tank2->Draw2();
		gg.DrawNode(ui);
	}

	void Scene::OnResize(bool modeChanged_) {
		ui->Resize(gg.scale);
		cam.SetBaseScale(gg.scale);
	}

	/*****************************************************************************************/
	/*****************************************************************************************/

	void Tank::Init(Scene* scene_, XY pos_, xx::RGB8 bodyColor_) {
		scene = scene_;
		pos = pos_;
		bodyColor = bodyColor_;
		nextShootTime = scene->time + 0.5f;
	}

	void Tank::Shoot() {
		_1 = 0;
		shooting = true;
		nextShootTime = scene->time + cShootDelay;
		barrelDistance = cBarrelMaxDistance;
	}

	void Tank::ShootStep() {
		XX_BEGIN(_1);

		MakeBullet();

		while (barrelDistance > cBarrelMinDistance) {
			XX_YIELD(_1);
			barrelDistance -= cBarrelStartupMoveStep;
		}
		barrelDistance = cBarrelMinDistance;

		while (barrelDistance < cBarrelMaxDistance) {
			XX_YIELD(_1);
			barrelDistance += cBarrelRecoveryMoveStep;
		}
		barrelDistance = cBarrelMaxDistance;

		shooting = false;
		XX_END(_1);
	}

	void Tank::MakeBullet() {
		scene->bullets.Emplace().Emplace()->Init(this);
	}

	void Tank::Update() {
		if (playerControlled) {
			XY moveDir{};
			if (gg.keyboard[GLFW_KEY_A] || gg.keyboard[GLFW_KEY_LEFT]) moveDir.x -= 1;
			if (gg.keyboard[GLFW_KEY_D] || gg.keyboard[GLFW_KEY_RIGHT]) moveDir.x += 1;
			if (gg.keyboard[GLFW_KEY_W] || gg.keyboard[GLFW_KEY_UP]) moveDir.y -= 1;
			if (gg.keyboard[GLFW_KEY_S] || gg.keyboard[GLFW_KEY_DOWN]) moveDir.y += 1;
			if (!moveDir.IsZero()) {
				moveDir = moveDir.Normalize();
				pos += moveDir * cPlayerMoveSpeed * gg.cDelta;
				hullRadians = std::atan2(moveDir.y, moveDir.x);
			}
		} else {
			auto d = target->pos - pos;
			auto distance = std::sqrtf(d.x * d.x + d.y * d.y);
			if (distance > 0.001f) {
				auto dir = d * (1.f / distance);
				auto tangent = XY{ -dir.y, dir.x };
				auto radialSpeed = std::clamp((distance - cPreferredDistance) * 0.35f, -cMaxRadialSpeed, cMaxRadialSpeed);
				auto moveDir = dir * radialSpeed + tangent * cOrbitSpeed;
				if (!moveDir.IsZero()) {
					moveDir = moveDir.Normalize();
					pos += moveDir * cAIMoveSpeed * gg.cDelta;
					hullRadians = std::atan2(moveDir.y, moveDir.x);
				}
			}
		}

		auto halfSize = gg.windowSize * (0.5f * scene->cam._1_scale);
		auto halfWidth = std::max(0.f, halfSize.x - 42.f);
		auto halfHeight = std::max(0.f, halfSize.y - 32.f);
		pos.x = std::clamp(pos.x, -halfWidth, halfWidth);
		pos.y = std::clamp(pos.y, -halfHeight, halfHeight);

		if (playerControlled) {
			auto aim = scene->cam.ToLogicPos(gg.mousePos) - pos;
			if (!aim.IsZero()) {
				radians = std::atan2(aim.y, aim.x);
			}
		} else {
			auto aim = target->pos - pos;
			if (!aim.IsZero()) {
				radians = std::atan2(aim.y, aim.x);
			}
		}

		if (shooting) {
			ShootStep();
		}
		if (playerControlled) {
			if ((gg.mouse[GLFW_MOUSE_BUTTON_1] || gg.keyboard[GLFW_KEY_SPACE]) && nextShootTime <= scene->time) {
				Shoot();
			}
		} else if (nextShootTime <= scene->time) {
			Shoot();
		}

		barrelPos = pos + xx::RotatePoint({ barrelDistance, 0 }, radians);
	}

	void Tank::Hit() {
		hitTime = scene->time;
	}

	void Tank::Draw1() {
		auto& cam = scene->cam;
		auto hullScale = XY{ cHullScaleX, cHullScaleY } * cam.scale;
		gg.Quad().DrawFrame(gg.tp2.pics_roundbox48, cam.ToGLPos(pos), hullScale * cBorderScale_Hull, -hullRadians, 1, xx::RGBA8_Black);
		gg.Quad().DrawFrame(gg.tp2.pics_circle64, cam.ToGLPos(pos), cTurretScale * cBorderScale_Body * cam.scale, -radians, 1, xx::RGBA8_Black);
		gg.Quad().DrawFrame(gg.tp2.pics_barrel32, cam.ToGLPos(barrelPos), cBarrelDrawScale * cBorderScale_Barrel * cam.scale, -radians, 1, xx::RGBA8_Black);
	}

	void Tank::Draw2() {
		auto& cam = scene->cam;
		auto hullScale = XY{ cHullScaleX, cHullScaleY } * cam.scale;
		auto hullInnerScale = XY{ cHullInnerScaleX, cHullInnerScaleY } * cam.scale;
		xx::RGB8 darkColor{ uint8_t(bodyColor.r * 0.35f), uint8_t(bodyColor.g * 0.35f), uint8_t(bodyColor.b * 0.35f) };
		xx::RGBA8 hullColor, turretColor, color;
		hullColor.SetPMAColor(darkColor, 1.f);
		turretColor.SetPMAColor(darkColor, 1.f);
		color.SetPMAColor(bodyColor, 1.f);
		if (hitTime >= 0.f && scene->time - hitTime < 0.12f) {
			hullColor = turretColor = color = xx::RGBA8_White;
		}
		gg.Quad().DrawFrame(gg.tp2.pics_roundbox48, cam.ToGLPos(pos), hullScale, -hullRadians, 1, hullColor);
		gg.Quad().DrawFrame(gg.tp2.pics_roundbox48, cam.ToGLPos(pos), hullInnerScale, -hullRadians, 1, color);
		gg.Quad().DrawFrame(gg.tp2.pics_circle64, cam.ToGLPos(pos), cTurretScale * cam.scale, -radians, 1, turretColor);
		gg.Quad().DrawFrame(gg.tp2.pics_circle32, cam.ToGLPos(pos), cTurretTopScale * cam.scale, -radians, 1, color);
		gg.Quad().DrawFrame(gg.tp2.pics_barrel32, cam.ToGLPos(barrelPos), cBarrelDrawScale * cam.scale, -radians, 1, color);
	}

	/*****************************************************************************************/
	/*****************************************************************************************/

	void Bullet::Init(Tank* shooter_) {
		scene = shooter_->scene;
		target = shooter_->target;
		pos = shooter_->barrelPos;
		bodyColor = shooter_->bodyColor;
		inc.x = std::cosf(shooter_->radians) * cMoveFrameDistance;
		inc.y = std::sinf(shooter_->radians) * cMoveFrameDistance;
		deadTime = scene->time + cMaxLife;
		alpha = 1.f;
		color.SetPMAColor(bodyColor, alpha);
	}

	void Bullet::Step() {
		XX_BEGIN(_1);
		while (deadTime > scene->time) {
			XX_YIELD(_1);
			pos += inc;
		}
		while (alpha > 0) {
			XX_YIELD(_1);
			inc *= cDampingMul;
			pos += inc;
			color.SetPMAColor(bodyColor, ((alpha -= cAlphaStep)));
		}
		color.SetPMAColor(bodyColor, ((alpha = 0)));
		XX_END(_1);
	}

	int32_t Bullet::Update() {
		Step();
		if (alpha == 0) {
			return true;
		}

		auto d = target->pos - pos;
		if (d.x * d.x + d.y * d.y < 32.f * 32.f) {
			target->Hit();
			return true;
		}
		return false;
	}

	void Bullet::Draw1() {
		auto& cam = scene->cam;
		gg.Quad().DrawFrame(gg.tp2.pics_circle32, cam.ToGLPos(pos), cDrawScale * cBorderScale_Body * cam.scale, 0, 1, { 0, 0, 0, color.a });
	}

	void Bullet::Draw2() {
		auto& cam = scene->cam;
		gg.Quad().DrawFrame(gg.tp2.pics_circle32, cam.ToGLPos(pos), cDrawScale * cam.scale, 0, 1, color);
	}

}

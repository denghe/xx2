#include "pch.h"
#include "scene_test11.h"
#include "scene_mainmenu.h"

namespace Test11 {

	void Scene::Init() {
		ui.Emplace()->InitRoot(gg.scale);
		{
			auto& l = ui->Make<xx::Label>();
			l->Init(2, gg.p8 + XY{ 0, -16 }, gg.a8, 34, xx::RGBA8_White).SetBorder(xx::RGBA8_Black, 2.f);
			scoreLabel = l;
		}
		ui->Make<xx::Label>()->Init(2, gg.p1 + XY{ 20, 14 }, gg.a1, 24, { 220, 225, 235, 255 }).SetBorder(xx::RGBA8_Black, 1.5f)("AI vs AI | ESC: Back");

		cam.Init(gg.scale, 2.f, 0);
		gg.SetDefaultGLClearColor({ 45, 55, 65, 255 });

		tanks.Reserve(2);
		tanks.Emplace().Emplace();
		tanks.Emplace().Emplace();
		auto& t1 = tanks[0];
		auto& t2 = tanks[1];
		t1->Init(this, { -300, 0 }, 0.f, { 90, 160, 250, 255 }, { 150, 220, 255, 255 });
		t2->Init(this, { 300, 0 }, xx::gPI, { 240, 110, 90, 255 }, { 255, 190, 110, 255 });
		t1->target = xx::WeakFromThis(t2.pointer);
		t2->target = xx::WeakFromThis(t1.pointer);

		UpdateScoreLabel();
	}

	void Scene::UpdateScoreLabel() {
		if (!scoreLabel || tanks.len < 2) return;
		scoreLabel->SetText(xx::ToString("BLUE ", tanks[0]->kills, " : ", tanks[1]->kills, " RED"));
	}

	void Scene::Update() {
		// handle inputs
		if (gg.keyboard[GLFW_KEY_ESCAPE](0.2f)) {
			gg.MakeScene<Scene_MainMenu>()->Init();
			return;
		}

		// fixed update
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
		for (int32_t i = 0, e = tanks.len; i < e; ++i) {
			tanks[i]->Update();
		}
	}

	void Scene::Draw() {
		// arena border
		gg.Line().DrawRect(cam.ToGLPos({ -cArenaHalfSize.x - cArenaBorder, cArenaHalfSize.y + cArenaBorder })
			, (cArenaHalfSize + cArenaBorder) * 2.f * cam.scale, { 120, 140, 160, 255 });

		// draw1
		for (int32_t i = 0, e = tanks.len; i < e; ++i) {
			tanks[i]->Draw1();
		}
		for (int32_t i = 0, e = bullets.len; i < e; ++i) {
			bullets[i]->Draw1();
		}
		// draw2
		for (int32_t i = 0, e = tanks.len; i < e; ++i) {
			tanks[i]->Draw2();
		}
		for (int32_t i = 0, e = bullets.len; i < e; ++i) {
			bullets[i]->Draw2();
		}
		// hp bars
		for (int32_t i = 0, e = tanks.len; i < e; ++i) {
			tanks[i]->DrawHPBar();
		}

		// ...
		gg.DrawNode(ui);
	}

	void Scene::OnResize(bool modeChanged_) {
		ui->Resize(gg.scale);
		cam.SetBaseScale(gg.scale);
	}

	/*****************************************************************************************/
	/*****************************************************************************************/

	void Tank::Init(Scene* scene_, XY pos_, float radians_, xx::RGBA8 color_, xx::RGBA8 bulletColor_) {
		scene = scene_;
		pos = lastPos = spawnPos = pos_;
		bodyRadians = turretRadians = radians_;
		color = color_;
		bulletColor = bulletColor_;
		nextShootTime = scene->time + gg.rnd.Next(0.3f, 0.8f);
		barrelPos = pos + xx::RotatePoint({ barrelDistance, 0 }, turretRadians);
	}

	void Tank::MoveStep() {
		XX_BEGIN(_1);

		for (;;) {
			// pick a random move target, prefer keeping a fighting distance to the enemy
			{
				XY p{};
				auto t = target.TryGetPointer();
				for (int32_t k = 0; k < 16; ++k) {
					p.x = gg.rnd.Next(-Scene::cArenaHalfSize.x, Scene::cArenaHalfSize.x);
					p.y = gg.rnd.Next(-Scene::cArenaHalfSize.y, Scene::cArenaHalfSize.y);
					if (!t) break;
					auto d2 = (p - t->pos).Mag2();
					if (d2 >= 160.f * 160.f && d2 <= 360.f * 360.f) break;
				}
				moveTargetPos = p;
			}
			moveEndTime = scene->time + gg.rnd.Next(1.2f, 2.5f);

			// turn & move toward moveTargetPos
			while (scene->time < moveEndTime) {
				{
					auto d = moveTargetPos - pos;
					if (d.Mag2() < 10.f * 10.f) break;
					auto r = std::atan2f(d.y, d.x);
					xx::AngleStep(bodyRadians, r, cBodyTurnStep);
					if (std::abs(xx::AngleGap(r, bodyRadians)) < 0.6f) {
						pos += xx::RotatePoint({ cMoveStep, 0 }, bodyRadians);
					}
				}
				XX_YIELD(_1);
			}

			// brief pause
			pauseEndTime = scene->time + gg.rnd.Next(0.2f, 0.6f);
			while (scene->time < pauseEndTime) {
				XX_YIELD(_1);
			}
		}

		XX_END(_1);
	}

	void Tank::Shoot() {
		// reset coroutine
		_2 = 0;
		shooting = true;
		nextShootTime = scene->time + cShootDelay + gg.rnd.Next(0.f, 0.3f);
		barrelDistance = cBarrelMaxDistance;
	}

	void Tank::ShootStep() {
		XX_BEGIN(_2);

		// shoot
		MakeBullet();

		// startup
		while (barrelDistance > cBarrelMinDistance) {
			XX_YIELD(_2);
			barrelDistance -= cBarrelStartupMoveStep;
		}
		barrelDistance = cBarrelMinDistance;

		// stun
		for (_2i = 0; _2i < cBarrelShootStunCount; ++_2i) {
			XX_YIELD(_2);
		}

		// recovery
		while (barrelDistance < cBarrelMaxDistance) {
			XX_YIELD(_2);
			barrelDistance += cBarrelRecoveryMoveStep;
		}
		barrelDistance = cBarrelMaxDistance;

		// flag restore
		shooting = false;
		XX_END(_2);
	}

	void Tank::DeadStep() {
		XX_BEGIN(_3);

		// shrink out
		while (scale > 0.f) {
			XX_YIELD(_3);
			scale -= cDeadShrinkStep;
			turretRadians += 0.12f;
		}
		scale = 0.f;

		// wait before respawn
		respawnTime = scene->time + cRespawnDelay;
		while (scene->time < respawnTime) {
			XX_YIELD(_3);
		}

		// respawn
		pos = lastPos = spawnPos;
		inc = {};
		hp = cMaxHp;
		shooting = false;
		barrelDistance = cBarrelMaxDistance;
		hitFlashEndTime = 0.f;
		nextShootTime = scene->time + cShootDelay;
		_1 = 0;
		_2 = 0;
		if (auto t = target.TryGetPointer()) {
			auto d = t->pos - pos;
			bodyRadians = turretRadians = std::atan2f(d.y, d.x);
		}

		// pop in
		while (scale < 1.f) {
			XX_YIELD(_3);
			scale += cSpawnGrowStep;
		}
		scale = 1.f;
		dead = false;

		XX_END(_3);
	}

	void Tank::MakeBullet() {
		scene->bullets.Emplace().Emplace()->Init(this);
	}

	bool Tank::Hit(float dmg_) {
		if (dead) return false;
		hp = std::max(0.f, hp - dmg_);
		hitFlashEndTime = scene->time + cHitFlashDuration;
		if (hp <= 0.f) {
			dead = true;
			shooting = false;
			_3 = 0;
			return true;
		}
		return false;
	}

	void Tank::Update() {
		if (dead) {
			DeadStep();
			barrelPos = pos + xx::RotatePoint({ barrelDistance * scale, 0 }, turretRadians);
			return;
		}

		lastPos = pos;
		MoveStep();

		// keep distance from enemy & stay inside arena
		auto t = target.TryGetPointer();
		if (t && !t->dead) {
			auto d = pos - t->pos;
			auto mag2 = d.Mag2();
			if (mag2 < cMinTankDistance * cMinTankDistance && mag2 > 1e-6f) {
				pos = t->pos + d / std::sqrtf(mag2) * cMinTankDistance;
			}
		}
		pos.x = std::clamp(pos.x, -Scene::cArenaHalfSize.x, Scene::cArenaHalfSize.x);
		pos.y = std::clamp(pos.y, -Scene::cArenaHalfSize.y, Scene::cArenaHalfSize.y);
		inc = pos - lastPos;

		// aim turret with lead ( predict enemy pos by bullet flight frames ), shoot when aimed
		if (t && !t->dead) {
			auto d = t->pos - pos;
			auto frames = std::sqrtf(d.Mag2()) / Bullet::cMoveFrameDistance;
			auto ad = t->pos + t->inc * frames - pos;
			auto r = std::atan2f(ad.y, ad.x);
			xx::AngleStep(turretRadians, r, cTurretTurnStep);
			if (!shooting && nextShootTime <= scene->time
				&& std::abs(xx::AngleGap(r, turretRadians)) < cAimTolerance) {
				Shoot();
			}
		}

		if (shooting) {
			ShootStep();
		}

		// calculate barrel's pos by turretRadians
		barrelPos = pos + xx::RotatePoint({ barrelDistance, 0 }, turretRadians);
	}

	void Tank::Draw1() {
		if (scale <= 0.f) return;
		auto& cam = scene->cam;
		auto s = scale * cam.scale;
		// draw black border
		gg.Quad().DrawFrame(gg.tp2.pics_roundbox48, cam.ToGLPos(pos), cBorderScale_Hull * s, -bodyRadians, 1, xx::RGBA8_Black);
		gg.Quad().DrawFrame(gg.tp2.pics_circle64, cam.ToGLPos(pos), cBorderScale_Turret * s, -turretRadians, 1, xx::RGBA8_Black);
		gg.Quad().DrawFrame(gg.tp2.pics_barrel32, cam.ToGLPos(barrelPos), cBorderScale_Barrel * s, -turretRadians, 1, xx::RGBA8_Black);
	}

	void Tank::Draw2() {
		if (scale <= 0.f) return;
		auto& cam = scene->cam;
		auto s = scale * cam.scale;
		auto flashing = hitFlashEndTime > scene->time;
		xx::RGBA8 hc{ uint8_t(color.r * 0.6f), uint8_t(color.g * 0.6f), uint8_t(color.b * 0.6f), 255 };
		auto tc = color;
		if (flashing) {
			hc = tc = xx::RGBA8_White;
		}
		// draw shape
		gg.Quad().DrawFrame(gg.tp2.pics_roundbox48, cam.ToGLPos(pos), cHullScale * s, -bodyRadians, 1, hc);
		gg.Quad().DrawFrame(gg.tp2.pics_circle64, cam.ToGLPos(pos), cTurretScale * s, -turretRadians, 1, tc);
		gg.Quad().DrawFrame(gg.tp2.pics_barrel32, cam.ToGLPos(barrelPos), cBarrelScale * s, -turretRadians, 1, tc);
	}

	void Tank::DrawHPBar() {
		if (dead) return;
		auto& cam = scene->cam;
		static constexpr XY cBarSize{ 56.f, 8.f };
		gg.HPBar().Alloc()->Fill(
			cam.ToGLPos(pos + XY{ -cBarSize.x * 0.5f, -38.f })
			, cBarSize * cam.scale
			, xx::RGBA8_Black
			, { 30, 30, 30, 220 }
			, color
			, hp / cMaxHp
		);
	}

	/*****************************************************************************************/
	/*****************************************************************************************/

	void Bullet::Init(Tank* shooter_) {
		scene = shooter_->scene;
		shooter = xx::WeakFromThis(shooter_);
		radians = shooter_->turretRadians;
		pos = shooter_->pos + xx::RotatePoint({ Tank::cBarrelMaxDistance, 0 }, radians);
		inc.x = std::cosf(radians) * cMoveFrameDistance;
		inc.y = std::sinf(radians) * cMoveFrameDistance;
		deadTime = scene->time + cMaxLife;
		alpha = 1.f;
		baseColor = { shooter_->bulletColor.r, shooter_->bulletColor.g, shooter_->bulletColor.b };
		color.SetPMAColor(baseColor, alpha);
	}

	void Bullet::Step() {
		XX_BEGIN(_1);

		while (deadTime > scene->time) {
			XX_YIELD(_1);
			pos += inc;

			// check tank collision
			{
				auto shooterPtr = shooter.TryGetPointer();
				for (int32_t i = 0, e = scene->tanks.len; i < e; ++i) {
					auto& t = scene->tanks[i];
					if (t.pointer == shooterPtr || t->dead) continue;
					if ((pos - t->pos).Mag2() <= (Tank::cHitRadius + cHitRadius) * (Tank::cHitRadius + cHitRadius)) {
						if (t->Hit(cDamage)) {
							if (shooterPtr) {
								++shooterPtr->kills;
							}
							scene->UpdateScoreLabel();
						}
						hit = true;
						break;
					}
				}
			}
			if (hit) break;

			// arena bounds
			if (std::abs(pos.x) > Scene::cArenaHalfSize.x + Scene::cArenaBorder
				|| std::abs(pos.y) > Scene::cArenaHalfSize.y + Scene::cArenaBorder) {
				break;
			}
		}

		if (hit) {
			// explode: grow & fade
			while (alpha > 0) {
				XX_YIELD(_1);
				scale += cHitScaleStep;
				alpha = std::max(0.f, alpha - cHitAlphaStep);
				color.SetPMAColor(xx::RGB8_White, alpha);
			}
		}
		else {
			// slow down & fade
			while (alpha > 0) {
				XX_YIELD(_1);
				inc *= cDampingMul;
				pos += inc;
				alpha = std::max(0.f, alpha - cAlphaStep);
				color.SetPMAColor(baseColor, alpha);
			}
		}

		color.SetPMAColor(baseColor, ((alpha = 0)));
		XX_END(_1);
	}

	int32_t Bullet::Update() {
		Step();
		return alpha == 0;
	}

	void Bullet::Draw1() {
		auto& cam = scene->cam;
		// draw black border
		gg.Quad().DrawFrame(gg.tp2.pics_circle32, cam.ToGLPos(pos)
			, cBorderScale_Body * (scale / cBodyScale) * cam.scale, -radians, 1, { 0, 0, 0, color.a });
	}

	void Bullet::Draw2() {
		auto& cam = scene->cam;
		// draw shape
		gg.Quad().DrawFrame(gg.tp2.pics_circle32, cam.ToGLPos(pos)
			, scale * cam.scale, -radians, 1, color);
	}

}

#include "pch.h"
#include "scene_test6.h"
#include "scene_mainmenu.h"

// code gen by gemini 4

namespace Test6 {

	namespace {
		bool StepAngle(float& cur_, float tar_, float step_) {
			auto gap = xx::AngleGap(tar_, cur_);
			if (std::abs(gap) <= step_) {
				cur_ = tar_;
				return true;
			}
			cur_ += (gap < 0 ? step_ : -step_);
			if (cur_ > xx::gPI) cur_ -= xx::g2PI;
			else if (cur_ < xx::gNPI) cur_ += xx::g2PI;
			return false;
		}

		bool SegmentIntersectsAABB(XY a_, XY b_, XY minXY_, XY maxXY_) {
			float tMin = 0.f, tMax = 1.f;
			XY d = b_ - a_;
			for (int axis = 0; axis < 2; ++axis) {
				float p = axis == 0 ? a_.x : a_.y;
				float delta = axis == 0 ? d.x : d.y;
				float bMin = axis == 0 ? minXY_.x : minXY_.y;
				float bMax = axis == 0 ? maxXY_.x : maxXY_.y;
				if (std::abs(delta) < 1e-6f) {
					if (p < bMin || p > bMax) return false;
				}
				else {
					float inv = 1.f / delta;
					float t1 = (bMin - p) * inv;
					float t2 = (bMax - p) * inv;
					if (t1 > t2) std::swap(t1, t2);
					tMin = std::max(tMin, t1);
					tMax = std::min(tMax, t2);
					if (tMin > tMax) return false;
				}
			}
			return true;
		}
	}

	void Scene::Init() {
		ui.Emplace()->InitRoot(gg.scale);
		{
			auto& l1 = ui->Make<xx::Label>();
			l1->Init(2, gg.p8 + XY{ -36, -16 }, gg.a9, 34, { 115, 185, 255, 255 }).SetBorder(xx::RGBA8_Black, 2.f);
			scoreLabel1 = l1;
		}
		ui->Make<xx::Label>()->Init(2, gg.p8 + XY{ 0, -18 }, gg.a8, 28, xx::RGBA8_White).SetBorder(xx::RGBA8_Black, 2.f)("VS");
		{
			auto& l2 = ui->Make<xx::Label>();
			l2->Init(2, gg.p8 + XY{ 36, -16 }, gg.a7, 34, { 255, 135, 105, 255 }).SetBorder(xx::RGBA8_Black, 2.f);
			scoreLabel2 = l2;
		}
		ui->Make<xx::Label>()->Init(2, gg.p1 + XY{ 20, 14 }, gg.a1, 24, { 220, 225, 235, 255 }).SetBorder(xx::RGBA8_Black, 1.5f)("WASD / Arrows: Move | Mouse / Q,E: Aim | Click / Space: Shoot | ESC: Back");

		cam.Init(gg.scale, 2.f, 0);
		gg.SetDefaultGLClearColor({ 45, 55, 65, 255 });

		// roadblocks
		obstacles.Reserve(6);
		obstacles.Emplace().Init({ 0, -95 }, { 54, 72 });
		obstacles.Emplace().Init({ 0, 95 }, { 54, 72 });
		obstacles.Emplace().Init({ -165, -80 }, { 72, 46 });
		obstacles.Emplace().Init({ -165, 80 }, { 72, 46 });
		obstacles.Emplace().Init({ 165, -80 }, { 72, 46 });
		obstacles.Emplace().Init({ 165, 80 }, { 72, 46 });

		tanks.Reserve(2);
		tanks.Emplace().Emplace();
		tanks.Emplace().Emplace();
		auto& t1 = tanks[0];
		auto& t2 = tanks[1];

		t1->Init(this, { -310, 0 }, 0.f, { 70, 145, 245, 255 }, { 115, 185, 255, 255 }, { 150, 220, 255, 255 }, true);
		t2->Init(this, { 310, 0 }, xx::gPI, { 235, 90, 70, 255 }, { 255, 135, 105, 255 }, { 255, 185, 110, 255 }, false);

		t1->target = xx::WeakFromThis(t2.pointer);
		t2->target = xx::WeakFromThis(t1.pointer);

		UpdateScoreLabel();
	}

	void Scene::UpdateScoreLabel() {
		if (scoreLabel1 && tanks.len >= 1) {
			scoreLabel1->SetText(xx::ToString("BLUE Kills: ", tanks[0]->kills));
		}
		if (scoreLabel2 && tanks.len >= 2) {
			scoreLabel2->SetText(xx::ToString("RED Kills: ", tanks[1]->kills));
		}
	}

	bool Scene::IsPosBlocked(XY p_, float radius_) const {
		auto r2 = radius_ * radius_;
		for (int32_t i = 0, e = obstacles.len; i < e; ++i) {
			auto& obs = obstacles[i];
			XY np{
				std::clamp(p_.x, obs.pos.x - obs.halfSize.x, obs.pos.x + obs.halfSize.x),
				std::clamp(p_.y, obs.pos.y - obs.halfSize.y, obs.pos.y + obs.halfSize.y)
			};
			if ((p_ - np).Mag2() < r2) {
				return true;
			}
		}
		return false;
	}

	bool Scene::HasLineOfSight(XY a_, XY b_) const {
		for (int32_t i = 0, e = obstacles.len; i < e; ++i) {
			auto& obs = obstacles[i];
			auto pad = obs.halfSize + XY{ Bullet::cHitRadius, Bullet::cHitRadius };
			if (SegmentIntersectsAABB(a_, b_, obs.pos - pad, obs.pos + pad)) {
				return false;
			}
		}
		return true;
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
		// draw arena border
		gg.Line().DrawRect(cam.ToGLPos({ -cArenaHalfSize.x - 36.f, cArenaHalfSize.y + 36.f })
			, (cArenaHalfSize + 36.f) * 2.f * cam.scale, { 120, 140, 160, 255 });

		for (int32_t i = 0, e = obstacles.len; i < e; ++i) {
			obstacles[i].Draw(cam);
		}
		for (int32_t i = 0, e = tanks.len; i < e; ++i) {
			tanks[i]->Draw();
		}
		for (int32_t i = 0, e = bullets.len; i < e; ++i) {
			bullets[i]->Draw1();
		}
		for (int32_t i = 0, e = bullets.len; i < e; ++i) {
			bullets[i]->Draw2();
		}

		// draw hp bars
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

	void Obstacle::Init(XY pos_, XY size_) {
		pos = pos_;
		size = size_;
		halfSize = size_ * 0.5f;
		scale = { size_.x / cBoxWidth, size_.y / cBoxHeight };
		borderScale = { (size_.x + cBorderWidth * 2) / cBoxWidth, (size_.y + cBorderWidth * 2) / cBoxHeight };
	}

	void Obstacle::Draw(xx::Camera const& cam_) {
		gg.Quad().DrawFrame(gg.tp2.pics_roundbox48, cam_.ToGLPos(pos), borderScale * cam_.scale, 0.f, 1.f, xx::RGBA8_Black);
		gg.Quad().DrawFrame(gg.tp2.pics_roundbox48, cam_.ToGLPos(pos), scale * cam_.scale, 0.f, 1.f, cColor);
		gg.Quad().DrawFrame(gg.tp2.pics_roundbox48, cam_.ToGLPos(pos), scale * 0.78f * cam_.scale, 0.f, 1.f, cInnerColor);
	}

	/*****************************************************************************************/
	/*****************************************************************************************/

	void Tank::Init(Scene* scene_, XY pos_, float radians_, xx::RGBA8 hullColor_, xx::RGBA8 turretColor_, xx::RGBA8 bulletColor_, bool isPlayer_) {
		scene = scene_;
		pos = pos_;
		spawnPos = pos_;
		bodyRadians = radians_;
		turretRadians = radians_;
		hullColor = hullColor_;
		turretColor = turretColor_;
		bulletColor = bulletColor_;
		isPlayer = isPlayer_;
		lastMousePos = gg.mousePos;
		shootDelay = isPlayer ? cPlayerShootDelay : cShootDelay;
		nextShootTime = isPlayer ? 0.f : (scene->time + gg.rnd.Next(0.2f, 0.5f));
		barrelPos = pos + xx::RotatePoint({ barrelDistance, 0 }, turretRadians);
	}

	void Tank::Step() {
		XX_BEGIN(_1);

		for (;;) {
			// pick a move target away from enemy & outside obstacles
			{
				XY candidate{};
				for (int32_t k = 0; k < 16; ++k) {
					candidate.x = gg.rnd.Next(-Scene::cArenaHalfSize.x, Scene::cArenaHalfSize.x);
					candidate.y = gg.rnd.Next(-Scene::cArenaHalfSize.y, Scene::cArenaHalfSize.y);
					if (scene->IsPosBlocked(candidate, cHitRadius + 10.f)) continue;
					if (!target || (candidate - target->pos).Mag2() >= 180.f * 180.f) {
						break;
					}
				}
				moveTargetPos = candidate;
			}
			moveEndTime = scene->time + gg.rnd.Next(1.0f, 2.2f);

			// move toward moveTargetPos
			while (scene->time < moveEndTime) {
				{
					auto d = moveTargetPos - pos;
					if (d.Mag2() < 12.f * 12.f) break;
					auto targetBodyRadians = std::atan2f(d.y, d.x);
					StepAngle(bodyRadians, targetBodyRadians, cBodyTurnStep);
					if (std::abs(xx::AngleGap(targetBodyRadians, bodyRadians)) < 0.8f) {
						auto prevPos = pos;
						auto nextPos = pos + xx::RotatePoint({ cMoveStep, 0 }, bodyRadians);
						if (!target || target->dead || (nextPos - target->pos).Mag2() >= cMinTankDist * cMinTankDist) {
							pos = nextPos;
							ResolveObstacles();
							if ((pos - prevPos).Mag2() < (cMoveStep * 0.35f) * (cMoveStep * 0.35f)) {
								break;
							}
						}
						else {
							break;
						}
					}
				}
				XX_YIELD(_1);
			}

			// brief pause
			pauseEndTime = scene->time + gg.rnd.Next(0.2f, 0.45f);
			while (scene->time < pauseEndTime) {
				XX_YIELD(_1);
			}
		}

		XX_END(_1);
	}

	void Tank::PlayerStep() {
		XX_BEGIN(_1);

		for (;;) {
			// movement (WASD or Arrow keys)
			{
				XY moveDir{};
				if (gg.keyboard[GLFW_KEY_A] || gg.keyboard[GLFW_KEY_LEFT]) moveDir.x -= 1.f;
				if (gg.keyboard[GLFW_KEY_D] || gg.keyboard[GLFW_KEY_RIGHT]) moveDir.x += 1.f;
				if (gg.keyboard[GLFW_KEY_W] || gg.keyboard[GLFW_KEY_UP]) moveDir.y -= 1.f;
				if (gg.keyboard[GLFW_KEY_S] || gg.keyboard[GLFW_KEY_DOWN]) moveDir.y += 1.f;

				if (!moveDir.IsZeroSimple()) {
					auto targetBodyRadians = std::atan2f(moveDir.y, moveDir.x);
					StepAngle(bodyRadians, targetBodyRadians, cPlayerBodyTurnStep);
					auto nextPos = pos + moveDir.Normalize() * cPlayerMoveStep;
					if (!target || target->dead
						|| (nextPos - target->pos).Mag2() >= cMinTankDist * cMinTankDist
						|| (nextPos - target->pos).Mag2() > (pos - target->pos).Mag2()) {
						pos = nextPos;
					}
				}
			}

			// turret aim (mouse or Q/E)
			if (gg.mousePos != lastMousePos || gg.mouse[GLFW_MOUSE_BUTTON_1]) {
				mouseAim = true;
				lastMousePos = gg.mousePos;
			}
			if (gg.keyboard[GLFW_KEY_Q]) {
				mouseAim = false;
				turretRadians -= cPlayerTurretTurnStep;
				if (turretRadians < xx::gNPI) turretRadians += xx::g2PI;
			}
			if (gg.keyboard[GLFW_KEY_E]) {
				mouseAim = false;
				turretRadians += cPlayerTurretTurnStep;
				if (turretRadians > xx::gPI) turretRadians -= xx::g2PI;
			}
			if (mouseAim) {
				auto d = scene->cam.ToLogicPos(gg.mousePos) - pos;
				if (!d.IsZero()) {
					turretRadians = std::atan2f(d.y, d.x);
				}
			}

			// shoot (Left Mouse / Space / J)
			if ((gg.mouse[GLFW_MOUSE_BUTTON_1] || gg.keyboard[GLFW_KEY_SPACE] || gg.keyboard[GLFW_KEY_J])
				&& !shooting && nextShootTime <= scene->time) {
				Shoot();
			}

			XX_YIELD(_1);
		}

		XX_END(_1);
	}

	void Tank::Shoot() {
		// reset coroutine
		_2 = 0;
		shooting = true;
		nextShootTime = scene->time + shootDelay + (isPlayer ? 0.f : gg.rnd.Next(0.f, 0.25f));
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

		// choose safe respawn pos
		pos = spawnPos;
		if (target && (pos - target->pos).Mag2() < 200.f * 200.f) {
			pos = -target->pos;
			pos.x = std::clamp(pos.x, -Scene::cArenaHalfSize.x, Scene::cArenaHalfSize.x);
			pos.y = std::clamp(pos.y, -Scene::cArenaHalfSize.y, Scene::cArenaHalfSize.y);
		}
		ResolveObstacles();
		hp = cMaxHp;
		shooting = false;
		barrelDistance = cBarrelMaxDistance;
		hitFlashEndTime = 0.f;
		_1 = 0;
		_2 = 0;
		if (target) {
			auto d = target->pos - pos;
			bodyRadians = turretRadians = std::atan2f(d.y, d.x);
		}

		// pop in
		while (scale < 1.f) {
			XX_YIELD(_3);
			scale += cSpawnGrowStep;
		}
		scale = 1.f;
		dead = false;
		_3 = 0;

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

	void Tank::ResolveObstacles() {
		for (int32_t i = 0, e = scene->obstacles.len; i < e; ++i) {
			auto& obs = scene->obstacles[i];
			XY np{
				std::clamp(pos.x, obs.pos.x - obs.halfSize.x, obs.pos.x + obs.halfSize.x),
				std::clamp(pos.y, obs.pos.y - obs.halfSize.y, obs.pos.y + obs.halfSize.y)
			};
			auto d = pos - np;
			auto mag2 = d.Mag2();
			if (mag2 < cHitRadius * cHitRadius) {
				if (mag2 > 1e-6f) {
					auto mag = std::sqrtf(mag2);
					pos += d / mag * (cHitRadius - mag);
				}
				else {
					float dx = obs.halfSize.x - std::abs(pos.x - obs.pos.x);
					float dy = obs.halfSize.y - std::abs(pos.y - obs.pos.y);
					if (dx < dy) {
						pos.x += (pos.x >= obs.pos.x ? dx + cHitRadius : -(dx + cHitRadius));
					}
					else {
						pos.y += (pos.y >= obs.pos.y ? dy + cHitRadius : -(dy + cHitRadius));
					}
				}
			}
		}
	}

	void Tank::Update() {
		if (dead) {
			DeadStep();
			barrelPos = pos + xx::RotatePoint({ barrelDistance * scale, 0 }, turretRadians);
			return;
		}

		if (isPlayer) {
			PlayerStep();
		}
		else {
			Step();

			// aim turret at target & shoot when line of sight is clear
			if (target && !target->dead) {
				auto d = target->pos - pos;
				auto targetTurretRadians = std::atan2f(d.y, d.x);
				StepAngle(turretRadians, targetTurretRadians, cTurretTurnStep);
				if (!shooting && nextShootTime <= scene->time
					&& std::abs(xx::AngleGap(targetTurretRadians, turretRadians)) < 0.15f
					&& scene->HasLineOfSight(pos, target->pos)) {
					Shoot();
				}
			}
		}

		if (shooting) {
			ShootStep();
		}

		// resolve collisions & clamp inside arena
		ResolveObstacles();
		pos.x = std::clamp(pos.x, -Scene::cArenaHalfSize.x, Scene::cArenaHalfSize.x);
		pos.y = std::clamp(pos.y, -Scene::cArenaHalfSize.y, Scene::cArenaHalfSize.y);

		// calculate barrel's pos by turretRadians
		barrelPos = pos + xx::RotatePoint({ barrelDistance * scale, 0 }, turretRadians);
	}

	void Tank::Draw() {
		if (scale <= 0.f) return;
		auto& cam = scene->cam;
		auto trackOffset = xx::RotatePoint({ 0, cTrackOffsetY * scale }, bodyRadians);
		// draw black border
		gg.Quad().DrawFrame(gg.tp2.pics_roundbox48, cam.ToGLPos(pos - trackOffset), cBorderScale_Track * scale * cam.scale, -bodyRadians, 1, xx::RGBA8_Black);
		gg.Quad().DrawFrame(gg.tp2.pics_roundbox48, cam.ToGLPos(pos + trackOffset), cBorderScale_Track * scale * cam.scale, -bodyRadians, 1, xx::RGBA8_Black);
		gg.Quad().DrawFrame(gg.tp2.pics_roundbox48, cam.ToGLPos(pos), cBorderScale_Hull * scale * cam.scale, -bodyRadians, 1, xx::RGBA8_Black);
		gg.Quad().DrawFrame(gg.tp2.pics_circle64, cam.ToGLPos(pos), cBorderScale_Turret * scale * cam.scale, -turretRadians, 1, xx::RGBA8_Black);
		gg.Quad().DrawFrame(gg.tp2.pics_barrel32, cam.ToGLPos(barrelPos), cBorderScale_Barrel * scale * cam.scale, -turretRadians, 1, xx::RGBA8_Black);
		auto flashing = hitFlashEndTime > scene->time;
		auto hc = flashing ? xx::RGBA8_White : hullColor;
		auto tc = flashing ? xx::RGBA8_White : turretColor;
		auto trc = flashing ? xx::RGBA8_White : cTrackColor;
		// draw shape
		gg.Quad().DrawFrame(gg.tp2.pics_roundbox48, cam.ToGLPos(pos - trackOffset), cTrackScale * scale * cam.scale, -bodyRadians, 1, trc);
		gg.Quad().DrawFrame(gg.tp2.pics_roundbox48, cam.ToGLPos(pos + trackOffset), cTrackScale * scale * cam.scale, -bodyRadians, 1, trc);
		gg.Quad().DrawFrame(gg.tp2.pics_roundbox48, cam.ToGLPos(pos), cHullScale * scale * cam.scale, -bodyRadians, 1, hc);
		gg.Quad().DrawFrame(gg.tp2.pics_circle64, cam.ToGLPos(pos), cTurretScale * scale * cam.scale, -turretRadians, 1, tc);
		gg.Quad().DrawFrame(gg.tp2.pics_barrel32, cam.ToGLPos(barrelPos), cBarrelScale * scale * cam.scale, -turretRadians, 1, tc);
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
			, hullColor
			, hp / cMaxHp
		);
	}

	/*****************************************************************************************/
	/*****************************************************************************************/

	void Bullet::Init(Tank* shooter_) {
		scene = shooter_->scene;
		shooter = xx::WeakFromThis(shooter_);
		pos = shooter_->barrelPos;
		radians = shooter_->turretRadians;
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

			// check obstacle collision
			for (int32_t i = 0, e = scene->obstacles.len; i < e; ++i) {
				auto& obs = scene->obstacles[i];
				XY np{
					std::clamp(pos.x, obs.pos.x - obs.halfSize.x, obs.pos.x + obs.halfSize.x),
					std::clamp(pos.y, obs.pos.y - obs.halfSize.y, obs.pos.y + obs.halfSize.y)
				};
				if ((pos - np).Mag2() <= cHitRadius * cHitRadius) {
					hit = true;
					break;
				}
			}
			if (hit) break;

			// check tank collision
			auto shooterPtr = shooter.TryGetPointer();
			for (int32_t i = 0, e = scene->tanks.len; i < e; ++i) {
				auto& t = scene->tanks[i];
				if (t.pointer == shooterPtr || t->dead) continue;
				if ((pos - t->pos).Mag2() <= (Tank::cHitRadius + cHitRadius) * (Tank::cHitRadius + cHitRadius)) {
					if (t->Hit(cDamage)) {
						if (auto s = shooter.Lock()) {
							++s->kills;
						}
						scene->UpdateScoreLabel();
					}
					hit = true;
					break;
				}
			}
			if (hit) break;

			// arena bounds
			if (std::abs(pos.x) > Scene::cArenaHalfSize.x + 36.f
				|| std::abs(pos.y) > Scene::cArenaHalfSize.y + 36.f) {
				break;
			}
		}

		if (hit) {
			while (alpha > 0) {
				XX_YIELD(_1);
				scale += 0.08f;
				alpha = std::max(0.f, alpha - cHitAlphaStep);
				color.SetPMAColor(xx::RGB8_White, alpha);
			}
		}
		else {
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
			, cBorderScale_Body * (scale / cBulletScale) * cam.scale, -radians, 1, { 0, 0, 0, color.a });
	}

	void Bullet::Draw2() {
		auto& cam = scene->cam;
		// draw shape
		gg.Quad().DrawFrame(gg.tp2.pics_circle32, cam.ToGLPos(pos)
			, scale * cam.scale, -radians, 1, color);
	}

}

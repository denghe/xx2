#include "pch.h"
#include "scene_test7.h"
#include "scene_mainmenu.h"

namespace Test7 {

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

		// predict intercept position for a projectile of speed s_ fired from shooterPos_
		XY CalcLeadPos(XY shooterPos_, XY targetPos_, XY targetVel_, float bulletSpeed_, float maxTime_) {
			XY p = targetPos_ - shooterPos_;
			float a = targetVel_.Mag2() - bulletSpeed_ * bulletSpeed_;
			float b = 2.f * (p.x * targetVel_.x + p.y * targetVel_.y);
			float c = p.Mag2();

			float t = 0.f;
			if (std::abs(a) < 1e-4f) {
				if (b < -1e-4f) {
					t = -c / b;
				}
			}
			else {
				float disc = b * b - 4.f * a * c;
				if (disc >= 0.f) {
					float sq = std::sqrtf(disc);
					float t1 = (-b - sq) / (2.f * a);
					float t2 = (-b + sq) / (2.f * a);
					if (t1 > 0.f && t2 > 0.f) t = std::min(t1, t2);
					else if (t1 > 0.f) t = t1;
					else if (t2 > 0.f) t = t2;
				}
			}

			t = std::clamp(t, 0.f, maxTime_);
			XY aimPos = targetPos_ + targetVel_ * t;
			aimPos.x = std::clamp(aimPos.x, -Scene::cArenaHalfSize.x, Scene::cArenaHalfSize.x);
			aimPos.y = std::clamp(aimPos.y, -Scene::cArenaHalfSize.y, Scene::cArenaHalfSize.y);
			return aimPos;
		}
	}

	void Scene::MakeUI() {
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
		{
			auto& lp = ui->Make<xx::Label>();
			lp->Init(2, gg.p9 + XY{ -20, -16 }, gg.a9, 24, { 160, 255, 170, 255 }).SetBorder(xx::RGBA8_Black, 1.5f);
			perfLabel = lp;
		}
		ui->Make<xx::Label>()->Init(2, gg.p1 + XY{ 20, 14 }, gg.a1, 24, { 220, 225, 235, 255 }).SetBorder(xx::RGBA8_Black, 1.5f)("WASD / Arrows: Move | Mouse / Q,E: Aim | Click / Space: Shoot | ESC: Back");

		UpdateScoreLabel();
		UpdatePerfLabel();
	}

	void Scene::Init() {
		cam.Init(gg.scale, 2.f, 0);
		gg.SetDefaultGLClearColor({ 45, 55, 65, 255 });

		// roadblocks (square rounded-corner pillars matching roundbox48 circular corners exactly)
		obstacles.Reserve(6);
		obstacles.Emplace().Init({ 0, -95 }, { 60, 60 });
		obstacles.Emplace().Init({ 0, 95 }, { 60, 60 });
		obstacles.Emplace().Init({ -165, -80 }, { 54, 54 });
		obstacles.Emplace().Init({ -165, 80 }, { 54, 54 });
		obstacles.Emplace().Init({ 165, -80 }, { 54, 54 });
		obstacles.Emplace().Init({ 165, 80 }, { 54, 54 });

		tanks.Reserve(1 + cMaxEnemies);
		bullets.Reserve(16384);
		tanks.Emplace().Emplace()->Init(this, { -310, 0 }, 0.f, { 70, 145, 245, 255 }, { 115, 185, 255, 255 }, { 150, 220, 255, 255 }, true, 1.f);
		RebuildTankGrid();

		MakeUI();
	}

	void Scene::SpawnStep() {
		XX_BEGIN(_1);

		for (;;) {
			if (tanks.len - 1 < cMaxEnemies) {
				int32_t toSpawn = std::min(cSpawnPerFrame, cMaxEnemies - (tanks.len - 1));
				for (int32_t i = 0; i < toSpawn; ++i) {
					SpawnEnemy();
				}
			}
			XX_YIELD(_1);
		}

		XX_END(_1);
	}

	void Scene::SpawnEnemy() {
		static constexpr xx::RGBA8 cEnemyHulls[] = {
			{ 235, 90, 70, 255 },
			{ 235, 130, 60, 255 },
			{ 215, 70, 115, 255 },
		};
		static constexpr xx::RGBA8 cEnemyTurrets[] = {
			{ 255, 135, 105, 255 },
			{ 255, 175, 95, 255 },
			{ 245, 115, 155, 255 },
		};

		XY spawnPos{};
		bool found{};
		auto playerPos = tanks[0]->pos;
		constexpr float enemyHitRadius = Tank::cHitRadius * Tank::cEnemySizeMul;
		constexpr float enemyMinDist = Tank::cMinTankDist * Tank::cEnemySizeMul;
		for (int32_t k = 0; k < 8; ++k) {
			XY candidate{
				gg.rnd.Next(-cArenaHalfSize.x, cArenaHalfSize.x),
				gg.rnd.Next(-cArenaHalfSize.y, cArenaHalfSize.y)
			};
			if ((candidate - playerPos).Mag2() < 40.f * 40.f) continue;
			if (IsPosBlocked(candidate, enemyHitRadius + 1.f)) continue;
			spawnPos = candidate;
			found = true;
			if (!IsPosTooCloseToTanks(candidate, enemyMinDist)) break;
		}
		if (!found) {
			spawnPos = {
				gg.rnd.Next(-cArenaHalfSize.x, cArenaHalfSize.x),
				gg.rnd.Next(-cArenaHalfSize.y, cArenaHalfSize.y)
			};
			for (int32_t i = 0, e = obstacles.len; i < e; ++i) {
				obstacles[i].ResolveCircle(spawnPos, enemyHitRadius + 1.f);
			}
		}

		auto colorIdx = gg.rnd.Next<int32_t>(0, (int32_t)std::size(cEnemyHulls));
		auto d = playerPos - spawnPos;
		float initRad = std::atan2f(d.y, d.x);

		auto& e = tanks.Emplace().Emplace();
		e->Init(this, spawnPos, initRad, cEnemyHulls[colorIdx], cEnemyTurrets[colorIdx], { 255, 185, 110, 255 }, false, 0.f);
		e->target = xx::WeakFromThis(tanks[0].pointer);
	}

	xx::XYi Scene::PosToCell(XY p_) const {
		int32_t cx = std::clamp(int32_t((p_.x - cGridOriginX) / cGridCellSize), 0, cGridCols - 1);
		int32_t cy = std::clamp(int32_t((p_.y - cGridOriginY) / cGridCellSize), 0, cGridRows - 1);
		return { cx, cy };
	}

	int32_t Scene::PosToCellIndex(XY p_) const {
		auto c = PosToCell(p_);
		return c.y * cGridCols + c.x;
	}

	void Scene::RebuildTankGrid() {
		gridHead.fill(-1);
		for (int32_t i = 0, e = tanks.len; i < e; ++i) {
			auto& t = tanks[i];
			if (t->dead) {
				t->gridNext = -1;
				continue;
			}
			auto cell = PosToCellIndex(t->pos);
			t->gridNext = gridHead[cell];
			gridHead[cell] = i;
		}
	}

	void Scene::UpdateScoreLabel() {
		if (scoreLabel1) {
			scoreLabel1->SetText(xx::ToString("BLUE Kills: ", blueKills));
		}
		if (scoreLabel2) {
			scoreLabel2->SetText(xx::ToString("RED Kills: ", redKills));
		}
	}

	void Scene::UpdatePerfLabel() {
		if (perfLabel) {
			perfLabel->SetText(xx::ToString("FPS: ", lastFps, " | Enemies: ", tanks.len - 1, " | Bullets: ", bullets.len, " | DC: ", lastDrawCall));
		}
	}

	bool Scene::IsPosBlocked(XY p_, float radius_) const {
		for (int32_t i = 0, e = obstacles.len; i < e; ++i) {
			if (obstacles[i].ContainsCircle(p_, radius_)) {
				return true;
			}
		}
		return false;
	}

	bool Scene::IsPosTooCloseToTanks(XY p_, float minDist_) const {
		auto d2 = minDist_ * minDist_;
		auto [cx, cy] = PosToCell(p_);
		int32_t range = std::max(1, int32_t(minDist_ / cGridCellSize) + 1);
		int32_t x0 = std::max(0, cx - range), x1 = std::min(cGridCols - 1, cx + range);
		int32_t y0 = std::max(0, cy - range), y1 = std::min(cGridRows - 1, cy + range);
		for (int32_t y = y0; y <= y1; ++y) {
			for (int32_t x = x0; x <= x1; ++x) {
				for (int32_t idx = gridHead[y * cGridCols + x]; idx != -1; idx = tanks[idx]->gridNext) {
					if ((p_ - tanks[idx]->pos).Mag2() < d2) {
						return true;
					}
				}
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

		fpsTimePool += gg.delta;
		++fpsCount;
		if (fpsTimePool >= 1.f) {
			lastFps = fpsCount;
			fpsCount = 0;
			fpsTimePool = 0.f;
			UpdatePerfLabel();
		}
	}

	void Scene::FixedUpdate() {
		SpawnStep();
		RebuildTankGrid();

		for (int32_t i = bullets.len - 1; i >= 0; --i) {
			if (bullets[i]->Update()) {
				bullets.SwapRemoveAt(i);
			}
		}
		for (int32_t i = 0, e = tanks.len; i < e; ++i) {
			tanks[i]->Update();
		}
		for (int32_t i = tanks.len - 1; i >= 1; --i) {
			if (tanks[i]->removed) {
				tanks.SwapRemoveAt(i);
			}
		}
	}

	void Scene::Draw() {
		// draw arena border
		gg.Line().DrawRect(cam.ToGLPos({ -cArenaHalfSize.x - 12.f, cArenaHalfSize.y + 12.f })
			, (cArenaHalfSize + 12.f) * 2.f * cam.scale, { 120, 140, 160, 255 });

		// draw1 (black borders)
		for (int32_t i = 0, e = obstacles.len; i < e; ++i) {
			obstacles[i].Draw1(cam);
		}
		for (int32_t i = 0, e = tanks.len; i < e; ++i) {
			tanks[i]->Draw1();
		}
		for (int32_t i = 0, e = bullets.len; i < e; ++i) {
			bullets[i]->Draw1();
		}

		// draw2 (shapes)
		for (int32_t i = 0, e = obstacles.len; i < e; ++i) {
			obstacles[i].Draw2(cam);
		}
		for (int32_t i = 0, e = tanks.len; i < e; ++i) {
			tanks[i]->Draw2();
		}
		for (int32_t i = 0, e = bullets.len; i < e; ++i) {
			bullets[i]->Draw2();
		}

		// draw hp bars (player + damaged enemies)
		for (int32_t i = 0, e = tanks.len; i < e; ++i) {
			tanks[i]->DrawHPBar();
		}

		// ...
		gg.DrawNode(ui);
		lastDrawCall = gg.drawCall;
	}

	void Scene::OnResize(bool modeChanged_) {
		cam.SetBaseScale(gg.scale);
		MakeUI();
	}

	/*****************************************************************************************/
	/*****************************************************************************************/

	void Obstacle::Init(XY pos_, XY size_) {
		pos = pos_;
		size = size_;
		halfSize = size_ * 0.5f;
		XY outerHalf = halfSize + XY{ cBorderWidth, cBorderWidth };
		cornerRadius = std::min(outerHalf.x, outerHalf.y) * cCornerRatio;
		innerHalf = outerHalf - XY{ cornerRadius, cornerRadius };
		scale = { size_.x / cBoxWidth, size_.y / cBoxHeight };
		borderScale = { (size_.x + cBorderWidth * 2) / cBoxWidth, (size_.y + cBorderWidth * 2) / cBoxHeight };
	}

	bool Obstacle::ContainsCircle(XY p_, float radius_) const {
		XY np{
			std::clamp(p_.x, pos.x - innerHalf.x, pos.x + innerHalf.x),
			std::clamp(p_.y, pos.y - innerHalf.y, pos.y + innerHalf.y)
		};
		auto r = cornerRadius + radius_;
		return (p_ - np).Mag2() < r * r;
	}

	void Obstacle::ResolveCircle(XY& p_, float radius_) const {
		XY np{
			std::clamp(p_.x, pos.x - innerHalf.x, pos.x + innerHalf.x),
			std::clamp(p_.y, pos.y - innerHalf.y, pos.y + innerHalf.y)
		};
		auto d = p_ - np;
		auto r = cornerRadius + radius_;
		auto mag2 = d.Mag2();
		if (mag2 < r * r) {
			if (mag2 > 1e-6f) {
				auto mag = std::sqrtf(mag2);
				p_ = np + d / mag * r;
			}
			else {
				float dx = innerHalf.x - std::abs(p_.x - pos.x);
				float dy = innerHalf.y - std::abs(p_.y - pos.y);
				if (dx < dy) {
					p_.x = pos.x + (p_.x >= pos.x ? (innerHalf.x + r) : -(innerHalf.x + r));
				}
				else {
					p_.y = pos.y + (p_.y >= pos.y ? (innerHalf.y + r) : -(innerHalf.y + r));
				}
			}
		}
	}

	void Obstacle::Draw1(xx::Camera const& cam_) {
		gg.Quad().DrawFrame(gg.tp2.pics_roundbox48, cam_.ToGLPos(pos), borderScale * cam_.scale, 0.f, 1.f, xx::RGBA8_Black);
	}

	void Obstacle::Draw2(xx::Camera const& cam_) {
		gg.Quad().DrawFrame(gg.tp2.pics_roundbox48, cam_.ToGLPos(pos), scale * cam_.scale, 0.f, 1.f, cColor);
		gg.Quad().DrawFrame(gg.tp2.pics_roundbox48, cam_.ToGLPos(pos), scale * 0.78f * cam_.scale, 0.f, 1.f, cInnerColor);
	}

	/*****************************************************************************************/
	/*****************************************************************************************/

	void Tank::Init(Scene* scene_, XY pos_, float radians_, xx::RGBA8 hullColor_, xx::RGBA8 turretColor_, xx::RGBA8 bulletColor_, bool isPlayer_, float initScale_) {
		scene = scene_;
		pos = pos_;
		spawnPos = pos_;
		bodyRadians = radians_;
		turretRadians = radians_;
		hullColor = hullColor_;
		turretColor = turretColor_;
		bulletColor = bulletColor_;
		isPlayer = isPlayer_;
		baseScale = isPlayer ? 1.f : cEnemySizeMul;
		hitRadius = cHitRadius * baseScale;
		scale = initScale_;
		maxHp = isPlayer ? cPlayerMaxHp : cEnemyMaxHp;
		hp = maxHp;
		lastMousePos = gg.mousePos;
		shootDelay = isPlayer ? cPlayerShootDelay : cShootDelay;
		nextShootTime = isPlayer ? 0.f : (scene->time + gg.rnd.Next(0.5f, 5.0f));
		auto s = scale * baseScale;
		barrelPos = pos + xx::RotatePoint({ barrelDistance * s, 0 }, turretRadians);
		trackOffset = xx::RotatePoint({ 0, cTrackOffsetY * s }, bodyRadians);
	}

	void Tank::Step() {
		XX_BEGIN(_1);

		// pop in on spawn
		while (scale < 1.f) {
			XX_YIELD(_1);
			scale += cSpawnGrowStep;
		}
		scale = 1.f;

		for (;;) {
			// pick a local wander target (reflected inside arena, avoiding obstacles) so enemies stay evenly distributed
			{
				XY candidate = pos;
				for (int32_t k = 0; k < 6; ++k) {
					float ang = gg.rnd.Next(xx::gNPI, xx::gPI);
					float dist = gg.rnd.Next(35.f, 110.f);
					candidate = pos + xx::RotatePoint({ dist, 0 }, ang);
					if (candidate.x < -Scene::cArenaHalfSize.x) candidate.x = -2.f * Scene::cArenaHalfSize.x - candidate.x;
					else if (candidate.x > Scene::cArenaHalfSize.x) candidate.x = 2.f * Scene::cArenaHalfSize.x - candidate.x;
					if (candidate.y < -Scene::cArenaHalfSize.y) candidate.y = -2.f * Scene::cArenaHalfSize.y - candidate.y;
					else if (candidate.y > Scene::cArenaHalfSize.y) candidate.y = 2.f * Scene::cArenaHalfSize.y - candidate.y;
					candidate.x = std::clamp(candidate.x, -Scene::cArenaHalfSize.x, Scene::cArenaHalfSize.x);
					candidate.y = std::clamp(candidate.y, -Scene::cArenaHalfSize.y, Scene::cArenaHalfSize.y);
					if (!scene->IsPosBlocked(candidate, hitRadius + 2.f)) {
						break;
					}
				}
				moveTargetPos = candidate;
			}
			moveEndTime = scene->time + gg.rnd.Next(1.2f, 2.8f);

			// move toward moveTargetPos
			while (scene->time < moveEndTime) {
				{
					auto d = moveTargetPos - pos;
					if (d.Mag2() < 4.f * 4.f) break;
					auto targetBodyRadians = std::atan2f(d.y, d.x);
					StepAngle(bodyRadians, targetBodyRadians, cBodyTurnStep);
					if (std::abs(xx::AngleGap(targetBodyRadians, bodyRadians)) < 0.8f) {
						auto prevPos = pos;
						pos += xx::RotatePoint({ cMoveStep, 0 }, bodyRadians);
						ResolveObstacles();
						if ((pos - prevPos).Mag2() < (cMoveStep * 0.25f) * (cMoveStep * 0.25f)) {
							break;
						}
					}
				}
				XX_YIELD(_1);
			}

			// brief pause
			pauseEndTime = scene->time + gg.rnd.Next(0.15f, 0.45f);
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
					pos += moveDir.Normalize() * cPlayerMoveStep;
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
		nextShootTime = scene->time + shootDelay + (isPlayer ? 0.f : gg.rnd.Next(0.f, 4.0f));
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
			turretRadians += 0.16f;
		}
		scale = 0.f;

		// enemies are removed after death; spawner creates new ones
		if (!isPlayer) {
			removed = true;
			XX_YIELD(_3);
		}

		// player waits before respawn
		respawnTime = scene->time + cRespawnDelay;
		while (scene->time < respawnTime) {
			XX_YIELD(_3);
		}

		// choose safe respawn pos
		pos = spawnPos;
		ResolveObstacles();
		hp = maxHp;
		shooting = false;
		barrelDistance = cBarrelMaxDistance;
		hitFlashEndTime = 0.f;
		_1 = 0;
		_2 = 0;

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
		hp = std::max(0.0, hp - dmg_);
		hitFlashEndTime = scene->time + cHitFlashDuration;
		if (hp <= 0.0) {
			dead = true;
			shooting = false;
			_3 = 0;
			return true;
		}
		return false;
	}

	void Tank::ResolveObstacles() {
		for (int32_t i = 0, e = scene->obstacles.len; i < e; ++i) {
			scene->obstacles[i].ResolveCircle(pos, hitRadius);
		}
	}

	void Tank::ResolveTanks() {
		auto [cx, cy] = scene->PosToCell(pos);
		int32_t x0 = std::max(0, cx - 1), x1 = std::min(Scene::cGridCols - 1, cx + 1);
		int32_t y0 = std::max(0, cy - 1), y1 = std::min(Scene::cGridRows - 1, cy + 1);
		for (int32_t y = y0; y <= y1; ++y) {
			for (int32_t x = x0; x <= x1; ++x) {
				for (int32_t idx = scene->gridHead[y * Scene::cGridCols + x]; idx != -1; idx = scene->tanks[idx]->gridNext) {
					auto& o = scene->tanks[idx];
					if (o.pointer == this || o->dead) continue;
					auto minDist = hitRadius + o->hitRadius + 0.3f;
					auto d = pos - o->pos;
					auto mag2 = d.Mag2();
					if (mag2 < minDist * minDist) {
						if (mag2 > 1e-6f) {
							auto mag = std::sqrtf(mag2);
							auto push = d / mag * ((minDist - mag) * 0.5f);
							pos += push;
							if (!o->isPlayer) {
								o->pos -= push;
								o->pos.x = std::clamp(o->pos.x, -Scene::cArenaHalfSize.x, Scene::cArenaHalfSize.x);
								o->pos.y = std::clamp(o->pos.y, -Scene::cArenaHalfSize.y, Scene::cArenaHalfSize.y);
							}
						}
						else {
							float ang = float(idx & 7) * (xx::g2PI / 8.f);
							auto push = xx::RotatePoint({ minDist * 0.5f, 0 }, ang);
							pos += push;
							if (!o->isPlayer) {
								o->pos -= push;
								o->pos.x = std::clamp(o->pos.x, -Scene::cArenaHalfSize.x, Scene::cArenaHalfSize.x);
								o->pos.y = std::clamp(o->pos.y, -Scene::cArenaHalfSize.y, Scene::cArenaHalfSize.y);
							}
						}
					}
				}
			}
		}
	}

	void Tank::Update() {
		if (dead) {
			vel = {};
			DeadStep();
			auto s = scale * baseScale;
			barrelPos = pos + xx::RotatePoint({ barrelDistance * s, 0 }, turretRadians);
			trackOffset = xx::RotatePoint({ 0, cTrackOffsetY * s }, bodyRadians);
			return;
		}

		auto oldPos = pos;

		if (isPlayer) {
			PlayerStep();
		}
		else {
			Step();

			// predictive lead aiming at moving player & shoot when popped in and line of sight is clear
			if (scale >= 1.f && target && !target->dead) {
				auto aimPos = CalcLeadPos(pos, target->pos, target->vel, Bullet::cSpeed, Bullet::cMaxLife);
				auto d = aimPos - pos;
				auto targetTurretRadians = std::atan2f(d.y, d.x);
				StepAngle(turretRadians, targetTurretRadians, cTurretTurnStep);
				if (!shooting && nextShootTime <= scene->time
					&& std::abs(xx::AngleGap(targetTurretRadians, turretRadians)) < 0.15f
					&& scene->HasLineOfSight(pos, aimPos)) {
					Shoot();
				}
			}
		}

		if (shooting) {
			ShootStep();
		}

		// resolve collisions & clamp inside arena
		ResolveTanks();
		ResolveObstacles();
		pos.x = std::clamp(pos.x, -Scene::cArenaHalfSize.x, Scene::cArenaHalfSize.x);
		pos.y = std::clamp(pos.y, -Scene::cArenaHalfSize.y, Scene::cArenaHalfSize.y);

		// actual velocity (logic units / sec) for lead prediction
		vel = (pos - oldPos) * gg.cFps;

		// calculate barrel's pos & cached trackOffset
		auto s = scale * baseScale;
		barrelPos = pos + xx::RotatePoint({ barrelDistance * s, 0 }, turretRadians);
		trackOffset = xx::RotatePoint({ 0, cTrackOffsetY * s }, bodyRadians);
	}

	void Tank::Draw1() {
		if (scale <= 0.f) return;
		auto& cam = scene->cam;
		auto s = scale * baseScale * cam.scale;
		// draw black border
		gg.Quad().DrawFrame(gg.tp2.pics_roundbox48, cam.ToGLPos(pos - trackOffset), cBorderScale_Track * s, -bodyRadians, 1, xx::RGBA8_Black);
		gg.Quad().DrawFrame(gg.tp2.pics_roundbox48, cam.ToGLPos(pos + trackOffset), cBorderScale_Track * s, -bodyRadians, 1, xx::RGBA8_Black);
		gg.Quad().DrawFrame(gg.tp2.pics_roundbox48, cam.ToGLPos(pos), cBorderScale_Hull * s, -bodyRadians, 1, xx::RGBA8_Black);
		gg.Quad().DrawFrame(gg.tp2.pics_circle64, cam.ToGLPos(pos), cBorderScale_Turret * s, -turretRadians, 1, xx::RGBA8_Black);
		gg.Quad().DrawFrame(gg.tp2.pics_barrel32, cam.ToGLPos(barrelPos), cBorderScale_Barrel * s, -turretRadians, 1, xx::RGBA8_Black);
	}

	void Tank::Draw2() {
		if (scale <= 0.f) return;
		auto& cam = scene->cam;
		auto s = scale * baseScale * cam.scale;
		auto flashing = hitFlashEndTime > scene->time;
		auto hc = flashing ? xx::RGBA8_White : hullColor;
		auto tc = flashing ? xx::RGBA8_White : turretColor;
		auto trc = flashing ? xx::RGBA8_White : cTrackColor;
		// draw shape
		gg.Quad().DrawFrame(gg.tp2.pics_roundbox48, cam.ToGLPos(pos - trackOffset), cTrackScale * s, -bodyRadians, 1, trc);
		gg.Quad().DrawFrame(gg.tp2.pics_roundbox48, cam.ToGLPos(pos + trackOffset), cTrackScale * s, -bodyRadians, 1, trc);
		gg.Quad().DrawFrame(gg.tp2.pics_roundbox48, cam.ToGLPos(pos), cHullScale * s, -bodyRadians, 1, hc);
		gg.Quad().DrawFrame(gg.tp2.pics_circle64, cam.ToGLPos(pos), cTurretScale * s, -turretRadians, 1, tc);
		gg.Quad().DrawFrame(gg.tp2.pics_barrel32, cam.ToGLPos(barrelPos), cBarrelScale * s, -turretRadians, 1, tc);
	}

	void Tank::DrawHPBar() {
		if (dead || scale < 1.f) return;
		if (!isPlayer && hp >= maxHp) return;
		auto& cam = scene->cam;
		XY barSize = isPlayer ? XY{ 18.f, 3.5f } : XY{ 10.f, 2.f };
		gg.HPBar().Alloc()->Fill(
			cam.ToGLPos(pos + XY{ -barSize.x * 0.5f, -5.5f })
			, barSize * cam.scale
			, xx::RGBA8_Black
			, { 30, 30, 30, 220 }
			, hullColor
			, float(hp / maxHp)
		);
	}

	/*****************************************************************************************/
	/*****************************************************************************************/

	void Bullet::Init(Tank* shooter_) {
		scene = shooter_->scene;
		shooter = xx::WeakFromThis(shooter_);
		fromPlayer = shooter_->isPlayer;
		scale = fromPlayer ? cBulletScale : (cBulletScale * Tank::cEnemySizeMul);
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

			// check obstacle collision (rounded-box exact collision)
			auto bulletRadius = fromPlayer ? cHitRadius : (cHitRadius * Tank::cEnemySizeMul);
			for (int32_t i = 0, e = scene->obstacles.len; i < e; ++i) {
				if (scene->obstacles[i].ContainsCircle(pos, bulletRadius)) {
					hit = true;
					break;
				}
			}
			if (hit) break;

			// check tank collision (spatial grid for player bullets, O(1) player check for enemy bullets)
			if (!fromPlayer) {
				auto& p = scene->tanks[0];
				auto r = p->hitRadius + cHitRadius * Tank::cEnemySizeMul;
				if (!p->dead && p->scale >= 1.f && (pos - p->pos).Mag2() <= r * r) {
					if (p->Hit(cDamage)) {
						++scene->redKills;
						scene->UpdateScoreLabel();
					}
					hit = true;
					break;
				}
			}
			else {
				auto [cx, cy] = scene->PosToCell(pos);
				int32_t x0 = std::max(0, cx - 1), x1 = std::min(Scene::cGridCols - 1, cx + 1);
				int32_t y0 = std::max(0, cy - 1), y1 = std::min(Scene::cGridRows - 1, cy + 1);
				for (int32_t y = y0; y <= y1 && !hit; ++y) {
					for (int32_t x = x0; x <= x1 && !hit; ++x) {
						for (int32_t idx = scene->gridHead[y * Scene::cGridCols + x]; idx != -1; idx = scene->tanks[idx]->gridNext) {
							auto& t = scene->tanks[idx];
							if (t->isPlayer || t->dead || t->scale < 1.f) continue;
							auto r = t->hitRadius + cHitRadius;
							if ((pos - t->pos).Mag2() <= r * r) {
								if (t->Hit(cDamage)) {
									++scene->blueKills;
									scene->UpdateScoreLabel();
								}
								hit = true;
								break;
							}
						}
					}
				}
				if (hit) break;
			}

			// arena bounds
			if (std::abs(pos.x) > Scene::cArenaHalfSize.x + 12.f
				|| std::abs(pos.y) > Scene::cArenaHalfSize.y + 12.f) {
				break;
			}
		}

		if (hit) {
			while (alpha > 0) {
				XX_YIELD(_1);
				scale += 0.02f;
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

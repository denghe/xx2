#include "pch.h"
#include "scene_test12.h"
#include "scene_mainmenu.h"

namespace Test12 {

	namespace {
		inline float WrapRadians(float r_) {
			while (r_ > xx::gPI) r_ -= xx::g2PI;
			while (r_ <= xx::gNPI) r_ += xx::g2PI;
			return r_;
		}

		inline float AngleDiff(float tar_, float cur_) {
			return WrapRadians(tar_ - cur_);
		}

		inline bool StepAngle(float& cur_, float tar_, float maxStep_) {
			auto diff = AngleDiff(tar_, cur_);
			if (std::abs(diff) <= maxStep_) {
				cur_ = WrapRadians(tar_);
				return true;
			}
			cur_ = WrapRadians(cur_ + (diff > 0.f ? maxStep_ : -maxStep_));
			return false;
		}
	}

	/*****************************************************************************************/
	/*****************************************************************************************/

	void Scene::Init() {
		ui.Emplace()->InitRoot(gg.scale);
		cam.Init(gg.scale, 1.5f, 0);

		gg.SetDefaultGLClearColor({ 32, 38, 44, 255 });

		lblScore = ui->Make<xx::Label>();
		lblScore->Init(2, gg.p8 + XY{ 0, -24 }, gg.a8, 42, xx::RGBA8_White)
			.SetBorder(xx::RGBA8_Black, 2.f);

		ui->Make<xx::Label>()
			->Init(2, gg.p2 + XY{ 0, 18 }, gg.a2, 24, { 185, 195, 205, 255 })
			.SetBorder(xx::RGBA8_Black, 1.5f)("ESC: Menu    SPACE: Pause    R: Reset");

		tanks[0].Emplace();
		tanks[1].Emplace();
		ResetMatch();
	}

	void Scene::ResetMatch() {
		time = 0.f;
		timePool = 0.f;
		timeScale = 1.f;
		scores = { 0, 0 };
		bullets.Clear();
		particles.Clear();
		shaker = {};
		cam.offset = {};

		tanks[0]->Init(this, 0, { -340.f, 0.f }, 0.f
			, { 62, 148, 240 }
			, { 105, 188, 255 }
			, { 195, 232, 255 }
			, { 120, 212, 255 });

		tanks[1]->Init(this, 1, { 340.f, 0.f }, xx::gPI
			, { 232, 82, 78 }
			, { 255, 122, 114 }
			, { 255, 215, 205 }
			, { 255, 148, 120 });

		tanks[0]->enemy = tanks[1];
		tanks[1]->enemy = tanks[0];

		RefreshScoreUI();
	}

	void Scene::RefreshScoreUI() {
		lblScore->SetText(xx::ToString("BLUE ", scores[0], "  :  ", scores[1], " RED"));
	}

	void Scene::SpawnSparks(XY pos_, xx::RGB8 color_, int32_t count_, float speedMin_, float speedMax_, float scaleMin_, float scaleMax_, float lifeSec_) {
		for (int32_t i = 0; i < count_; ++i) {
			auto rad = gg.rnd.NextRadians<float>();
			auto spd = gg.rnd.Next(speedMin_, speedMax_) * gg.cDelta;
			auto scl = gg.rnd.Next(scaleMin_, scaleMax_);
			auto life = lifeSec_ * gg.rnd.Next(0.65f, 1.25f);
			particles.Emplace().Emplace()->Init(this, pos_, { std::cosf(rad) * spd, std::sinf(rad) * spd }, scl, color_, life);
		}
	}

	void Scene::DrawArena() {
		auto& q = gg.Quad();
		auto fullSize = cArenaHalfSize * 2.f;
		auto borderPad = 8.f;

		// outer black border
		q.DrawFrame(gg.tp2.pics_p64, cam.ToGLPos({ 0, 0 })
			, ((fullSize + borderPad * 2.f) / 64.f) * cam.scale, 0.f, 1.f, xx::RGBA8_Black);

		// arena floor
		q.DrawFrame(gg.tp2.pics_p64, cam.ToGLPos({ 0, 0 })
			, (fullSize / 64.f) * cam.scale, 0.f, 1.f, { 52, 60, 68, 255 });

		// subtle grid lines
		constexpr float cGridStep = 80.f;
		constexpr xx::RGBA8 cGridColor{ 62, 71, 80, 255 };
		for (float x = -cArenaHalfSize.x + cGridStep; x < cArenaHalfSize.x; x += cGridStep) {
			q.DrawFrame(gg.tp2.pics_p64, cam.ToGLPos({ x, 0.f })
				, XY{ 2.f / 64.f, fullSize.y / 64.f } * cam.scale, 0.f, 1.f, cGridColor);
		}
		for (float y = -cArenaHalfSize.y + cGridStep; y < cArenaHalfSize.y; y += cGridStep) {
			q.DrawFrame(gg.tp2.pics_p64, cam.ToGLPos({ 0.f, y })
				, XY{ fullSize.x / 64.f, 2.f / 64.f } * cam.scale, 0.f, 1.f, cGridColor);
		}

		// center divider line
		q.DrawFrame(gg.tp2.pics_p64, cam.ToGLPos({ 0.f, 0.f })
			, XY{ 4.f / 64.f, fullSize.y / 64.f } * cam.scale, 0.f, 1.f, { 72, 82, 92, 255 });
	}

	void Scene::Update() {
		if (gg.keyboard[GLFW_KEY_ESCAPE](0.2f)) {
			gg.MakeScene<Scene_MainMenu>()->Init();
			return;
		}
		if (gg.keyboard[GLFW_KEY_SPACE](0.2f)) {
			timeScale = (timeScale > 0.f) ? 0.f : 1.f;
		}
		if (gg.keyboard[GLFW_KEY_R](0.2f)) {
			ResetMatch();
			return;
		}

		// fixed update (Test3 style)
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

		for (auto& t : tanks) {
			t->Update();
		}

		for (int32_t i = particles.len - 1; i >= 0; --i) {
			if (particles[i]->Update()) {
				particles.SwapRemoveAt(i);
			}
		}

		shaker.Update(gg.rnd, time);
		cam.offset = shaker.offset;
	}

	void Scene::Draw() {
		DrawArena();

		// hull pass (outline -> fill)
		for (auto& t : tanks) t->DrawBody1();
		for (auto& t : tanks) t->DrawBody2();

		// bullets pass (outline -> fill, rendered under turret barrels so shots emerge cleanly)
		for (int32_t i = 0, e = bullets.len; i < e; ++i) bullets[i]->Draw1();
		for (int32_t i = 0, e = bullets.len; i < e; ++i) bullets[i]->Draw2();

		// turret & barrel pass (outline -> fill)
		for (auto& t : tanks) t->DrawTurret1();
		for (auto& t : tanks) t->DrawTurret2();

		// particles pass (outline -> fill)
		for (int32_t i = 0, e = particles.len; i < e; ++i) particles[i]->Draw1();
		for (int32_t i = 0, e = particles.len; i < e; ++i) particles[i]->Draw2();

		// HP bars
		for (auto& t : tanks) t->DrawHPBar();

		gg.DrawNode(ui);
	}

	void Scene::OnResize(bool modeChanged_) {
		ui->Resize(gg.scale);
		cam.SetBaseScale(gg.scale);
	}

	/*****************************************************************************************/
	/*****************************************************************************************/

	void Tank::Init(Scene* scene_, int32_t teamId_, XY spawnPos_, float facingRadians_, xx::RGB8 hullColor_, xx::RGB8 turretColor_, xx::RGB8 frontMarkColor_, xx::RGB8 bulletColor_) {
		scene = scene_;
		teamId = teamId_;
		hullColor = hullColor_;
		turretColor = turretColor_;
		frontMarkColor = frontMarkColor_;
		bulletColor = bulletColor_;
		ResetAt(spawnPos_, facingRadians_);
	}

	void Tank::ResetAt(XY spawnPos_, float facingRadians_) {
		pos = spawnPos_;
		vel = {};
		impulse = {};
		targetPos = spawnPos_;
		bodyRadians = WrapRadians(facingRadians_);
		turretRadians = bodyRadians;
		aimErrorOffset = gg.rnd.Next(-0.08f, 0.08f);
		aimDiff = 0.f;
		barrelDistance = cBarrelMaxDistance;
		nextShootTime = scene->time + gg.rnd.Next(0.35f, 0.75f);
		alpha = 1.f;
		colorplus = 1.f;
		hp = cMaxHp;
		invulnFrames = 0;
		alive = true;
		shooting = false;
		hitFlashing = false;
		dodging = false;

		_life = 0;
		_lifeCounter = 0;
		_move = 0;
		_moveCounter = 0;
		_moveTimeout = 0;
		_shoot = 0;
		_shootCounter = 0;
		_hit = 0;

		barrelPos = pos + xx::RotatePoint({ barrelDistance, 0.f }, turretRadians);
	}

	void Tank::OnHit(Bullet* bullet_) {
		if (!CanBeHit()) return;

		hp = std::max(0, hp - 1);
		hitFlashing = true;
		_hit = 0;

		// knockback along bullet direction
		impulse += XY{ std::cosf(bullet_->radians), std::sinf(bullet_->radians) } * cHitKnockback;
		scene->shaker.Shake(3.f, 1.8f, scene->time + 0.08f);

		if (hp == 0) {
			alive = false;
		}
	}

	bool Tank::TryFindDodgeTarget(XY& outTarget_) const {
		constexpr float cDangerLookAheadFrames = 75.f;
		constexpr float cDangerRadius = cHitRadius * 2.15f;

		float bestTime = cDangerLookAheadFrames;
		XY threatDir{};
		bool found = false;

		for (int32_t i = 0, e = scene->bullets.len; i < e; ++i) {
			auto& b = scene->bullets[i];
			if (b->teamId == teamId || b->alpha < 0.8f) continue;

			auto toMe = pos - b->pos;
			auto incMag2 = b->inc.Mag2();
			if (incMag2 <= 0.0001f) continue;

			// frames until closest approach along bullet velocity
			auto t = (toMe.x * b->inc.x + toMe.y * b->inc.y) / incMag2;
			if (t <= 0.f || t >= bestTime) continue;

			auto closest = b->pos + b->inc * t;
			auto miss = pos - closest;
			if (miss.Mag2() <= cDangerRadius * cDangerRadius) {
				bestTime = t;
				threatDir = b->inc.Normalize();
				found = true;
			}
		}

		if (!found) return false;

		// pick perpendicular side with more arena room (and away from enemy if possible)
		XY perpA{ -threatDir.y, threatDir.x };
		XY perpB{ threatDir.y, -threatDir.x };
		constexpr float cDodgeDist = 145.f;
		auto candA = pos + perpA * cDodgeDist;
		auto candB = pos + perpB * cDodgeDist;

		auto clampBounds = Scene::cArenaHalfSize - Scene::cArenaWallMargin;
		auto scorePoint = [&](XY p_) {
			float s = 0.f;
			if (std::abs(p_.x) <= clampBounds.x && std::abs(p_.y) <= clampBounds.y) {
				s += 100.f;
			}
			p_.x = std::clamp(p_.x, -clampBounds.x, clampBounds.x);
			p_.y = std::clamp(p_.y, -clampBounds.y, clampBounds.y);
			s += (p_ - pos).Mag();
			if (auto e = enemy.Lock(); e && e->alive) {
				auto distE = (p_ - e->pos).Mag();
				if (distE < cMinTankSeparation * 1.3f) s -= 80.f;
			}
			return s;
		};

		auto chosen = (scorePoint(candA) >= scorePoint(candB)) ? candA : candB;
		chosen.x = std::clamp(chosen.x, -clampBounds.x, clampBounds.x);
		chosen.y = std::clamp(chosen.y, -clampBounds.y, clampBounds.y);
		outTarget_ = chosen;
		return true;
	}

	XY Tank::ChooseTacticalTarget() const {
		auto bounds = Scene::cArenaHalfSize - Scene::cArenaWallMargin;
		auto e = enemy.Lock();

		XY bestPos = pos;
		float bestScore = -1e9f;

		for (int32_t i = 0; i < 10; ++i) {
			XY cand{};
			if (e && e->alive && i < 6) {
				// orbit/flank around enemy at preferred combat distance
				auto baseAngle = std::atan2f(pos.y - e->pos.y, pos.x - e->pos.x);
				auto flankSign = gg.rnd.Next<bool>() ? 1.f : -1.f;
				auto angle = baseAngle + flankSign * gg.rnd.Next(0.55f, 1.35f);
				auto dist = gg.rnd.Next(230.f, 430.f);
				cand = e->pos + XY{ std::cosf(angle) * dist, std::sinf(angle) * dist };
			}
			else {
				cand.x = gg.rnd.Next(-bounds.x, bounds.x);
				cand.y = gg.rnd.Next(-bounds.y, bounds.y);
			}

			cand.x = std::clamp(cand.x, -bounds.x, bounds.x);
			cand.y = std::clamp(cand.y, -bounds.y, bounds.y);

			float score = 0.f;
			auto moveDist = (cand - pos).Mag();
			// prefer meaningful movement (not jittering in place)
			if (moveDist < 110.f) score -= (110.f - moveDist) * 1.5f;
			else if (moveDist > 420.f) score -= (moveDist - 420.f) * 0.4f;
			else score += 60.f;

			// prefer staying slightly away from extreme corners
			auto edgeDistX = bounds.x - std::abs(cand.x);
			auto edgeDistY = bounds.y - std::abs(cand.y);
			score += std::min(edgeDistX, 70.f) * 0.35f + std::min(edgeDistY, 70.f) * 0.35f;

			if (e && e->alive) {
				auto distE = (cand - e->pos).Mag();
				// ideal combat range: 230 ~ 430
				if (distE < 180.f) score -= (180.f - distE) * 2.2f;
				else if (distE > 470.f) score -= (distE - 470.f) * 0.8f;
				else score += 90.f;
			}

			score += gg.rnd.Next(-15.f, 15.f);
			if (score > bestScore) {
				bestScore = score;
				bestPos = cand;
			}
		}

		return bestPos;
	}

	XY Tank::ChooseRespawnPos() const {
		auto bounds = Scene::cArenaHalfSize - (Scene::cArenaWallMargin + 24.f);
		auto e = enemy.Lock();
		XY bestPos{ teamId == 0 ? -340.f : 340.f, 0.f };
		float bestDist2 = -1.f;

		for (int32_t i = 0; i < 12; ++i) {
			XY cand{ gg.rnd.Next(-bounds.x, bounds.x), gg.rnd.Next(-bounds.y, bounds.y) };
			if (!e) return cand;
			auto d2 = (cand - e->pos).Mag2();
			if (d2 > bestDist2) {
				bestDist2 = d2;
				bestPos = cand;
			}
		}
		return bestPos;
	}

	void Tank::ClampAndSeparate() {
		// keep clear of enemy tank so tanks never overlap
		if (auto e = enemy.Lock(); e && e->alive) {
			auto d = pos - e->pos;
			auto dist2 = d.Mag2();
			if (dist2 < cMinTankSeparation * cMinTankSeparation) {
				if (dist2 > 0.0001f) {
					auto dist = std::sqrtf(dist2);
					auto push = (cMinTankSeparation - dist) * 0.5f;
					pos += (d / dist) * push;
				}
				else {
					pos.x += (teamId == 0 ? -1.f : 1.f);
				}
			}
		}

		// clamp strictly inside arena walls
		auto bounds = Scene::cArenaHalfSize - Scene::cArenaWallMargin;
		pos.x = std::clamp(pos.x, -bounds.x, bounds.x);
		pos.y = std::clamp(pos.y, -bounds.y, bounds.y);
	}

	void Tank::UpdateAim() {
		if (auto e = enemy.Lock(); e && e->alive) {
			auto d = e->pos - pos;
			auto dist = d.Mag();
			// lead enemy velocity slightly for smarter shots
			auto flightFrames = dist / Bullet::cMoveFrameDistance;
			auto predicted = e->pos + e->vel * (flightFrames * 0.55f);
			auto leadVec = predicted - pos;
			auto targetRad = WrapRadians(std::atan2f(leadVec.y, leadVec.x) + aimErrorOffset);
			StepAngle(turretRadians, targetRad, cTurretTurnFrameStep);
			aimDiff = AngleDiff(targetRad, turretRadians);
		}
		else {
			// relax turret toward hull heading when opponent is respawning
			StepAngle(turretRadians, bodyRadians, cTurretTurnFrameStep * 0.5f);
			aimDiff = xx::gPI;
		}
		barrelPos = pos + xx::RotatePoint({ barrelDistance, 0.f }, turretRadians);
	}

	void Tank::MakeBullet() {
		scene->bullets.Emplace().Emplace()->Init(this);

		// muzzle flash sparks
		auto muzzlePos = pos + xx::RotatePoint({ barrelDistance + cBarrelMuzzleOffset, 0.f }, turretRadians);
		scene->SpawnSparks(muzzlePos, { 255, 238, 155 }, 5, 70.f, 190.f, 0.25f, 0.48f, 0.14f);

		// subtle chassis recoil kick
		impulse -= XY{ std::cosf(turretRadians), std::sinf(turretRadians) } * cRecoilKick;

		// slight variation for next shot aim offset
		aimErrorOffset = gg.rnd.Next(-0.085f, 0.085f);
	}

	void Tank::LifeStep() {
		XX_BEGIN(_life);

	LabAlive:
		while (alive) {
			if (invulnFrames > 0) --invulnFrames;
			MoveStep();
			UpdateAim();
			ShootStep();
			if (hitFlashing) {
				HitFlashStep();
			}
			XX_YIELD(_life);
		}

		// tank destroyed: award point to opponent, shake screen, spawn explosion
		vel = {};
		impulse = {};
		shooting = false;
		hitFlashing = false;
		colorplus = 1.f;
		scene->scores[1 - teamId] += 1;
		scene->RefreshScoreUI();
		scene->shaker.Shake(10.f, 3.2f, scene->time + 0.32f);
		scene->SpawnSparks(pos, hullColor, 16, 80.f, 290.f, 0.45f, 0.95f, 0.55f);
		scene->SpawnSparks(pos, { 255, 215, 95 }, 14, 50.f, 230.f, 0.35f, 0.85f, 0.42f);

		// fade wreckage out
		while (alpha > 0.f) {
			alpha = std::max(0.f, alpha - cFadeStep);
			XX_YIELD(_life);
		}

		// wait before respawn
		for (_lifeCounter = 0; _lifeCounter < cRespawnWaitFrames; ++_lifeCounter) {
			XX_YIELD(_life);
		}

		// respawn at a safe spot away from opponent
		{
			auto spawnPos = ChooseRespawnPos();
			float faceRad = (teamId == 0) ? 0.f : xx::gPI;
			if (auto e = enemy.Lock(); e && e->alive) {
				auto d = e->pos - spawnPos;
				faceRad = std::atan2f(d.y, d.x);
			}
			pos = spawnPos;
			vel = {};
			impulse = {};
			bodyRadians = WrapRadians(faceRad);
			turretRadians = bodyRadians;
			barrelDistance = cBarrelMaxDistance;
			barrelPos = pos + xx::RotatePoint({ barrelDistance, 0.f }, turretRadians);
			hp = cMaxHp;
			alive = true;
			invulnFrames = cSpawnInvulnFrames;
			nextShootTime = scene->time + 0.55f;
			_move = 0;
			_shoot = 0;
			_hit = 0;
		}

		// fade back in
		while (alpha < 1.f) {
			alpha = std::min(1.f, alpha + cFadeStep);
			if (invulnFrames > 0) --invulnFrames;
			UpdateAim();
			XX_YIELD(_life);
		}
		alpha = 1.f;
		goto LabAlive;

		XX_END(_life);
	}

	void Tank::MoveStep() {
		XX_BEGIN(_move);

	LabChooseTarget:
		dodging = TryFindDodgeTarget(targetPos);
		if (!dodging) {
			targetPos = ChooseTacticalTarget();
		}
		_moveTimeout = dodging
			? int32_t(gg.cFps * 0.75f)
			: int32_t(gg.cFps * gg.rnd.Next(1.1f, 2.0f));

	LabDrive:
		{
			// react quickly if a new bullet threatens while cruising
			if (!dodging && (_moveTimeout % 12 == 0)) {
				XY dodgePos{};
				if (TryFindDodgeTarget(dodgePos)) {
					targetPos = dodgePos;
					dodging = true;
					_moveTimeout = int32_t(gg.cFps * 0.75f);
				}
			}

			auto d = targetPos - pos;
			auto dist = d.Mag();
			if (dist <= 18.f || _moveTimeout <= 0) {
				if (dodging) {
					dodging = false;
					goto LabChooseTarget;
				}
				goto LabPause;
			}

			auto desiredAngle = std::atan2f(d.y, d.x);
			StepAngle(bodyRadians, desiredAngle, cBodyTurnFrameStep);
			auto turnErr = std::abs(AngleDiff(desiredAngle, bodyRadians));

			// drive forward smoothly along hull heading, slowing into sharp turns & arrival
			auto alignFactor = std::max(0.2f, std::cosf(turnErr));
			auto arriveFactor = std::min(1.f, dist / 65.f);
			auto speedBoost = dodging ? 1.18f : 1.f;
			auto desiredVel = XY{ std::cosf(bodyRadians), std::sinf(bodyRadians) } * (cMoveFrameStep * alignFactor * arriveFactor * speedBoost);
			vel += (desiredVel - vel) * 0.14f;
			impulse *= 0.84f;

			pos += vel + impulse;
			ClampAndSeparate();
			--_moveTimeout;
		}
		XX_YIELD(_move);
		goto LabDrive;

	LabPause:
		// brief deceleration & pause before picking next maneuver
		for (_moveCounter = 0; _moveCounter < int32_t(gg.cFps * 0.16f); ++_moveCounter) {
			vel *= 0.85f;
			impulse *= 0.84f;
			pos += vel + impulse;
			ClampAndSeparate();
			XX_YIELD(_move);
		}
		goto LabChooseTarget;

		XX_END(_move);
	}

	void Tank::ShootStep() {
		XX_BEGIN(_shoot);

		while (true) {
			{
				auto e = enemy.Lock();
				if (e && e->alive && nextShootTime <= scene->time && std::abs(aimDiff) <= cAimShootThreshold) {
					break;
				}
			}
			XX_YIELD(_shoot);
		}

		// fire! (Test3 Cannon::ShootStep recoil sequence)
		shooting = true;
		barrelDistance = cBarrelMaxDistance;
		MakeBullet();

		// startup recoil
		while (barrelDistance > cBarrelMinDistance) {
			XX_YIELD(_shoot);
			barrelDistance -= cBarrelStartupMoveStep;
		}
		barrelDistance = cBarrelMinDistance;

		// stun pause
		for (_shootCounter = 0; _shootCounter < cBarrelShootStunCount; ++_shootCounter) {
			XX_YIELD(_shoot);
		}

		// recovery extend
		while (barrelDistance < cBarrelMaxDistance) {
			XX_YIELD(_shoot);
			barrelDistance += cBarrelRecoveryMoveStep;
		}
		barrelDistance = cBarrelMaxDistance;

		// cooldown & loop
		shooting = false;
		nextShootTime = scene->time + gg.rnd.Next(cShootCooldownMin, cShootCooldownMax);
		XX_YIELD_TO_BEGIN(_shoot);

		XX_END(_shoot);
	}

	void Tank::HitFlashStep() {
		XX_BEGIN(_hit);
		colorplus = cHitFlashPeak;
		while (colorplus > 1.f) {
			XX_YIELD(_hit);
			colorplus -= cHitFlashDecayStep;
		}
		colorplus = 1.f;
		hitFlashing = false;
		XX_END(_hit);
	}

	void Tank::Update() {
		LifeStep();
	}

	void Tank::DrawBody1() {
		if (alpha <= 0.f) return;
		auto& cam = scene->cam;
		auto& q = gg.Quad();
		auto a = uint8_t(255.f * alpha);
		xx::RGBA8 border{ 0, 0, 0, a };

		auto trackL = pos + xx::RotatePoint({ 0.f, -cTrackOffsetY }, bodyRadians);
		auto trackR = pos + xx::RotatePoint({ 0.f, cTrackOffsetY }, bodyRadians);

		q.DrawFrame(gg.tp2.pics_roundbox48, cam.ToGLPos(trackL), cBorderScale_Track * cam.scale, -bodyRadians, 1.f, border);
		q.DrawFrame(gg.tp2.pics_roundbox48, cam.ToGLPos(trackR), cBorderScale_Track * cam.scale, -bodyRadians, 1.f, border);
		q.DrawFrame(gg.tp2.pics_roundbox48, cam.ToGLPos(pos), cBorderScale_Hull * cam.scale, -bodyRadians, 1.f, border);
	}

	void Tank::DrawBody2() {
		if (alpha <= 0.f) return;
		auto& cam = scene->cam;
		auto& q = gg.Quad();
		auto drawAlpha = (invulnFrames > 0 && ((invulnFrames / 8) % 2 == 0)) ? alpha * 0.6f : alpha;

		xx::RGBA8 cTrack{}, cHull{}, cMark{};
		cTrack.SetPMAColor(trackColor, drawAlpha);
		cHull.SetPMAColor(hullColor, drawAlpha);
		cMark.SetPMAColor(frontMarkColor, drawAlpha);

		auto trackL = pos + xx::RotatePoint({ 0.f, -cTrackOffsetY }, bodyRadians);
		auto trackR = pos + xx::RotatePoint({ 0.f, cTrackOffsetY }, bodyRadians);
		auto frontPos = pos + xx::RotatePoint({ cFrontMarkOffsetX, 0.f }, bodyRadians);

		q.DrawFrame(gg.tp2.pics_roundbox48, cam.ToGLPos(trackL), cTrackScale * cam.scale, -bodyRadians, colorplus, cTrack);
		q.DrawFrame(gg.tp2.pics_roundbox48, cam.ToGLPos(trackR), cTrackScale * cam.scale, -bodyRadians, colorplus, cTrack);
		q.DrawFrame(gg.tp2.pics_roundbox48, cam.ToGLPos(pos), cHullScale * cam.scale, -bodyRadians, colorplus, cHull);
		q.DrawFrame(gg.tp2.pics_roundbox48, cam.ToGLPos(frontPos), cFrontMarkScale * cam.scale, -bodyRadians, colorplus, cMark);
	}

	void Tank::DrawTurret1() {
		if (alpha <= 0.f) return;
		auto& cam = scene->cam;
		auto& q = gg.Quad();
		auto a = uint8_t(255.f * alpha);
		xx::RGBA8 border{ 0, 0, 0, a };

		q.DrawFrame(gg.tp2.pics_circle64, cam.ToGLPos(pos), cBorderScale_Turret * cam.scale, -turretRadians, 1.f, border);
		q.DrawFrame(gg.tp2.pics_barrel32, cam.ToGLPos(barrelPos), cBorderScale_Barrel * cam.scale, -turretRadians, 1.f, border);
	}

	void Tank::DrawTurret2() {
		if (alpha <= 0.f) return;
		auto& cam = scene->cam;
		auto& q = gg.Quad();
		auto drawAlpha = (invulnFrames > 0 && ((invulnFrames / 8) % 2 == 0)) ? alpha * 0.6f : alpha;

		xx::RGBA8 cTurret{}, cBarrel{};
		cTurret.SetPMAColor(turretColor, drawAlpha);
		cBarrel.SetPMAColor(hullColor, drawAlpha);

		q.DrawFrame(gg.tp2.pics_barrel32, cam.ToGLPos(barrelPos), cBarrelScale * cam.scale, -turretRadians, colorplus, cBarrel);
		q.DrawFrame(gg.tp2.pics_circle64, cam.ToGLPos(pos), cTurretScale * cam.scale, -turretRadians, colorplus, cTurret);
	}

	void Tank::DrawHPBar() {
		if (!alive || alpha < 0.99f) return;
		auto& cam = scene->cam;
		auto barSize = XY{ 62.f, 10.f } * cam.scale;
		auto barPos = cam.ToGLPos(pos + XY{ 0.f, -46.f }) - XY{ barSize.x * 0.5f, 0.f };
		auto ratio = float(hp) / float(cMaxHp);
		xx::RGBA8 fg{ turretColor.r, turretColor.g, turretColor.b, 255 };
		gg.HPBar().Alloc()->Fill(barPos, barSize
			, { 15, 18, 22, 255 }
			, { 40, 44, 50, 255 }
			, fg
			, ratio);
	}

	/*****************************************************************************************/
	/*****************************************************************************************/

	void Bullet::Init(Tank* shooter_) {
		scene = shooter_->scene;
		shooter = xx::WeakFromThis(shooter_);
		teamId = shooter_->teamId;
		radians = shooter_->turretRadians;
		pos = shooter_->pos + xx::RotatePoint({ shooter_->barrelDistance + Tank::cBarrelMuzzleOffset, 0.f }, radians);
		inc.x = std::cosf(radians) * cMoveFrameDistance;
		inc.y = std::sinf(radians) * cMoveFrameDistance;
		deadTime = scene->time + cMaxLife;
		alpha = 1.f;
		baseColor = shooter_->bulletColor;
		color.SetPMAColor(baseColor, alpha);
	}

	void Bullet::Step() {
		XX_BEGIN(_1);
		while (deadTime > scene->time) {
			XX_YIELD(_1);
			pos += inc;

			// hit enemy tank
			{
				auto& target = scene->tanks[1 - teamId];
				if (target->CanBeHit()) {
					auto hitDist = Tank::cHitRadius + cHitRadius;
					if ((target->pos - pos).Mag2() <= hitDist * hitDist) {
						target->OnHit(this);
						scene->SpawnSparks(pos, baseColor, 8, 70.f, 220.f, 0.25f, 0.55f, 0.24f);
						alpha = 0.f;
						color.SetPMAColor(baseColor, 0.f);
						return;
					}
				}
			}

			// hit arena wall
			if (std::abs(pos.x) >= Scene::cArenaHalfSize.x - cHitRadius
				|| std::abs(pos.y) >= Scene::cArenaHalfSize.y - cHitRadius) {
				scene->SpawnSparks(pos, baseColor, 5, 50.f, 150.f, 0.2f, 0.42f, 0.18f);
				alpha = 0.f;
				color.SetPMAColor(baseColor, 0.f);
				return;
			}
		}

		// natural fade-out with damping (Test3 style)
		while (alpha > 0.f) {
			XX_YIELD(_1);
			inc *= cDampingMul;
			pos += inc;
			alpha = std::max(0.f, alpha - cAlphaStep);
			color.SetPMAColor(baseColor, alpha);
		}
		color.SetPMAColor(baseColor, (alpha = 0.f));
		XX_END(_1);
	}

	int32_t Bullet::Update() {
		Step();
		return alpha <= 0.f;
	}

	void Bullet::Draw1() {
		if (alpha <= 0.f) return;
		auto& cam = scene->cam;
		gg.Quad().DrawFrame(gg.tp2.pics_circle32, cam.ToGLPos(pos)
			, cBorderScale_Body * cam.scale, -radians, 1.f, { 0, 0, 0, color.a });
	}

	void Bullet::Draw2() {
		if (alpha <= 0.f) return;
		auto& cam = scene->cam;
		gg.Quad().DrawFrame(gg.tp2.pics_circle32, cam.ToGLPos(pos)
			, cScale * cam.scale, -radians, 1.f, color);
	}

	/*****************************************************************************************/
	/*****************************************************************************************/

	void Particle::Init(Scene* scene_, XY pos_, XY inc_, float scale_, xx::RGB8 baseColor_, float lifeSec_, float damping_) {
		scene = scene_;
		pos = pos_;
		inc = inc_;
		scale = scale_;
		baseColor = baseColor_;
		damping = damping_;
		alpha = 1.f;
		alphaStep = 1.f / std::max(1.f, lifeSec_ * gg.cFps);
		color.SetPMAColor(baseColor, alpha);
	}

	void Particle::Step() {
		XX_BEGIN(_1);
		while (alpha > 0.f) {
			XX_YIELD(_1);
			pos += inc;
			inc *= damping;
			alpha = std::max(0.f, alpha - alphaStep);
			color.SetPMAColor(baseColor, alpha);
		}
		color.SetPMAColor(baseColor, (alpha = 0.f));
		XX_END(_1);
	}

	int32_t Particle::Update() {
		Step();
		return alpha <= 0.f;
	}

	void Particle::Draw1() {
		if (alpha <= 0.f) return;
		auto& cam = scene->cam;
		auto s = scale * (0.4f + 0.6f * alpha);
		auto borderScale = (cBodyHeight * s + cBorderWidth * 2.f) / cBodyHeight;
		gg.Quad().DrawFrame(gg.tp2.pics_circle32, cam.ToGLPos(pos)
			, borderScale * cam.scale, 0.f, 1.f, { 0, 0, 0, color.a });
	}

	void Particle::Draw2() {
		if (alpha <= 0.f) return;
		auto& cam = scene->cam;
		auto s = scale * (0.4f + 0.6f * alpha);
		gg.Quad().DrawFrame(gg.tp2.pics_circle32, cam.ToGLPos(pos)
			, s * cam.scale, 0.f, 1.f, color);
	}

}

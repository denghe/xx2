#include "pch.h"
#include "scene_test1.h"
#include "scene_mainmenu.h"

namespace Test1 {

	void Scene::Init() {
		ui.Emplace()->InitRoot(gg.scale);
		cam.Init(gg.scale, 1.f, 0);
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
	}

	void Scene::Draw() {
		// draw call should be > 30000, fps < 40
		for (size_t i = 0; i < 15000; i++) {
			gg.Quad().DrawFrame(gg.tp1.pics_p64, cam.ToGLPos({ -300, 0 }), cam.scale * 5);
			gg.Quad().DrawFrame(gg.tp2.pics_p64, cam.ToGLPos({ 300, 0 }), cam.scale * 5);
			gg.Quad().DrawFrame(gg.tp1.pics_a64, cam.ToGLPos({ -300, 0 }), cam.scale * 5, time);
		}

		// ...
		gg.DrawNode(ui);
	}

	void Scene::OnResize(bool modeChanged_) {
		ui->Resize(gg.scale);
		cam.SetBaseScale(gg.scale);
	}

}

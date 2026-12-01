#include "pch.h"
#include "scene_mainmenu.h"
#include "scene_test1.h"
#include "scene_test2.h"
#include "scene_test3.h"
#include "scene_test4.h"
#include "scene_test5.h"
#include "scene_test6.h"
#include "scene_test7.h"
#include "scene_test11.h"
#include "scene_test12.h"
// ...

void Scene_MainMenu::Init() {
	MakeUI();
}

void Scene_MainMenu::MakeUI() {
	// init ui
	static constexpr float cLineHeight{ 100 };
	static constexpr float cItemHeight{ 80 };
	static constexpr float cMargin{ 20 };

	auto basePos = gg.p5;
	auto offset = basePos + XY{ 0, 500 };
	auto anchor = gg.a5;
	auto fontSize = cItemHeight - gg.embed.cfg_s9bN->paddings.TopBottom();
	auto titleText = "texture packer to code tests";
	auto fontSize2 = fontSize * 2;

	ui.Emplace()->InitRoot(gg.scale);

	offset.y -= cLineHeight * 1.f;
	ui->Make<xx::LabelButton>()->Init(2, offset, anchor, fontSize)("test1").onClicked = [this] {
		gg.MakeScene<Test1::Scene>()->Init();
	};
	offset.y -= cLineHeight * 1.f;
	ui->Make<xx::LabelButton>()->Init(2, offset, anchor, fontSize)("test2").onClicked = [this] {
		gg.MakeScene<Test2::Scene>()->Init();
	};
	offset.y -= cLineHeight * 1.f;
	ui->Make<xx::LabelButton>()->Init(2, offset, anchor, fontSize)("test3").onClicked = [this] {
		gg.MakeScene<Test3::Scene>()->Init();
	};
	offset.y -= cLineHeight * 1.f;
	ui->Make<xx::LabelButton>()->Init(2, offset, anchor, fontSize)("test4").onClicked = [this] {
		gg.MakeScene<Test4::Scene>()->Init();
	};
	offset.y -= cLineHeight * 1.f;
	ui->Make<xx::LabelButton>()->Init(2, offset, anchor, fontSize)("test5").onClicked = [this] {
		gg.MakeScene<Test5::Scene>()->Init();
	};
	offset.y -= cLineHeight * 1.f;
	ui->Make<xx::LabelButton>()->Init(2, offset, anchor, fontSize)("test6").onClicked = [this] {
		gg.MakeScene<Test6::Scene>()->Init();
	};
	offset.y -= cLineHeight * 1.f;
	ui->Make<xx::LabelButton>()->Init(2, offset, anchor, fontSize)("test7").onClicked = [this] {
		gg.MakeScene<Test7::Scene>()->Init();
	};
	offset.y -= cLineHeight * 1.f;
	ui->Make<xx::LabelButton>()->Init(2, offset, anchor, fontSize)("test11").onClicked = [this] {
		gg.MakeScene<Test11::Scene>()->Init();
	};
	offset.y -= cLineHeight * 1.f;
	ui->Make<xx::LabelButton>()->Init(2, offset, anchor, fontSize)("test12").onClicked = [this] {
		gg.MakeScene<Test12::Scene>()->Init();
	};

	gg.clearColor = xx::RGBA8_Black;
}

void Scene_MainMenu::Update() {
	// handle inputs
	if (gg.keyboard[GLFW_KEY_ESCAPE](0.2f)) {
		if (auto node = ui->FindTopESCHandler(); node) {
			node->HandleESC();
		}
		else {
			gg.running = false;
		}
		return;
	}
}

void Scene_MainMenu::Draw() {
	gg.DrawNode(ui);
}

void Scene_MainMenu::OnResize(bool modeChanged_) {
	ui->Resize(gg.scale);
}

#pragma once
#include "pch.h"

struct Game : xx::GameBase {
	xx::Shared<xx::Node> ui;
	xx::Weak<xx::TextInput> input;
	xx::Weak<xx::Label> changedLabel, submittedLabel;
	bool testMode{};
	int32_t testFailures{};

	void Init() override;
	void GLInit() override;
	void Update() override;
	void Delay() override;
	void OnResize(bool modeChanged_) override;
	void RunTests();
};
extern Game gg;

#include "pch.h"
#include "game.h"
Game gg;

namespace {
	struct FocusProbe : xx::TextInput {
		std::function<void()> onLost = [] {};
		void OnKeyboardFocusLost() override {
			TextInput::OnKeyboardFocusLost();
			onLost();
		}
	};
}

int32_t main(int32_t argc, char** argv) {
	for (int32_t i = 1; i < argc; ++i) {
		if (std::string_view(argv[i]) == "--test") gg.testMode = true;
	}
	auto r = gg.Run();
	return r ? r : (gg.testFailures ? EXIT_FAILURE : EXIT_SUCCESS);
}

void Game::Init() {
	// Keep IME enabled so GLFW can deliver committed Unicode characters.
	title = "examples_textinput";
	windowSize = designSize = { 1280, 900 };
	clearColor = { 24, 29, 38, 255 };
}

void Game::GLInit() {
	// All fonts, skins and the solid pixel come from GameBase's embedded resources.
	ui.Emplace()->InitRoot(scale);
	ui->Make<xx::Label>()->Init(1, { -560, 390 }, a7, 48)("Text input");
	ui->Make<xx::Label>()->Init(1, { -560, 330 }, a7, 24)("Click to edit; drag or Shift+Arrows to select. Home / End move the caret.");
	ui->Make<xx::Label>()->Init(1, { -560, 297 }, a7, 24)("Ctrl/Cmd+A/C/X/V; Enter submits; Esc releases focus. Long text scrolls.");

	ui->Make<xx::Label>()->Init(1, { -560, 218 }, a4, 28)("Normal");
	input = ui->Make<xx::TextInput>();
	input->Init(10, { -330, 218 }, a4, { 890, 78 }, 32)
		.SetPlaceholder("Type here (Unicode supported)");
	input->onChanged = [this](std::string const& txt) {
		auto s = xx::StringU8ToU32(txt);
		if (s.size() > 48) s = s.substr(0, 48) + U"...";
		changedLabel->SetText(U"Changed: " + s);
	};
	input->onSubmit = [this](std::string const& txt) {
		auto s = xx::StringU8ToU32(txt);
		if (s.size() > 48) s = s.substr(0, 48) + U"...";
		submittedLabel->SetText(U"Submitted: " + s);
	};

	ui->Make<xx::Label>()->Init(1, { -560, 112 }, a4, 28)("8 characters");
	ui->Make<xx::TextInput>()->Init(11, { -330, 112 }, a4, { 890, 78 }, 32)
		.SetMaxLength(8).SetPlaceholder("Limit counts Unicode code points");

	ui->Make<xx::Label>()->Init(1, { -560, 6 }, a4, 28)("Read only");
	auto readOnly = ui->Make<xx::TextInput>();
	readOnly->Init(12, { -330, 6 }, a4, { 890, 78 }, 32)
		.SetText("Select and copy this text; editing is disabled.");
	readOnly->readOnly = true;

	ui->Make<xx::Label>()->Init(1, { -560, -100 }, a4, 28)("Disabled");
	auto disabled = ui->Make<xx::TextInput>();
	disabled->Init(13, { -330, -100 }, a4, { 890, 78 }, 32)
		.SetText("This field cannot receive focus.");
	disabled->SetEnabledRecursive(false);

	changedLabel = ui->Make<xx::Label>();
	changedLabel->Init(1, { -560, -179 }, a7, 24)("Changed: ");
	submittedLabel = ui->Make<xx::Label>();
	submittedLabel->Init(1, { -560, -214 }, a7, 24)("Submitted: ");

	ui->Make<xx::Label>()->Init(1, { -560, -264 }, a7, 24)("Inside a scroll view: check clipping and caret visibility while editing.");
	auto sv = ui->Make<xx::ScrollView>();
	sv->Init(20, { -560, -410 }, a1, 1, { 1120, 112 }, { 1120, 112 });
	sv->MakeContent<xx::TextInput>()->Init(21, { 0, 17 }, a1, { 1100, 78 }, 32)
		.SetText("Nested clipping: use End, type more text, then Home to scroll back.");

	if (testMode) {
		RunTests();
		running = false;
	}
}

void Game::Update() {
	if (keyboard[GLFW_KEY_ESCAPE].Once()) running = false;
	DrawNode(ui);
}

void Game::Delay() {
	SleepSecs(1.f / 120.f - (glfwGetTime() - time));
}

void Game::OnResize(bool modeChanged_) {
	if (ui) ui->Resize(scale);
}

void Game::RunTests() {
	int32_t checks{};
	auto check = [&](bool ok, char const* name) {
		++checks;
		if (ok) return;
		++testFailures;
		xx::CoutN("FAILED: ", name);
	};
	auto key = [&](int32_t k, int32_t mods = 0) {
		HandleKey(k, GLFW_PRESS, mods);
		HandleKey(k, GLFW_RELEASE, mods);
	};

	xx::Shared<xx::Node> group = ui->Make<xx::Node>();
	group->Init(30);
	xx::Shared<xx::TextInput> a = group->Make<xx::TextInput>();
	a->Init(31, { -500, 200 }, a1, { 500, 78 }, 32);
	a->onFocus = [] {};
	xx::Shared<xx::TextInput> b = group->Make<xx::TextInput>();
	b->Init(32, { 20, 200 }, a1, { 500, 78 }, 32);
	b->onFocus = [] {};

	int32_t changes{}, submissions{};
	std::string lastChanged, lastSubmitted;
	a->onChanged = [&](std::string const& txt) {
		++changes;
		lastChanged = txt;
	};
	a->onSubmit = [&](std::string const& txt) {
		++submissions;
		lastSubmitted = txt;
	};

	a->SetText("abcd");
	check(a->GetText() == "abcd" && !changes, "SetText is silent");
	a->SetTextEx("abcd");
	check(!changes, "unchanged SetTextEx is silent");
	a->SetTextEx("abc");
	check(changes == 1 && lastChanged == "abc", "SetTextEx emits one change");

	std::u32string const unicode = U"A\u4E2D\U0001F600B";
	std::string const utf8 = "A\xE4\xB8\xAD\xF0\x9F\x98\x80" "B";
	a->SetText(utf8);
	check(a->GetText32() == unicode && a->GetText() == utf8, "UTF-8 round trip");
	a->SetText(std::u32string_view(unicode));
	check(a->GetText() == utf8, "UTF-32 setter");
	a->SetFocus();
	check(GetUIKeyboardHandler().pointer == a.pointer && a->focused, "keyboard focus acquired");
	a->SetCaretPosition(unicode.size());
	key(GLFW_KEY_BACKSPACE);
	check(a->GetText32() == U"A\u4E2D\U0001F600", "backspace removes one Unicode code point");
	key(GLFW_KEY_LEFT);
	key(GLFW_KEY_DELETE);
	check(a->GetText32() == U"A\u4E2D", "delete removes one Unicode code point");

	a->SetText("abcd").SetCaretPosition(2);
	HandleChar(U'X');
	check(a->GetText() == "abXcd" && a->GetCaretPosition() == 3, "insert at caret");
	key(GLFW_KEY_LEFT);
	key(GLFW_KEY_DELETE);
	check(a->GetText() == "abcd", "delete after caret");
	key(GLFW_KEY_BACKSPACE);
	check(a->GetText() == "acd", "backspace before caret");
	key(GLFW_KEY_HOME);
	check(a->GetCaretPosition() == 0, "Home moves to start");
	key(GLFW_KEY_BACKSPACE);
	check(a->GetText() == "acd", "backspace at start is harmless");
	key(GLFW_KEY_END);
	check(a->GetCaretPosition() == 3, "End moves to end");
	key(GLFW_KEY_DELETE);
	check(a->GetText() == "acd", "delete at end is harmless");
	key(GLFW_KEY_LEFT, GLFW_MOD_SHIFT);
	key(GLFW_KEY_LEFT, GLFW_MOD_SHIFT);
	HandleChar(U'Z');
	check(a->GetText() == "aZ", "typing replaces Shift selection");
	a->SetText("abcd").SetSelection(1, 3);
	HandleChar(U'Y');
	check(a->GetText() == "aYd", "typing replaces explicit selection");
	a->SelectAll();
	key(GLFW_KEY_DELETE);
	check(a->GetText().empty() && a->GetCaretPosition() == 0, "delete selection clears text");

	a->SetMaxLength(3).SetText(std::u32string_view(unicode));
	check(a->GetText32() == U"A\u4E2D\U0001F600", "length limit counts code points");
	a->SetCaretPosition(3);
	auto count = changes;
	HandleChar(U'X');
	check(a->GetText32().size() == 3 && changes == count, "full field rejects insertion silently");
	a->SetSelection(1, 3);
	HandleChar(U'X');
	check(a->GetText() == "AX", "selection replacement works at length limit");
	a->SetMaxLength(1);
	check(a->GetMaxLength() == 1 && a->GetText() == "A", "shrinking limit truncates existing text");
	a->SetMaxLength(0);
	a->SetText("a\r\nb\tc");
	check(a->GetText() == "abc", "single-line setter filters controls");
	auto before = a->GetText();
	HandleChar(U'\n');
	HandleChar(U'\t');
	HandleChar((char32_t)0xD800);
	HandleChar((char32_t)0x110000);
	check(a->GetText() == before, "character events reject controls and invalid scalars");
	a->SetText(std::string_view("\xF0\x9F", 2));
	check(a->GetText().empty(), "truncated UTF-8 is skipped safely");
	a->SetText(std::string_view("\x80" "X", 2));
	check(a->GetText() == "X", "invalid UTF-8 makes progress");

	a->SetText("abc").SetCaretPosition(3);
	HandleKey(GLFW_KEY_LEFT, GLFW_PRESS, 0);
	HandleKey(GLFW_KEY_LEFT, GLFW_REPEAT, 0);
	HandleKey(GLFW_KEY_LEFT, GLFW_RELEASE, 0);
	check(a->GetCaretPosition() == 1, "OS key repeat moves caret");
	HandleKey(GLFW_KEY_A, GLFW_PRESS, 0);
	check(!keyboard[GLFW_KEY_A], "focused input consumes game keyboard presses");
	HandleKey(GLFW_KEY_A, GLFW_RELEASE, 0);
	HandleKey(GLFW_KEY_ENTER, GLFW_PRESS, 0);
	HandleKey(GLFW_KEY_ENTER, GLFW_REPEAT, 0);
	HandleKey(GLFW_KEY_ENTER, GLFW_RELEASE, 0);
	check(submissions == 1 && lastSubmitted == "abc", "Enter submits once, without key-repeat submissions");

	// Preserve an existing text clipboard. Skip when it contains another format.
	if (auto clip = glfwGetClipboardString(wnd)) {
		std::string clipboardBackup = clip;
#ifdef __APPLE__
		constexpr int32_t shortcut = GLFW_MOD_SUPER;
#else
		constexpr int32_t shortcut = GLFW_MOD_CONTROL;
#endif
		a->SetText("clipboard");
		key(GLFW_KEY_A, shortcut);
		key(GLFW_KEY_C, shortcut);
		auto copied = glfwGetClipboardString(wnd);
		check(copied && std::string_view(copied) == "clipboard", "select all and copy");
		key(GLFW_KEY_X, shortcut);
		check(a->GetText().empty(), "cut removes selection");
		key(GLFW_KEY_V, shortcut);
		check(a->GetText() == "clipboard", "paste inserts clipboard text");
		a->SetMaxLength(3).SetText("");
		key(GLFW_KEY_V, shortcut);
		check(a->GetText() == "cli", "paste observes length limit");
		a->SetMaxLength(0);
		glfwSetClipboardString(wnd, "a\r\nb\tc");
		a->SelectAll();
		key(GLFW_KEY_V, shortcut);
		check(a->GetText() == "abc", "paste filters line breaks and tabs");
		glfwSetClipboardString(wnd, clipboardBackup.c_str());
	}
	else {
		xx::CoutN("SKIPPED: clipboard checks (no restorable text clipboard)");
	}

	a->SetText("read only");
	a->readOnly = true;
	a->SelectAll();
	count = changes;
	HandleChar(U'X');
	key(GLFW_KEY_BACKSPACE);
	key(GLFW_KEY_DELETE);
	check(a->GetText() == "read only" && changes == count, "read-only field rejects user edits");
	a->SetText("programmatic");
	check(a->GetText() == "programmatic", "read-only field permits programmatic changes");
	a->readOnly = false;

	b->SetFocus();
	check(!a->focused && b->focused && GetUIKeyboardHandler().pointer == b.pointer, "only one input owns keyboard focus");
	b->SetText("");
	HandleChar(U'B');
	check(b->GetText() == "B" && a->GetText() == "programmatic", "characters reach only focused input");
	key(GLFW_KEY_ESCAPE);
	check(!GetUIKeyboardHandler() && !b->focused && !keyboard[GLFW_KEY_ESCAPE], "Escape releases focus and is consumed");
	key(GLFW_KEY_Z);
	check(!keyboard[GLFW_KEY_Z], "unfocused key release clears keyboard state");
	HandleKey(GLFW_KEY_Z, GLFW_PRESS, 0);
	check(keyboard[GLFW_KEY_Z], "unfocused keyboard presses reach game");
	HandleKey(GLFW_KEY_Z, GLFW_RELEASE, 0);

	a->SetFocus();
	HandleMouseMove({ 600, -430 });
	HandleMouseButtonPressed(GLFW_MOUSE_BUTTON_LEFT);
	HandleMouseButtonReleased(GLFW_MOUSE_BUTTON_LEFT);
	check(!GetUIKeyboardHandler() && !a->focused, "outside click releases keyboard focus");
	a->SetFocus();
	HandleMouseMove(b->worldMinXY + b->worldSize * 0.5f);
	HandleMouseButtonPressed(GLFW_MOUSE_BUTTON_LEFT);
	HandleMouseButtonReleased(GLFW_MOUSE_BUTTON_LEFT);
	check(b->focused && !a->focused, "mouse click switches input focus");
	a->SetText("abcd");
	group->scale = { 1.1f, 1.2f };
	group->FillTransRecursive();
	auto pointAtCaret = [&](size_t position) {
		float x{};
		for (size_t i = 0; i < position; ++i) {
			x += embed.font_sys->Get(a->GetText32()[i])->xadvance * 32.f / embed.font_sys->fontSize;
		}
		return a->worldMinXY + XY{ a->GetCfg()->paddings.left + x, a->size.y * 0.5f } * a->worldScale;
	};
	HandleMouseMove(pointAtCaret(1));
	HandleMouseButtonPressed(GLFW_MOUSE_BUTTON_LEFT);
	check(a->focused && a->GetCaretPosition() == 1, "mouse click positions caret under ancestor scaling");
	HandleMouseMove(pointAtCaret(3));
	a->Update();
	HandleMouseButtonReleased(GLFW_MOUSE_BUTTON_LEFT);
	a->Update();
	HandleChar(U'X');
	check(a->GetText() == "aXd", "mouse drag selects text under ancestor scaling");
	a->SetText("abcd").SetCaretPosition(1);
	HandleKey(GLFW_KEY_LEFT_SHIFT, GLFW_PRESS, GLFW_MOD_SHIFT);
	HandleMouseMove(pointAtCaret(3));
	HandleMouseButtonPressed(GLFW_MOUSE_BUTTON_LEFT);
	HandleMouseButtonReleased(GLFW_MOUSE_BUTTON_LEFT);
	a->Update();
	HandleKey(GLFW_KEY_LEFT_SHIFT, GLFW_RELEASE, 0);
	HandleChar(U'X');
	check(a->GetText() == "aXd", "Shift click extends selection while input consumes keyboard state");
	group->scale = 1;
	group->FillTransRecursive();
	a->LostFocus();
	a->visible = false;
	a->SetFocus();
	check(!GetUIKeyboardHandler() && !a->focused, "hidden input refuses programmatic focus");
	a->visible = true;

	auto probe = group->Make<FocusProbe>();
	probe->Init(33, { -500, 0 }, a1, { 500, 78 }, 32);
	probe->onFocus = [] {};
	probe->SetFocus();
	probe->onLost = [&] { b->SetFocus(); };
	a->SetFocus();
	check(GetUIKeyboardHandler().pointer == b.pointer && b->focused && !a->focused && !probe->focused,
		"focus change respects redirection from previous input's lost-focus callback");
	probe->onLost = [] {};

	a->SetFocus();
	a->enabled = false;
	before = a->GetText();
	HandleChar(U'X');
	check(!GetUIKeyboardHandler() && !a->focused && a->GetText() == before, "disabled input loses focus before input dispatch");
	a->SetFocus();
	check(!GetUIKeyboardHandler(), "disabled input refuses focus");
	a->enabled = true;
	a->SetFocus();
	group->visible = false;
	HandleChar(U'X');
	check(!GetUIKeyboardHandler() && !a->focused, "hidden ancestor releases focus");
	group->visible = true;
	a->SetFocus();
	group->enabled = false;
	HandleChar(U'X');
	check(!GetUIKeyboardHandler() && !a->focused, "disabled ancestor releases focus");
	group->enabled = true;
	a->SetFocus();
	group->SwapRemove();
	HandleChar(U'X');
	check(!GetUIKeyboardHandler() && !a->focused, "detached ancestor releases focus");
	ui->Add(group);
	a->SetFocus();
	a->SwapRemove();
	HandleChar(U'X');
	check(!GetUIKeyboardHandler() && !a->focused, "removed input releases focus");
	group->Add(a);
	b->SetFocus();
	b->SwapRemove();
	b.Reset();
	check(!GetUIKeyboardHandler(), "destroyed input leaves no dangling keyboard handler");

	// Draw a TextInput under an existing scissor and verify the GL state survives.
	a->SetText("Long text that must be clipped inside the input's content rectangle.");
	a->SetFocus();
	a->SetCaretPosition(a->GetText32().size());
	ShaderEnd();
	std::array<GLint, 4> box{
		(GLint)(worldMaxXY.x + a->worldMinXY.x + 20),
		(GLint)(worldMaxXY.y + a->worldMinXY.y + 10), 200, 60
	}, actual{};
	glScissor(box[0], box[1], box[2], box[3]);
	glEnable(GL_SCISSOR_TEST);
	a->Draw();
	ShaderEnd();
	glGetIntegerv(GL_SCISSOR_BOX, actual.data());
	check(glIsEnabled(GL_SCISSOR_TEST) && actual == box, "nested clipping restores existing scissor state");
	glDisable(GL_SCISSOR_TEST);
	a->Draw();
	ShaderEnd();
	check(!glIsEnabled(GL_SCISSOR_TEST), "input clipping restores disabled scissor state");
	a->LostFocus();
	group->SwapRemove();

	xx::CoutN("TextInput: ", checks, " checks, ", testFailures, " failures.");
}

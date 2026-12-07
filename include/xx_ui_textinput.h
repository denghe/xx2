#pragma once
#include "xx_ui_button.h"
#include "xx_bmfont.h"

namespace xx {

	// Single line editor. Positions and maxLength count Unicode code points.
	// GLFW supplies committed characters; leave IME enabled when using this control.
	struct TextInput : InteractionNode {
		static constexpr int32_t cTypeId{ 19 };

		bool readOnly{};
		RGBA8 color{ RGBA8_White }, placeholderColor{ 160, 160, 160, 255 };
		RGBA8 caretColor{ RGBA8_White }, selectionColor{ 45, 100, 180, 180 };
		std::function<void(std::string const&)> onChanged = [](std::string const&) {};
		std::function<void(std::string const&)> onSubmit = [](std::string const&) {};

		TextInput& Init(int32_t z_, XY position_, XY anchor_, XY size_, float fontSize_ = 32
			, Shared<Scale9Config> cfgNormal_ = GameBase::instance->embed.cfg_s9bN
			, Shared<Scale9Config> cfgHighlight_ = GameBase::instance->embed.cfg_s9bH);

		// SetText is silent; SetTextEx also calls onChanged when the value changes.
		TextInput& SetText(std::string_view txt_);
		TextInput& SetText(std::u32string_view txt_);
		TextInput& SetTextEx(std::string_view txt_);
		TextInput& SetTextEx(std::u32string_view txt_);
		TextInput& SetPlaceholder(std::string_view txt_);
		TextInput& SetPlaceholder(std::u32string_view txt_);
		std::string GetText() const;
		std::u32string const& GetText32() const;
		TextInput& SetFont(Shared<BMFont> bmf_);
		TextInput& SetFontSize(float fontSize_);
		TextInput& SetMaxLength(size_t maxLength_); // 0: unlimited; truncation is silent
		size_t GetMaxLength() const;
		TextInput& SetCaretPosition(size_t position_, bool selecting_ = false);
		size_t GetCaretPosition() const;
		TextInput& SetSelection(size_t anchor_, size_t caret_);
		TextInput& SelectAll();

		void ApplyCfg() override;
		void SetFocus() override;
		void LostFocus() override;
		void OnKeyboardFocusLost() override;
		int32_t OnKey(int32_t key_, int32_t action_, int32_t mods_) override;
		void OnChar(char32_t c_) override;
		int32_t OnMouseDown(int32_t btnId_) override;
		int32_t OnMouseMove() override;
		int32_t Update() override;
		void Draw() override;

	private:
		std::u32string text, placeholder;
		Shared<BMFont> bmf = GameBase::instance->embed.font_sys;
		float fontSize{ 32 }, scrollX{}, blinkTime{};
		size_t maxLength{}, caret{}, selectionAnchor{};
		bool dragging{};
		int32_t modifiers{};
		std::vector<float> advances{ 0.f };
		// Draw all parts here so clipping also works inside ScrollView.
		Scale9 background;

		bool CanInput() const;
		void ApplyText();
		void EnsureCaretVisible();
		size_t MousePosToCaret();
		void ReplaceSelection(std::u32string_view txt_);
	};
}

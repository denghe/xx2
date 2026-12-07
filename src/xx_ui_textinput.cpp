#pragma once
#include "xx_ui_textinput.h"
#include "xx_string.h"

namespace xx {

	namespace {
		bool TextInputCharAllowed(char32_t c) {
			return c >= 32 && !(c >= 0x7f && c < 0xa0) && c <= 0x10ffff
				&& !(c >= 0xd800 && c <= 0xdfff) && c != 0x2028 && c != 0x2029;
		}

		std::u32string TextInputFilter(std::u32string_view txt, size_t limit = 0) {
			std::u32string r;
			for (auto c : txt) {
				if (!TextInputCharAllowed(c)) continue;
				r += c;
				if (limit && r.size() == limit) break;
			}
			return r;
		}

		// Clipboard data may contain malformed UTF-8. Always advance and check bounds.
		std::u32string TextInputDecode(std::string_view txt) {
			std::u32string r;
			for (size_t i = 0; i < txt.size();) {
				auto b = (uint8_t)txt[i++];
				char32_t c = b;
				int32_t n{};
				char32_t min{};
				if (b < 0x80) {}
				else if (b >= 0xc2 && b <= 0xdf) { c = b & 0x1f; n = 1; min = 0x80; }
				else if (b >= 0xe0 && b <= 0xef) { c = b & 0x0f; n = 2; min = 0x800; }
				else if (b >= 0xf0 && b <= 0xf4) { c = b & 0x07; n = 3; min = 0x10000; }
				else continue;
				if (txt.size() - i < (size_t)n) continue;
				bool valid = true;
				for (int32_t j = 0; j < n; ++j) {
					auto t = (uint8_t)txt[i + j];
					if ((t & 0xc0) != 0x80) { valid = false; break; }
					c = (c << 6) | (t & 0x3f);
				}
				if (!valid) continue;
				i += n;
				if (c >= min && TextInputCharAllowed(c)) r += c;
			}
			return r;
		}
	}

	TextInput& TextInput::Init(int32_t z_, XY position_, XY anchor_, XY size_, float fontSize_
		, Shared<Scale9Config> cfgNormal_, Shared<Scale9Config> cfgHighlight_) {
		assert(typeId == cTypeId);
		assert(children.Empty());
		assert(fontSize_ > 0 && bmf && bmf->fontSize > 0);
		cfgNormal = std::move(cfgNormal_);
		cfgHighlight = std::move(cfgHighlight_);
		fontSize = fontSize_;
		InitDerived<TextInput>(z_, position_, anchor_, 1, size_);
		ApplyText();
		ApplyCfg();
		return *this;
	}

	TextInput& TextInput::SetText(std::string_view txt_) {
		return SetText(TextInputDecode(txt_));
	}

	TextInput& TextInput::SetText(std::u32string_view txt_) {
		text = TextInputFilter(txt_, maxLength);
		caret = selectionAnchor = text.size();
		ApplyText();
		return *this;
	}

	TextInput& TextInput::SetTextEx(std::string_view txt_) {
		return SetTextEx(TextInputDecode(txt_));
	}

	TextInput& TextInput::SetTextEx(std::u32string_view txt_) {
		auto bak = text;
		SetText(txt_);
		if (bak != text) onChanged(GetText());
		return *this;
	}

	TextInput& TextInput::SetPlaceholder(std::string_view txt_) {
		return SetPlaceholder(TextInputDecode(txt_));
	}

	TextInput& TextInput::SetPlaceholder(std::u32string_view txt_) {
		placeholder = TextInputFilter(txt_);
		return *this;
	}

	std::string TextInput::GetText() const { return StringU32ToU8(text); }
	std::u32string const& TextInput::GetText32() const { return text; }
	size_t TextInput::GetMaxLength() const { return maxLength; }
	size_t TextInput::GetCaretPosition() const { return caret; }

	TextInput& TextInput::SetFont(Shared<BMFont> bmf_) {
		assert(bmf_ && bmf_->fontSize > 0);
		bmf = std::move(bmf_);
		ApplyText();
		return *this;
	}

	TextInput& TextInput::SetFontSize(float fontSize_) {
		assert(fontSize_ > 0);
		fontSize = fontSize_;
		ApplyText();
		return *this;
	}

	TextInput& TextInput::SetMaxLength(size_t maxLength_) {
		maxLength = maxLength_;
		if (maxLength && text.size() > maxLength) text.resize(maxLength);
		caret = std::min(caret, text.size());
		selectionAnchor = std::min(selectionAnchor, text.size());
		ApplyText();
		return *this;
	}

	TextInput& TextInput::SetCaretPosition(size_t position_, bool selecting_) {
		caret = std::min(position_, text.size());
		if (!selecting_) selectionAnchor = caret;
		blinkTime = GameBase::instance->time;
		EnsureCaretVisible();
		return *this;
	}

	TextInput& TextInput::SetSelection(size_t anchor_, size_t caret_) {
		selectionAnchor = std::min(anchor_, text.size());
		return SetCaretPosition(caret_, true);
	}

	TextInput& TextInput::SelectAll() { return SetSelection(0, text.size()); }

	void TextInput::ApplyText() {
		advances.clear();
		advances.push_back(0.f);
		auto s = fontSize / bmf->fontSize;
		for (auto c : text) {
			auto r = bmf->Get(c);
			advances.push_back(advances.back() + (r ? r->xadvance * s : fontSize));
		}
		blinkTime = GameBase::instance->time;
		if (cfgNormal) EnsureCaretVisible();
	}

	void TextInput::EnsureCaretVisible() {
		auto width = std::max(0.f, size.x - GetCfg()->paddings.LeftRight());
		auto x = advances[caret];
		scrollX = std::clamp(scrollX, 0.f, std::max(0.f, advances.back() + 2.f - width));
		if (x < scrollX) scrollX = x;
		else if (x + 2.f > scrollX + width) scrollX = std::max(0.f, x + 2.f - width);
	}

	void TextInput::ApplyCfg() {
		background.cfg = *GetCfg();
		EnsureCaretVisible();
	}

	bool TextInput::CanInput() const {
		if (!parent) return false;
		for (auto n = (Node const*)this; n; n = n->parent.TryGetPointer()) {
			if (!n->enabled || !n->visible) return false;
			if (n->parent.h && !n->parent) return false;
		}
		return true;
	}

	void TextInput::SetFocus() {
		if (!CanInput()) return;
		auto& g = *GameBase::instance;
		if (g.uiKeyboardHandler.TryGetPointer() == this) return;
		auto self = SharedFromThis(this);
		g.SetUIKeyboardHandler(WeakFromThis((MouseEventHandlerNode*)this));
		if (g.GetUIKeyboardHandler().pointer != this) return;
		focused = true;
		blinkTime = g.time;
		ApplyCfg();
		TryRegisterAutoUpdate();
		onFocus();
	}

	void TextInput::LostFocus() {
		auto& g = *GameBase::instance;
		if (g.uiKeyboardHandler.TryGetPointer() == this) {
			g.SetUIKeyboardHandler({});
			return;
		}
		focused = dragging = false;
		modifiers = 0;
		ApplyCfg();
	}

	void TextInput::OnKeyboardFocusLost() { LostFocus(); }

	void TextInput::ReplaceSelection(std::u32string_view txt_) {
		auto first = std::min(caret, selectionAnchor), last = std::max(caret, selectionAnchor);
		auto inserted = TextInputFilter(txt_);
		if (maxLength) inserted.resize(std::min(inserted.size(), maxLength - (text.size() - (last - first))));
		if (first == last && inserted.empty()) return;
		auto bak = text;
		text.replace(first, last - first, inserted);
		caret = selectionAnchor = first + inserted.size();
		ApplyText();
		if (bak != text) onChanged(GetText());
	}

	void TextInput::OnChar(char32_t c_) {
		if (!focused || !CanInput() || readOnly || !TextInputCharAllowed(c_)) return;
		ReplaceSelection(std::u32string_view(&c_, 1));
	}

	int32_t TextInput::OnKey(int32_t key_, int32_t action_, int32_t mods_) {
		if (!focused || !CanInput()) return 0;
		modifiers = mods_;
		if (action_ == GLFW_RELEASE) return 1;
		bool shift = (mods_ & GLFW_MOD_SHIFT) != 0;
#ifdef __APPLE__
		bool command = (mods_ & GLFW_MOD_SUPER) != 0;
#else
		bool command = (mods_ & GLFW_MOD_CONTROL) != 0;
#endif
		auto& g = *GameBase::instance;
		if (command && key_ == GLFW_KEY_A) SelectAll();
		else if (command && (key_ == GLFW_KEY_C || key_ == GLFW_KEY_X)) {
			auto first = std::min(caret, selectionAnchor), last = std::max(caret, selectionAnchor);
			if (first != last && g.wnd) {
				auto s = StringU32ToU8(std::u32string_view(text).substr(first, last - first));
				glfwSetClipboardString(g.wnd, s.c_str());
				if (key_ == GLFW_KEY_X && !readOnly) ReplaceSelection({});
			}
		}
		else if (command && key_ == GLFW_KEY_V) {
			if (!readOnly && g.wnd) {
				if (auto s = glfwGetClipboardString(g.wnd)) {
					auto decoded = TextInputDecode(s);
					if (!decoded.empty()) ReplaceSelection(decoded);
				}
			}
		}
		else if (key_ == GLFW_KEY_LEFT) {
			SetCaretPosition(!shift && caret != selectionAnchor ? std::min(caret, selectionAnchor) : (caret ? caret - 1 : 0), shift);
		}
		else if (key_ == GLFW_KEY_RIGHT) {
			SetCaretPosition(!shift && caret != selectionAnchor ? std::max(caret, selectionAnchor) : std::min(caret + 1, text.size()), shift);
		}
		else if (key_ == GLFW_KEY_HOME) SetCaretPosition(0, shift);
		else if (key_ == GLFW_KEY_END) SetCaretPosition(text.size(), shift);
		else if ((key_ == GLFW_KEY_BACKSPACE || key_ == GLFW_KEY_DELETE) && !readOnly) {
			if (caret == selectionAnchor) {
				if (key_ == GLFW_KEY_BACKSPACE && caret) selectionAnchor = caret - 1;
				else if (key_ == GLFW_KEY_DELETE && caret < text.size()) selectionAnchor = caret + 1;
			}
			ReplaceSelection({});
		}
		else if ((key_ == GLFW_KEY_ENTER || key_ == GLFW_KEY_KP_ENTER) && action_ == GLFW_PRESS) onSubmit(GetText());
		else if (key_ == GLFW_KEY_ESCAPE) LostFocus();
		return 1;
	}

	size_t TextInput::MousePosToCaret() {
		auto x = ToLocalPos(GameBase::instance->mousePos).x - GetCfg()->paddings.left + scrollX;
		for (size_t i = 0; i < text.size(); ++i) {
			if (x < (advances[i] + advances[i + 1]) * 0.5f) return i;
		}
		return text.size();
	}

	int32_t TextInput::OnMouseDown(int32_t btnId_) {
		if (btnId_ != GLFW_MOUSE_BUTTON_LEFT || !CanInput()) return 0;
		SetFocus();
		if (GameBase::instance->GetUIKeyboardHandler().pointer != this) return 1;
		auto& keys = GameBase::instance->keyboard;
		SetCaretPosition(MousePosToCaret(), (modifiers & GLFW_MOD_SHIFT)
			|| keys[GLFW_KEY_LEFT_SHIFT] || keys[GLFW_KEY_RIGHT_SHIFT]);
		dragging = true;
		return 1;
	}

	int32_t TextInput::OnMouseMove() { return CanInput() ? 1 : 0; }

	int32_t TextInput::Update() {
		auto& g = *GameBase::instance;
		if (g.GetUIKeyboardHandler().pointer != this) return 1;
		if (dragging) {
			if (!g.mouse[GLFW_MOUSE_BUTTON_LEFT]) dragging = false;
			else SetCaretPosition(MousePosToCaret(), true);
		}
		return 0;
	}

	void TextInput::Draw() {
		auto& g = *GameBase::instance;
		background.worldScale = worldScale;
		background.worldMinXY = worldMinXY;
		background.worldSize = worldSize;
		background.alpha = alpha;
		background.enabled = enabled;
		background.Draw();
		EnsureCaretVisible();
		auto& p = GetCfg()->paddings;
		auto contentSize = size - p.Total();
		if (contentSize.x <= 0 || contentSize.y <= 0 || worldScale.x <= 0 || worldScale.y <= 0) return;
		auto min = worldMinXY + p.LeftBottom() * worldScale;
		auto max = min + contentSize * worldScale;
		GLint clip[4]{ (GLint)ceilf(min.x + g.worldMaxXY.x), (GLint)ceilf(min.y + g.worldMaxXY.y)
			, (GLint)floorf(max.x + g.worldMaxXY.x), (GLint)floorf(max.y + g.worldMaxXY.y) };
		g.ShaderEnd();
		auto clipped = glIsEnabled(GL_SCISSOR_TEST);
		GLint bak[4]{};
		if (clipped) {
			glGetIntegerv(GL_SCISSOR_BOX, bak);
			clip[0] = std::max(clip[0], bak[0]);
			clip[1] = std::max(clip[1], bak[1]);
			clip[2] = std::min(clip[2], bak[0] + bak[2]);
			clip[3] = std::min(clip[3], bak[1] + bak[3]);
		}
		glEnable(GL_SCISSOR_TEST);
		glScissor(clip[0], clip[1], std::max(0, clip[2] - clip[0]), std::max(0, clip[3] - clip[1]));
		auto s = fontSize / bmf->fontSize;
		auto lineHeight = bmf->lineHeight * s;
		auto origin = min + XY{ -scrollX, (contentSize.y - lineHeight) * 0.5f } * worldScale;
		auto drawRect = [&](float x, float width, RGBA8 c) {
			c.a = (uint8_t)(c.a * alpha);
			g.Quad().DrawTinyFrame(g.embed.shape_dot, origin + XY{ x, 0 } * worldScale, 0
				, XY{ width, lineHeight } * worldScale, 0, enabled ? 1.f : 0.5f, c);
		};
		if (focused && caret != selectionAnchor) {
			auto first = std::min(caret, selectionAnchor), last = std::max(caret, selectionAnchor);
			drawRect(advances[first], advances[last] - advances[first], selectionColor);
		}
		auto c = text.empty() ? placeholderColor : color;
		c.a = (uint8_t)(c.a * alpha);
		float px{};
		for (auto ch : text.empty() ? placeholder : text) {
			if (auto r = bmf->Get(ch)) {
				if (r->width && r->height) {
					auto pos = origin + XY{ px + r->xoffset * s, lineHeight - (r->yoffset + r->height) * s } * worldScale;
					g.Quad().Draw(r->texId, { r->x, r->y, r->width, r->height }, pos, 0, worldScale * s, 0, enabled ? 1.f : 0.5f, c);
				}
				px += r->xadvance * s;
			}
			else px += fontSize;
		}
		if (focused && fmodf(g.time - blinkTime, 1.f) < 0.5f) drawRect(advances[caret], 2.f, caretColor);
		g.ShaderEnd();
		if (clipped) glScissor(bak[0], bak[1], bak[2], bak[3]);
		else glDisable(GL_SCISSOR_TEST);
	}
}

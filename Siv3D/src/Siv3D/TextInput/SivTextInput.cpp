//-----------------------------------------------
//
//	This file is part of the Siv3D Engine.
//
//	Copyright (c) 2008-2026 Ryo Suzuki
//	Copyright (c) 2016-2026 OpenSiv3D Project
//
//	Licensed under the MIT License.
//
//-----------------------------------------------

# include <algorithm>
# include <cmath>
# include <Siv3D/Char.hpp>
# include <Siv3D/Unicode.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/Renderer/IRenderer.hpp>
# include <Siv3D/Scene/SceneUtility.hpp>
# include <Siv3D/Unicode/TextHardBreak.hpp>
# include "ITextInput.hpp"

namespace s3d
{
	namespace detail
	{
		TextRange TextInputRange(const std::u16string_view text, const size_t begin, const size_t end) noexcept
		{
			size_t unit = 0;
			size_t index = 0;
			const auto advance = [&](const size_t limit)
			{
				while ((unit < limit) && (unit < text.size()))
				{
					if (Unicode::IsHighSurrogate(text[unit]) && ((unit + 1) < text.size())
						&& Unicode::IsLowSurrogate(text[unit + 1]))
					{
						if ((unit + 1) == limit) { break; }
						++unit;
					}
					++unit;
					++index;
				}
				return index;
			};
			return{ advance(begin), advance(end) };
		}

		Rect TextInputClientRect(const RectF& caret, const double scale, const Vec2 offset) noexcept
		{
			const Vec2 topLeft = (caret.pos * scale + offset);
			const Vec2 bottomRight = (topLeft + caret.size * scale);
			const int32 x = static_cast<int32>(std::floor(topLeft.x));
			const int32 y = static_cast<int32>(std::floor(topLeft.y));
			return{ x, y, Max(1, static_cast<int32>(std::ceil(bottomRight.x)) - x),
				Max(1, static_cast<int32>(std::ceil(bottomRight.y)) - y) };
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	Native input queue
	//
	////////////////////////////////////////////////////////////////

	void ISiv3DTextInput::pushChar(const char32 ch)
	{
		const std::lock_guard lock{ m_mutex };
		m_pendingRaw.push_back(ch);
	}

	void ISiv3DTextInput::pushText(const StringView text)
	{
		const std::lock_guard lock{ m_mutex };
		m_pendingRaw.append(text);
		m_pendingEditing.clear();
		m_pendingSelection = {};
		m_editingChanged = true;
	}

	void ISiv3DTextInput::setEditingText(const StringView text, const TextRange selection)
	{
		const std::lock_guard lock{ m_mutex };
		m_pendingEditing = text;
		m_pendingSelection = selection;
		m_editingChanged = true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	Frame state
	//
	////////////////////////////////////////////////////////////////

	bool ISiv3DTextInput::start()
	{
		if (m_active) { return true; }
		if (not setEnabled(true)) { return false; }

		m_active = true;
		m_ownsKeyboard = true;
		syncCaret();
		return true;
	}

	bool ISiv3DTextInput::stop()
	{
		if (not m_active) { return true; }
		if (not setEnabled(false)) { return false; }

		// Keep this frame's keyboard ownership through the next termination poll.
		m_active = false;
		m_raw.clear();
		m_editing.clear();
		m_selection = {};
		m_sceneCaret = { 8, 8, 1, 20 };
		m_clientCaret = { 0, 0, 0, 0 };

		const std::lock_guard lock{ m_mutex };
		m_pendingRaw.clear();
		m_pendingEditing.clear();
		m_editingChanged = false;
		return true;
	}

	void ISiv3DTextInput::update()
	{
		m_ownsKeyboard = m_active;
		if (not m_active) { return; }

		syncCaret();
		m_applied = false;
		m_raw.clear();

		const std::lock_guard lock{ m_mutex };
		m_pendingRaw.swap(m_raw);
		if (m_editingChanged)
		{
			m_pendingEditing.swap(m_editing);
			m_selection = m_pendingSelection;
			m_editingChanged = false;
		}
	}

	void ISiv3DTextInput::setSceneCaretRect(const RectF& rect)
	{
		if (not m_active) { return; }
		m_sceneCaret = rect;
		syncCaret();
	}

	void ISiv3DTextInput::syncCaret()
	{
		const auto [scale, view] = SIV3D_ENGINE(Renderer)->getLetterboxComposition();
		const Rect client = detail::TextInputClientRect(m_sceneCaret, scale, view.pos);
		if (m_clientCaret != client)
		{
			setCaretRect(client);
			m_clientCaret = client;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	updateText
	//
	////////////////////////////////////////////////////////////////

	size_t ISiv3DTextInput::updateText(String& text, size_t cursorPos, const TextInputMode mode)
	{
		cursorPos = Min(cursorPos, text.size());
		if (m_applied || m_raw.isEmpty()) { return cursorPos; }
		m_applied = true;

		m_graphemes.clear();
		const auto graphemeAt = [&](const size_t index)
		{
			if (m_graphemes.isEmpty())
			{
				Unicode::GraphemeRanges(text, m_graphemes);
			}
			return *std::partition_point(m_graphemes.begin(), m_graphemes.end(),
				[index](const TextRange range) { return (range.end <= index); });
		};

		const bool allowEnter = static_cast<bool>(mode & TextInputMode::AllowEnter);
		const auto isText = [allowEnter](const char32 ch) noexcept
		{
			return ((not IsControl(ch)) && (allowEnter || (not Unicode::IsHardBreak(ch))));
		};

		for (size_t i = 0; i < m_raw.size();)
		{
			const char32 ch = m_raw[i++];
			if (isText(ch))
			{
				// A committed run needs just one move of the suffix.
				const size_t begin = (i - 1);
				while ((i < m_raw.size()) && isText(m_raw[i])) { ++i; }
				text.insert(cursorPos, (m_raw.data() + begin), (i - begin));
				cursorPos += (i - begin);
			}
			else if ((allowEnter && ((ch == U'\r') || (ch == U'\n')))
				|| ((ch == U'\t') && (mode & TextInputMode::AllowTab)))
			{
				if ((ch == U'\r') && (i < m_raw.size()) && (m_raw[i] == U'\n')) { ++i; }
				text.insert(cursorPos, 1, ((ch == U'\t') ? U'\t' : U'\n'));
				++cursorPos;
			}
			else if (((ch == U'\b') && cursorPos && (mode & TextInputMode::AllowBackSpace))
				|| ((ch == U'\x7F') && (cursorPos < text.size()) && (mode & TextInputMode::AllowDelete)))
			{
				const size_t target = ((ch == U'\b') ? (cursorPos - 1) : cursorPos);
				const TextRange range = graphemeAt(target);
				text.erase(range.begin, (range.end - range.begin));
				cursorPos = range.begin;
			}
			else
			{
				continue;
			}

			// An edit can join both sides into one grapheme. Move past it
			// before the next command, reusing the ranges for deletion.
			m_graphemes.clear();
			if (cursorPos && (cursorPos < text.size()))
			{
				cursorPos = graphemeAt(cursorPos - 1).end;
			}
		}
		return cursorPos;
	}

	namespace TextInput
	{
		bool Start()
		{
			return SIV3D_ENGINE(TextInput)->start();
		}

		bool Stop()
		{
			return SIV3D_ENGINE(TextInput)->stop();
		}

		bool IsActive() noexcept
		{
			return SIV3D_ENGINE(TextInput)->isActive();
		}

		const String& GetRawInput() noexcept
		{
			return SIV3D_ENGINE(TextInput)->getRawInput();
		}

		const String& GetEditingText() noexcept
		{
			return SIV3D_ENGINE(TextInput)->getEditingText();
		}

		TextRange GetEditingSelection() noexcept
		{
			return SIV3D_ENGINE(TextInput)->getEditingSelection();
		}

		size_t UpdateText(String& text, const size_t cursorPos, const TextInputMode mode)
		{
			return SIV3D_ENGINE(TextInput)->updateText(text, cursorPos, mode);
		}

		void UpdateText(String& text, const TextInputMode mode)
		{
			(void)UpdateText(text, text.size(), mode);
		}

		void SetCaretRect(const RectF& rect)
		{
			SIV3D_ENGINE(TextInput)->setSceneCaretRect(rect);
		}
	}
}

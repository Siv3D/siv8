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

# pragma once
# include <mutex>
# include <Siv3D/TextInput.hpp>
# include <Siv3D/2DShapes.hpp>

namespace s3d
{
	namespace detail
	{
		// Translate native UTF-16 endpoints to the UTF-32 offsets of the marked text.
		[[nodiscard]]
		TextRange TextInputRange(std::u16string_view text, size_t begin, size_t end) noexcept;

		[[nodiscard]]
		Rect TextInputClientRect(const RectF& caret, double scale, Vec2 offset) noexcept;
	}

	class SIV3D_NOVTABLE ISiv3DTextInput
	{
	public:

		[[nodiscard]]
		static ISiv3DTextInput* Create();

		virtual ~ISiv3DTextInput() = default;

		// Engine thread.
		bool start();

		bool stop();

		[[nodiscard]]
		bool isActive() const noexcept { return m_active; }

		[[nodiscard]]
		bool ownsKeyboardThisFrame() const noexcept { return m_ownsKeyboard; }

		void update();

		[[nodiscard]]
		const String& getRawInput() const noexcept { return m_raw; }

		[[nodiscard]]
		const String& getEditingText() const noexcept { return m_editing; }

		[[nodiscard]]
		TextRange getEditingSelection() const noexcept { return m_selection; }

		[[nodiscard]]
		size_t updateText(String& text, size_t cursorPos, TextInputMode mode);

		void setSceneCaretRect(const RectF& rect);

		// Native callbacks. Do not hold the queue lock while calling the OS.
		void pushChar(char32 ch);

		void pushText(StringView text);

		void setEditingText(StringView text, TextRange selection = {});

	private:

		virtual bool setEnabled(bool enabled) = 0;

		virtual void setCaretRect(const Rect& rect) = 0;

		void syncCaret();

		std::mutex m_mutex;
		String m_pendingRaw;
		String m_pendingEditing;
		TextRange m_pendingSelection;
		bool m_editingChanged = false;

		String m_raw;
		String m_editing;
		TextRange m_selection;
		Array<TextRange> m_graphemes;
		RectF m_sceneCaret{ 8, 8, 1, 20 };
		Rect m_clientCaret{ 0, 0, 0, 0 };
		bool m_active = false;
		bool m_ownsKeyboard = false;
		bool m_applied = false;
	};
}

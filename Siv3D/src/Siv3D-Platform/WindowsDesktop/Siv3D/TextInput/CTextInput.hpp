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
# include <span>
# include <string>
# include <vector>
# include <Siv3D/Optional.hpp>
# include <Siv3D/TextInput/ITextInput.hpp>
# include <Siv3D/UnicodeConverter.hpp>
# include <Siv3D/Windows/Windows.hpp>
# include <imm.h>

namespace s3d
{
	namespace detail
	{
		[[nodiscard]]
		TextRange WindowsTextInputSelection(std::u16string_view text, std::span<const BYTE> attributes, LONG cursor);
	}

	class CTextInput final : public ISiv3DTextInput
	{
	public:

		bool setEnabled(bool enabled) override;

		void setCaretRect(const Rect& rect) override;

		// HWND thread, including both sides of the callback lifetime.
		void initOnWindowThread();

		void shutdownOnWindowThread();

		void onFocus(bool focused);

		[[nodiscard]]
		Optional<LRESULT> handleMessage(UINT message, WPARAM wParam, LPARAM& lParam);

	private:

		// Only the HWND thread accesses IMM handles, decoder and composition state.
		HWND m_hWnd = nullptr;
		HIMC m_originalContext = nullptr;
		RECT m_caret{ 0, 0, 1, 1 };
		bool m_enabled = false;
		bool m_focused = false;
		bool m_composing = false;
		bool m_discardReturn = false;
		bool m_discardEscape = false;
		UTF16toUTF32_Converter m_decoder;
		std::u16string m_immText;
		std::vector<BYTE> m_attributes;
		String m_converted;

		bool associate(HIMC context);

		void cancelComposition();

		void positionCandidates(DWORD index = 0) const;

		void onCharacter(char32 ch, LPARAM flags);

		bool readString(HIMC context, DWORD type);

		bool onComposition(LPARAM flags);
	};
}

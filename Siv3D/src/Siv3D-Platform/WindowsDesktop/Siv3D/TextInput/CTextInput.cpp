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

# include "CTextInput.hpp"
# include <Siv3D/Rect.hpp>
# include <Siv3D/ScopeExit.hpp>
# include <Siv3D/Unicode.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/EngineLog.hpp>
# include <Siv3D/Window/CWindow.hpp>

namespace s3d
{
	namespace detail
	{
		TextRange WindowsTextInputSelection(const std::u16string_view text, const std::span<const BYTE> attributes, const LONG cursor)
		{
			const auto target = [](const BYTE attribute)
			{
				return ((attribute == ATTR_TARGET_CONVERTED) || (attribute == ATTR_TARGET_NOTCONVERTED));
			};

			// Attributes are indexed by UTF-16 code unit, not by output glyph.
			for (size_t i = 0; i < attributes.size(); ++i)
			{
				if (target(attributes[i]))
				{
					size_t end = (i + 1);
					while ((end < attributes.size()) && target(attributes[end])) { ++end; }
					return TextInputRange(text, i, end);
				}
			}

			const size_t pos = ((cursor < 0) ? 0 : static_cast<size_t>(cursor));
			return TextInputRange(text, pos, pos);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	Window-thread lifetime and activation
	//
	////////////////////////////////////////////////////////////////

	void CTextInput::initOnWindowThread()
	{
		m_hWnd = static_cast<HWND>(SIV3D_ENGINE(Window)->getHandle());
		m_focused = (::GetFocus() == m_hWnd);
		m_originalContext = ::ImmGetContext(m_hWnd);
		if (m_originalContext)
		{
			::ImmReleaseContext(m_hWnd, m_originalContext);
			if (not associate(nullptr))
			{
				LOG_FAIL("Failed to detach the initial IME context");
			}
		}
	}

	void CTextInput::shutdownOnWindowThread()
	{
		if (not m_hWnd) { return; }
		if (m_enabled)
		{
			m_enabled = false;
			cancelComposition();
		}
		else if (m_originalContext)
		{
			associate(m_originalContext);
		}
		m_hWnd = nullptr;
	}

	bool CTextInput::associate(const HIMC context)
	{
		// ImmAssociateContext returns the previous context, which can be null
		// for both a successful restoration and a failed one.
		::ImmAssociateContext(m_hWnd, context);
		const HIMC current = ::ImmGetContext(m_hWnd);
		if (current) { ::ImmReleaseContext(m_hWnd, current); }
		return (current == context);
	}

	bool CTextInput::setEnabled(const bool enabled)
	{
		bool changed = false;
		static_cast<CWindow*>(SIV3D_ENGINE(Window))->invokeOnWindowThread([this, enabled, &changed]
		{
			// IMM can send nested window messages during cancellation or association.
			m_enabled = false;
			if (not enabled)
			{
				cancelComposition();
			}
			// A desktop without IMM can still deliver ordinary Unicode input.
			changed = ((not m_originalContext) || associate(enabled ? m_originalContext : nullptr));
			m_enabled = (changed ? enabled : !enabled);
		});
		return changed;
	}

	void CTextInput::onFocus(const bool focused)
	{
		m_focused = focused;
		if (not m_enabled) { return; }
		if (focused)
		{
			positionCandidates();
		}
		else
		{
			cancelComposition();
		}
	}

	void CTextInput::cancelComposition()
	{
		m_decoder.reset();
		if (not m_composing) { return; }
		m_composing = false;
		if (const HIMC context = ::ImmGetContext(m_hWnd))
		{
			::ImmNotifyIME(context, NI_COMPOSITIONSTR, CPS_CANCEL, 0);
			::ImmReleaseContext(m_hWnd, context);
		}
		setEditingText(U"");
	}

	////////////////////////////////////////////////////////////////
	//
	//	Caret and candidate placement
	//
	////////////////////////////////////////////////////////////////

	void CTextInput::setCaretRect(const Rect& rect)
	{
		static_cast<CWindow*>(SIV3D_ENGINE(Window))->invokeOnWindowThread([this, rect]
		{
			m_caret = { rect.x, rect.y, (rect.x + rect.w), (rect.y + rect.h) };
			if (m_enabled && m_focused)
			{
				positionCandidates();
			}
		});
	}

	void CTextInput::positionCandidates(const DWORD index) const
	{
		if (const HIMC context = ::ImmGetContext(m_hWnd))
		{
			CANDIDATEFORM form{ index, CFS_EXCLUDE, { m_caret.left, m_caret.bottom }, m_caret };
			::ImmSetCandidateWindow(context, &form);
			::ImmReleaseContext(m_hWnd, context);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	Character and composition input
	//
	////////////////////////////////////////////////////////////////

	void CTextInput::onCharacter(const char32 ch, const LPARAM flags)
	{
		// Ctrl+Backspace can produce DEL. Only VK_DELETE requests forward deletion.
		if (ch == U'\x7F') { return; }
		if ((ch == U'\r') || (ch == U'\x1B'))
		{
			bool& discard = ((ch == U'\r') ? m_discardReturn : m_discardEscape);
			if (std::exchange(discard, false) || m_composing || (HIWORD(flags) & KF_REPEAT)) { return; }
		}
		else if (ch < U' ')
		{
			if (m_composing || ((ch != U'\b') && (ch != U'\t'))) { return; }
		}

		pushChar(ch);
	}

	bool CTextInput::readString(const HIMC context, const DWORD type)
	{
		const LONG bytes = ::ImmGetCompositionStringW(context, type, nullptr, 0);
		if ((bytes < 0) || (bytes % sizeof(char16))) { return false; }

		m_immText.resize(bytes / sizeof(char16));
		if (bytes && (::ImmGetCompositionStringW(context, type, m_immText.data(), static_cast<DWORD>(bytes)) != bytes))
		{
			return false;
		}
		Unicode::FromUTF16(m_immText, m_converted);
		return (m_immText.empty() || (not m_converted.isEmpty()));
	}

	bool CTextInput::onComposition(const LPARAM flags)
	{
		const HIMC context = ::ImmGetContext(m_hWnd);
		if (not context) { return false; }
		const ScopeExit release{ [this, context] { ::ImmReleaseContext(m_hWnd, context); } };

		// A single message may both commit part of a string and begin another
		// preedit. Don't let DefWindowProc generate WM_IME_CHAR for our result.
		if (flags & GCS_RESULTSTR)
		{
			if (not readString(context, GCS_RESULTSTR)) { return false; }
			pushText(m_converted);
		}

		if ((flags & (GCS_COMPSTR | GCS_COMPATTR | GCS_CURSORPOS | GCS_COMPCLAUSE))
			&& readString(context, GCS_COMPSTR))
		{
			const LONG cursor = ::ImmGetCompositionStringW(context, GCS_CURSORPOS, nullptr, 0);
			m_attributes.resize(m_immText.size());
			if (not m_attributes.empty())
			{
				const LONG count = ::ImmGetCompositionStringW(context, GCS_COMPATTR,
					m_attributes.data(), static_cast<DWORD>(m_attributes.size()));
				if ((count < 0) || (static_cast<size_t>(count) > m_attributes.size()))
				{
					m_attributes.clear();
				}
				else
				{
					m_attributes.resize(static_cast<size_t>(count));
				}
			}
			m_composing = (not m_immText.empty());
			setEditingText(m_converted, detail::WindowsTextInputSelection(m_immText, m_attributes, cursor));
		}
		else if (flags & GCS_RESULTSTR)
		{
			m_composing = false; // pushText already cleared the preedit.
		}
		else if (flags == 0)
		{
			m_composing = false;
			setEditingText(U"");
		}
		return true;
	}

	Optional<LRESULT> CTextInput::handleMessage(const UINT message, const WPARAM wParam, LPARAM& lParam)
	{
		if ((message == WM_UNICHAR) && (wParam == UNICODE_NOCHAR)) { return TRUE; }
		// A Start command can reach the HWND between WM_KEYDOWN and its queued
		// WM_CHAR. The Enter that opens chat must not also send it.
		if ((message == WM_KEYDOWN) && ((wParam == VK_RETURN) || (wParam == VK_ESCAPE)))
		{
			bool& discard = ((wParam == VK_RETURN) ? m_discardReturn : m_discardEscape);
			discard = ((not m_enabled) || (not m_focused) || m_composing);
		}

		if (message == WM_IME_SETCONTEXT)
		{
			// Keep native candidate lists, including IMEs with their own UI.
			lParam &= ~static_cast<LPARAM>(ISC_SHOWUICOMPOSITIONWINDOW);
			return none;
		}
		if ((not m_enabled) || (not m_focused)) { return none; }

		switch (message)
		{
		case WM_CHAR:
			{
				const char16 unit = static_cast<char16>(wParam);
				for (;;)
				{
					const auto result = m_decoder.put(unit);
					if (result.status != UnicodeDecodeStatus::NeedMore)
					{
						onCharacter(m_decoder.get(), lParam);
					}
					if (result.consumed) { break; }
				}
				return 0;
			}
		case WM_UNICHAR:
			if ((wParam <= 0x10FFFF) && ((wParam < 0xD800) || (0xDFFF < wParam)))
			{
				onCharacter(static_cast<char32>(wParam), lParam);
			}
			return 0;
		case WM_KEYDOWN:
			if ((wParam == VK_DELETE) && (not m_composing))
			{
				pushChar(U'\x7F');
				return 0;
			}
			break;
		case WM_INPUTLANGCHANGE:
			cancelComposition();
			break;
		case WM_IME_STARTCOMPOSITION:
			m_composing = true;
			positionCandidates();
			return 0;
		case WM_IME_COMPOSITION:
			if (onComposition(lParam)) { return 0; }
			break;
		case WM_IME_ENDCOMPOSITION:
			m_composing = false;
			setEditingText(U"");
			return 0;
		case WM_IME_NOTIFY:
			if (wParam == IMN_OPENCANDIDATE)
			{
				for (DWORD index = 0; index < 4; ++index)
				{
					if (lParam & (LPARAM{ 1 } << index)) { positionCandidates(index); }
				}
			}
			break;
		case WM_IME_REQUEST:
			if ((wParam == IMR_QUERYCHARPOSITION) && lParam)
			{
				auto& position = *reinterpret_cast<IMECHARPOSITION*>(lParam);
				POINT origin{};
				RECT client{};
				if ((position.dwSize < sizeof(position)) || (not ::ClientToScreen(m_hWnd, &origin))
					|| (not ::GetClientRect(m_hWnd, &client)))
				{
					return FALSE;
				}
				position.pt = { (origin.x + m_caret.left), (origin.y + m_caret.top) };
				position.cLineHeight = static_cast<UINT>(m_caret.bottom - m_caret.top);
				::OffsetRect(&client, origin.x, origin.y);
				position.rcDocument = client;
				return TRUE;
			}
			break;
		}
		return none;
	}
}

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
# include <Siv3D/Unicode.hpp>
# include <Siv3D/Window/IWindow.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	CTextInput::~CTextInput()
	{
		setEnabled(false);
	}

	////////////////////////////////////////////////////////////////
	//
	//	setEnabled
	//
	////////////////////////////////////////////////////////////////

	bool CTextInput::setEnabled(const bool enabled)
	{
		if (enabled)
		{
			m_window = static_cast<GLFWwindow*>(SIV3D_ENGINE(Window)->getHandle());
			if (not m_window)
			{
				return false;
			}

			::glfwSetTextInputCallback_Siv3D(m_window, this, OnTextInput);
		}
		else if (m_window)
		{
			::glfwSetTextInputCallback_Siv3D(m_window, nullptr, nullptr);
			m_window = nullptr;
		}

		return true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	setCaretRect
	//
	////////////////////////////////////////////////////////////////

	void CTextInput::setCaretRect(const Rect& rect)
	{
		if (m_window)
		{
			::glfwSetTextInputRect_Siv3D(m_window, rect.x, rect.y, rect.w, rect.h);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	OnTextInput
	//
	////////////////////////////////////////////////////////////////

	void CTextInput::OnTextInput(void* receiver, const CFStringRef value, const CFRange selection)
	{
		auto& self = *static_cast<CTextInput*>(receiver);
		const CFIndex length = ::CFStringGetLength(value);
		self.m_utf16.resize(static_cast<size_t>(length));
		if (length)
		{
			const CFIndex copied = ::CFStringGetBytes(value, CFRangeMake(0, length), kCFStringEncodingUTF16LE, 0,
				false, reinterpret_cast<UInt8*>(self.m_utf16.data()), (length * 2), nullptr);
			self.m_utf16.resize(static_cast<size_t>(copied));
		}

		Unicode::FromUTF16(self.m_utf16, self.m_text);
		if (selection.location == kCFNotFound)
		{
			self.pushText(self.m_text);
		}
		else
		{
			const size_t begin = static_cast<size_t>(selection.location);
			const size_t end = (begin + static_cast<size_t>(selection.length));
			self.setEditingText(self.m_text, detail::TextInputRange(self.m_utf16, begin, end));
		}
	}
}

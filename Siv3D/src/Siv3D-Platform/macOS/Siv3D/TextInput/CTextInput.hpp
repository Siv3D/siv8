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
# include <Siv3D/TextInput/ITextInput.hpp>
# include <Siv3D/GLFW/GLFW.hpp>

namespace s3d
{
	class CTextInput final : public ISiv3DTextInput
	{
	public:

		~CTextInput() override;

		bool setEnabled(bool enabled) override;

		void setCaretRect(const Rect& rect) override;

	private:

		GLFWwindow* m_window = nullptr;

		std::u16string m_utf16;

		String m_text;

		static void OnTextInput(void* receiver, CFStringRef value, CFRange selection);
	};
}

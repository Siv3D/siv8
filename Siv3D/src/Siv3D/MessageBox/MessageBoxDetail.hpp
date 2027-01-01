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
# include <Siv3D/MessageBox.hpp>

namespace s3d::detail
{
	enum class MessageBoxButtons : uint8
	{
		Ok,
		OkCancel,
		YesNo,
	};

	[[nodiscard]]
	constexpr StringView DefaultMessageBoxTitle(const MessageBoxButtons buttons, const MessageBoxStyle style) noexcept
	{
		switch (style)
		{
		case MessageBoxStyle::Default:
			return ((buttons == MessageBoxButtons::Ok) ? U"Message"_sv : U"Confirmation"_sv);
		case MessageBoxStyle::Info:
			return U"Information"_sv;
		case MessageBoxStyle::Warning:
			return U"Warning"_sv;
		case MessageBoxStyle::Error:
			return U"Error"_sv;
		}

		return{};
	}

	[[nodiscard]]
	constexpr MessageBoxResult ValidateMessageBoxResult(const MessageBoxButtons buttons, const MessageBoxResult result) noexcept
	{
		switch (buttons)
		{
		case MessageBoxButtons::Ok:
			if (result == MessageBoxResult::Ok)
			{
				return result;
			}
			break;
		case MessageBoxButtons::OkCancel:
			if ((result == MessageBoxResult::Ok) || (result == MessageBoxResult::Cancel))
			{
				return result;
			}
			break;
		case MessageBoxButtons::YesNo:
			if ((result == MessageBoxResult::Yes) || (result == MessageBoxResult::No))
			{
				return result;
			}
			break;
		}

		return MessageBoxResult::Failed;
	}

	[[nodiscard]]
	MessageBoxResult ShowNativeMessageBox(StringView title, StringView text, MessageBoxStyle style, MessageBoxButtons buttons);
}

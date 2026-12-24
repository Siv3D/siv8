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

# include "MessageBoxDetail.hpp"

namespace s3d
{
	namespace
	{
		using detail::MessageBoxButtons;

		[[nodiscard]]
		static MessageBoxResult Show(const StringView title, const StringView text, const MessageBoxStyle style, const MessageBoxButtons buttons)
		{
			if (MessageBoxStyle::Error < style)
			{
				return MessageBoxResult::Failed;
			}

			return detail::ValidateMessageBoxResult(buttons, detail::ShowNativeMessageBox(title, text, style, buttons));
		}
	}

	namespace Dialog
	{
		////////////////////////////////////////////////////////////////
		//
		//	ShowMessage
		//
		////////////////////////////////////////////////////////////////

		MessageBoxResult ShowMessage(const StringView text, const MessageBoxStyle style)
		{
			return ShowMessage(detail::DefaultMessageBoxTitle(MessageBoxButtons::Ok, style), text, style);
		}

		MessageBoxResult ShowMessage(const StringView title, const StringView text, const MessageBoxStyle style)
		{
			return Show(title, text, style, MessageBoxButtons::Ok);
		}

		////////////////////////////////////////////////////////////////
		//
		//	AskOkCancel
		//
		////////////////////////////////////////////////////////////////

		MessageBoxResult AskOkCancel(const StringView text, const MessageBoxStyle style)
		{
			return AskOkCancel(detail::DefaultMessageBoxTitle(MessageBoxButtons::OkCancel, style), text, style);
		}

		MessageBoxResult AskOkCancel(const StringView title, const StringView text, const MessageBoxStyle style)
		{
			return Show(title, text, style, MessageBoxButtons::OkCancel);
		}

		////////////////////////////////////////////////////////////////
		//
		//	AskYesNo
		//
		////////////////////////////////////////////////////////////////

		MessageBoxResult AskYesNo(const StringView text, const MessageBoxStyle style)
		{
			return AskYesNo(detail::DefaultMessageBoxTitle(MessageBoxButtons::YesNo, style), text, style);
		}

		MessageBoxResult AskYesNo(const StringView title, const StringView text, const MessageBoxStyle style)
		{
			return Show(title, text, style, MessageBoxButtons::YesNo);
		}
	}
}

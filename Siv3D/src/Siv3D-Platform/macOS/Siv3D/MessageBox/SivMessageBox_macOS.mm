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

# include <Siv3D/MessageBox/MessageBoxDetail.hpp>
# include <Siv3D/Unicode.hpp>
# import <AppKit/AppKit.h>

namespace s3d::detail
{
	MessageBoxResult ShowNativeMessageBox(const StringView title, const StringView text, const MessageBoxStyle style, const MessageBoxButtons buttons)
	{
		@autoreleasepool
		{
			if (not [NSThread isMainThread])
			{
				return MessageBoxResult::Failed;
			}

			// This path is also used for errors before the game window exists.
			[NSApplication sharedApplication];
			NSAlert* alert = [[[NSAlert alloc] init] autorelease];
			NSString* heading = [NSString stringWithUTF8String:Unicode::ToUTF8(title).c_str()];
			NSString* body = [NSString stringWithUTF8String:Unicode::ToUTF8(text).c_str()];

			if ((alert == nil) || (heading == nil) || (body == nil))
			{
				return MessageBoxResult::Failed;
			}

			[alert setMessageText:heading];
			[alert setInformativeText:body];

			switch (style)
			{
			case MessageBoxStyle::Default:
			case MessageBoxStyle::Info:
				[alert setAlertStyle:NSAlertStyleInformational];
				break;
			case MessageBoxStyle::Warning:
				[alert setAlertStyle:NSAlertStyleWarning];
				break;
			case MessageBoxStyle::Error:
				[alert setAlertStyle:NSAlertStyleCritical];
				break;
			}

			MessageBoxResult first = MessageBoxResult::Ok;
			MessageBoxResult second = MessageBoxResult::Failed;

			switch (buttons)
			{
			case MessageBoxButtons::Ok:
				[alert addButtonWithTitle:@"OK"];
				break;
			case MessageBoxButtons::OkCancel:
				[alert addButtonWithTitle:@"OK"];
				[alert addButtonWithTitle:@"Cancel"];
				second = MessageBoxResult::Cancel;
				break;
			case MessageBoxButtons::YesNo:
				[alert addButtonWithTitle:@"Yes"];
				[alert addButtonWithTitle:@"No"];
				first = MessageBoxResult::Yes;
				second = MessageBoxResult::No;
				break;
			}

			switch ([alert runModal])
			{
			case NSAlertFirstButtonReturn:
				return first;
			case NSAlertSecondButtonReturn:
				return second;
			default:
				return MessageBoxResult::Failed;
			}
		}
	}
}

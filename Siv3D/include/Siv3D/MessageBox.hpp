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
# include "Common.hpp"
# include "StringView.hpp"
# include "MessageBoxResult.hpp"
# include "MessageBoxStyle.hpp"

namespace s3d
{
	namespace Dialog
	{
		////////////////////////////////////////////////////////////////
		//
		//	ShowMessage
		//
		////////////////////////////////////////////////////////////////

		/// @anchor message_box_dialog
		/// @brief [OK] のメッセージボックスを表示します。
		/// @param text 本文
		/// @param style 表示スタイルと既定のタイトル（MessageBoxStyle を参照）
		/// @return 正常に閉じた場合は `MessageBoxResult::Ok`。有効な応答を得られなかった場合は `MessageBoxResult::Failed`
		/// @remark メッセージボックスの各関数は `Main()` の実行スレッドから呼び出してください。
		/// フルスクリーンを維持したまま OS のダイアログを表示でき、閉じるまで呼び出し元に制御を返しません。
		/// Windows では、ウィンドウが最小化されていると表示せずに `MessageBoxResult::Failed` を返します。
		/// Windows では、正常に閉じるとキーボードとマウスの入力状態をリセットし、押したままのキーとボタンは離すまで無視します。
		MessageBoxResult ShowMessage(StringView text, MessageBoxStyle style = MessageBoxStyle::Default);

		/// @brief 指定したタイトルで、[OK] のメッセージボックスを表示します。
		/// @param title タイトル。空文字列を指定しても既定のタイトルには置き換えません。
		/// @param text 本文
		/// @param style 表示スタイル
		/// @return 正常に閉じた場合は `MessageBoxResult::Ok`。有効な応答を得られなかった場合は `MessageBoxResult::Failed`
		/// @see @ref message_box_dialog "メッセージボックスの共通の動作"
		MessageBoxResult ShowMessage(StringView title, StringView text, MessageBoxStyle style = MessageBoxStyle::Default);

		////////////////////////////////////////////////////////////////
		//
		//	AskOkCancel
		//
		////////////////////////////////////////////////////////////////

		/// @brief [OK] / [キャンセル] のメッセージボックスを表示します。
		/// @param text 本文
		/// @param style 表示スタイルと既定のタイトル（MessageBoxStyle を参照）
		/// @return `MessageBoxResult::Ok` または `MessageBoxResult::Cancel`。有効な応答を得られなかった場合は `MessageBoxResult::Failed`
		/// @see @ref message_box_dialog "メッセージボックスの共通の動作"
		[[nodiscard]]
		MessageBoxResult AskOkCancel(StringView text, MessageBoxStyle style = MessageBoxStyle::Default);

		/// @brief 指定したタイトルで、[OK] / [キャンセル] のメッセージボックスを表示します。
		/// @param title タイトル。空文字列を指定しても既定のタイトルには置き換えません。
		/// @param text 本文
		/// @param style 表示スタイル
		/// @return `MessageBoxResult::Ok` または `MessageBoxResult::Cancel`。有効な応答を得られなかった場合は `MessageBoxResult::Failed`
		/// @see @ref message_box_dialog "メッセージボックスの共通の動作"
		[[nodiscard]]
		MessageBoxResult AskOkCancel(StringView title, StringView text, MessageBoxStyle style = MessageBoxStyle::Default);

		////////////////////////////////////////////////////////////////
		//
		//	AskYesNo
		//
		////////////////////////////////////////////////////////////////

		/// @brief [はい] / [いいえ] のメッセージボックスを表示します。
		/// @param text 本文
		/// @param style 表示スタイルと既定のタイトル（MessageBoxStyle を参照）
		/// @return `MessageBoxResult::Yes` または `MessageBoxResult::No`。有効な応答を得られなかった場合は `MessageBoxResult::Failed`
		/// @see @ref message_box_dialog "メッセージボックスの共通の動作"
		[[nodiscard]]
		MessageBoxResult AskYesNo(StringView text, MessageBoxStyle style = MessageBoxStyle::Default);

		/// @brief 指定したタイトルで、[はい] / [いいえ] のメッセージボックスを表示します。
		/// @param title タイトル。空文字列を指定しても既定のタイトルには置き換えません。
		/// @param text 本文
		/// @param style 表示スタイル
		/// @return `MessageBoxResult::Yes` または `MessageBoxResult::No`。有効な応答を得られなかった場合は `MessageBoxResult::Failed`
		/// @see @ref message_box_dialog "メッセージボックスの共通の動作"
		[[nodiscard]]
		MessageBoxResult AskYesNo(StringView title, StringView text, MessageBoxStyle style = MessageBoxStyle::Default);
	}
}

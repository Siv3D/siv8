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
# include "Types.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	UserAction
	//
	////////////////////////////////////////////////////////////////

	/// @brief アプリケーションを終了させるためのユーザアクションを表します。
	/// @remark System::SetTerminationTriggers(), System::GetTerminationTriggers(), System::GetUserActions() で使われる定数
	/// @remark `|` 演算子で複数の値を組み合わせることができます。
	namespace UserAction
	{
		enum Flag : uint32
		{
			/// @brief アプリケーションウィンドウの閉じるボタンを押す操作です。
			CloseButtonClicked = 0b000001u,

			/// @brief エスケープキーを押す操作です。
			EscapeKeyDown = 0b000010u,

			/// @brief ウィンドウを非アクティブにする操作です。
			WindowDeactivated = 0b000100u,

			/// @brief 何らかのキーを押す操作です。
			AnyKeyDown = 0b001000u,

			/// @brief 何らかのマウスのボタンを押す操作です。
			MouseButtonDown = 0b010000u,

			/// @brief 何らかのキー、または何らかのマウスのボタンを押す操作です。
			AnyKeyOrMouseDown = (AnyKeyDown | MouseButtonDown),

			/// @brief アプリケーションウィンドウの閉じるボタンを押すか、エスケープキーを押す操作です。
			Default = (CloseButtonClicked | EscapeKeyDown),

			/// @brief アプリケーションを終了させるためのユーザアクションを設定しないことを示します。
			/// @remark System::SetTerminationTriggers() にこの定数のみを渡した場合、メインループから抜けるには break や return を使うか、System::Exit() を呼ぶ必要があります。
			NoAction = 0u,
		};
	};
}

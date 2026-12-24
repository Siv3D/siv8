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
	/// @brief メッセージボックスのスタイル
	/// @remark アイコンの外観は OS によって異なります。タイトルを省略すると、次の英語のタイトルが使われます。
	enum class MessageBoxStyle : uint8
	{
		/// @brief 通常。既定のタイトルは Dialog::ShowMessage では `Message`、確認では `Confirmation`
		Default,

		/// @brief 情報。既定のタイトルは `Information`
		Info,

		/// @brief 警告。既定のタイトルは `Warning`
		Warning,

		/// @brief エラー。既定のタイトルは `Error`
		Error,
	};
}

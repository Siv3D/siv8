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
	struct FormatData;

	////////////////////////////////////////////////////////////////
	//
	//	OpusQuality
	//
	////////////////////////////////////////////////////////////////

	/// @brief Ogg Opus の可変ビットレートエンコードの品質
	enum class OpusQuality : uint8
	{
		/// @brief 低品質（目標 64 kbps）
		Low,

		/// @brief 中品質（目標 96 kbps）
		Medium,

		/// @brief 高品質（目標 128 kbps）
		High,
	};

	////////////////////////////////////////////////////////////////
	//
	//	Formatter
	//
	////////////////////////////////////////////////////////////////

	/// @brief Ogg Opus の可変ビットレートエンコードの品質を文字列に変換します。
	/// @param formatData 文字列バッファ
	/// @param value Ogg Opus の可変ビットレートエンコードの品質
	/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
	void Formatter(FormatData& formatData, OpusQuality value);
}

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
	//	DayOfWeek
	//
	////////////////////////////////////////////////////////////////

	/// @brief 曜日
	enum class DayOfWeek : uint8
	{
		/// @brief 日曜日
		Sunday,

		/// @brief 月曜日
		Monday,

		/// @brief 火曜日
		Tuesday,

		/// @brief 水曜日
		Wednesday,

		/// @brief 木曜日
		Thursday,

		/// @brief 金曜日
		Friday,

		/// @brief 土曜日
		Saturday
	};

	void Formatter(FormatData& formatData, DayOfWeek value);
}

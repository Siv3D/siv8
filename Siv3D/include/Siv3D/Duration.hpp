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
# include <chrono>
# include "Common.hpp"
# include "StringView.hpp"

namespace s3d
{
	struct FormatData;

	////////////////////////////////////////////////////////////////
	//
	//	Days / DaysF
	//
	////////////////////////////////////////////////////////////////

	/// @brief 日数
	using Days = std::chrono::duration<int32, std::ratio<86400>>;

	/// @brief 日数
	using DaysF = std::chrono::duration<double, std::ratio<86400>>;
	
	////////////////////////////////////////////////////////////////
	//
	//	Hours / HoursF
	//
	////////////////////////////////////////////////////////////////

	/// @brief 時間
	using Hours = std::chrono::hours;

	/// @brief 時間
	using HoursF = std::chrono::duration<double, std::ratio<3600>>;
	
	////////////////////////////////////////////////////////////////
	//
	//	Minutes / MinutesF
	//
	////////////////////////////////////////////////////////////////

	/// @brief 分
	using Minutes = std::chrono::minutes;

	/// @brief 分
	using MinutesF = std::chrono::duration<double, std::ratio<60>>;
	
	////////////////////////////////////////////////////////////////
	//
	//	Seconds / SecondsF
	//
	////////////////////////////////////////////////////////////////

	/// @brief 秒
	using Seconds = std::chrono::seconds;

	/// @brief 秒
	using SecondsF = std::chrono::duration<double>;
	
	////////////////////////////////////////////////////////////////
	//
	//	Milliseconds / MillisecondsF
	//
	////////////////////////////////////////////////////////////////

	/// @brief ミリ秒
	using Milliseconds = std::chrono::milliseconds;

	/// @brief ミリ秒
	using MillisecondsF = std::chrono::duration<double, std::milli>;
	
	////////////////////////////////////////////////////////////////
	//
	//	Microseconds / MicrosecondsF
	//
	////////////////////////////////////////////////////////////////

	/// @brief マイクロ秒
	using Microseconds = std::chrono::microseconds;

	/// @brief マイクロ秒
	using MicrosecondsF = std::chrono::duration<double, std::micro>;
	
	////////////////////////////////////////////////////////////////
	//
	//	Nanoseconds / NanosecondsF
	//
	////////////////////////////////////////////////////////////////

	/// @brief ナノ秒
	using Nanoseconds = std::chrono::nanoseconds;

	/// @brief ナノ秒
	using NanosecondsF = std::chrono::duration<double, std::nano>;
	
	////////////////////////////////////////////////////////////////
	//
	//	Duration
	//
	////////////////////////////////////////////////////////////////

	/// @brief 秒
	using Duration = SecondsF;
	
	////////////////////////////////////////////////////////////////
	//
	//	DurationCast
	//
	////////////////////////////////////////////////////////////////

	/// @brief 時間の単位を変換します。
	/// @tparam DurationTo 変換後の時間の型
	/// @tparam DurationFrom 変換前の時間の型
	/// @param duration 変換する時間
	/// @return 変換後の時間
	template <class DurationTo, class DurationFrom>
	[[nodiscard]]
	constexpr DurationTo DurationCast(const DurationFrom& duration) noexcept;

	inline namespace Literals
	{
		inline namespace DurationLiterals
		{	
			////////////////////////////////////////////////////////////////
			//
			//	_d
			//
			////////////////////////////////////////////////////////////////

			/// @brief Days 型の値を表現するユーザ定義リテラル
			/// @param days 日数
			/// @return 日数
			[[nodiscard]]
			constexpr Days operator ""_d(unsigned long long days);

			/// @brief DaysF 型の値を表現するユーザ定義リテラル
			/// @param days 日数
			/// @return 日数
			[[nodiscard]]
			constexpr DaysF operator ""_d(long double days);
		}
	}
	
	////////////////////////////////////////////////////////////////
	//
	//	FormatTime
	//
	////////////////////////////////////////////////////////////////

	/// @brief 時間を文字列に変換します。
	/// DD		日 (00-)
	/// D		日 (0-)
	/// dd		日 (00-)
	/// d		日 (0-)
	/// HH		時 (00-)
	/// H		時 (0-)
	/// hh		時 (00-23)
	/// h		時 (0-23)
	/// MM		分 (00-)
	/// M		分 (0-)
	/// mm		分 (00-59)
	/// m		分 (0-59)
	/// SS		秒 (00-)
	/// S		秒 (0-)
	/// ss		秒 (00-59)
	/// s		秒 (0-59)
	/// X		ミリ秒 (0-)
	/// x		小数点以下 1 桁秒 (0-9)
	/// xx		小数点以下 2 桁秒 (00-99)
	/// xxx		小数点以下 3 桁秒 (000-999)
	/// @param duration 時間
	/// @param format フォーマット指定
	/// @return フォーマットされた時間
	[[nodiscard]]
	String FormatTime(const Duration& duration, StringView format = U"HH:mm:ss.xxx"_sv);
	
	////////////////////////////////////////////////////////////////
	//
	//	Formatter
	//
	////////////////////////////////////////////////////////////////

	/// @brief 日数を文字列に変換します。
	/// @param formatData 文字列バッファ
	/// @param days 日数
	/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
	void Formatter(FormatData& formatData, const Days& days);

	/// @brief 日数を文字列に変換します。
	/// @param formatData 文字列バッファ
	/// @param days 日数
	/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
	void Formatter(FormatData& formatData, const DaysF& days);

	/// @brief 時間を文字列に変換します。
	/// @param formatData 文字列バッファ
	/// @param hours 時間
	/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
	void Formatter(FormatData& formatData, const Hours& hours);

	/// @brief 時間を文字列に変換します。
	/// @param formatData 文字列バッファ
	/// @param hours 時間
	/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
	void Formatter(FormatData& formatData, const HoursF& hours);

	/// @brief 分を文字列に変換します。
	/// @param formatData 文字列バッファ
	/// @param minutes 分
	/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
	void Formatter(FormatData& formatData, const Minutes& minutes);

	/// @brief 分を文字列に変換します。
	/// @param formatData 文字列バッファ
	/// @param minutes 分
	/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
	void Formatter(FormatData& formatData, const MinutesF& minutes);

	/// @brief 秒を文字列に変換します。
	/// @param formatData 文字列バッファ
	/// @param seconds 秒
	/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
	void Formatter(FormatData& formatData, const Seconds& seconds);

	/// @brief 秒を文字列に変換します。
	/// @param formatData 文字列バッファ
	/// @param seconds 秒
	/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
	void Formatter(FormatData& formatData, const SecondsF& seconds);

	/// @brief ミリ秒を文字列に変換します。
	/// @param formatData 文字列バッファ
	/// @param milliseconds ミリ秒
	/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
	void Formatter(FormatData& formatData, const Milliseconds& milliseconds);

	/// @brief ミリ秒を文字列に変換します。
	/// @param formatData 文字列バッファ
	/// @param milliseconds ミリ秒
	/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
	void Formatter(FormatData& formatData, const MillisecondsF& milliseconds);

	/// @brief マイクロ秒を文字列に変換します。
	/// @param formatData 文字列バッファ
	/// @param microseconds マイクロ秒
	/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
	void Formatter(FormatData& formatData, const Microseconds& microseconds);

	/// @brief マイクロ秒を文字列に変換します。
	/// @param formatData 文字列バッファ
	/// @param microseconds マイクロ秒
	/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
	void Formatter(FormatData& formatData, const MicrosecondsF& microseconds);

	/// @brief ナノ秒を文字列に変換します。
	/// @param formatData 文字列バッファ
	/// @param nanoseconds ナノ秒
	/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
	void Formatter(FormatData& formatData, const Nanoseconds& nanoseconds);

	/// @brief ナノ秒を文字列に変換します。
	/// @param formatData 文字列バッファ
	/// @param nanoseconds ナノ秒
	/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
	void Formatter(FormatData& formatData, const NanosecondsF& nanoseconds);
}

# include "detail/Duration.ipp"

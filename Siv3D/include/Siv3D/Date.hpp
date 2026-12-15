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
# include "DayOfWeek.hpp"
# include "StringView.hpp"
# include "Duration.hpp"
# include "String.hpp"

namespace s3d
{
	struct FormatData;

	////////////////////////////////////////////////////////////////
	//
	//	Date
	//
	////////////////////////////////////////////////////////////////

	/// @brief 日付
	struct Date
	{
		/// @brief 西暦
		int32 year;

		/// @brief 月 [1-12]
		int32 month;

		/// @brief 日 [1-31]
		int32 day;

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デフォルトコンストラクタ
		[[nodiscard]]
		Date() noexcept = default;

		/// @brief 日付を作成します。
		/// @param _year 西暦
		/// @param _month 月 [1-12]
		/// @param _day 日 [1-31]
		/// @remark 日付の妥当性検証は行われません。
		[[nodiscard]] 
		constexpr Date(int32 _year, int32 _month, int32 _day) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	daysOfWeek
		//
		////////////////////////////////////////////////////////////////

		/// @brief 曜日を返します。
		/// @return 曜日
		[[nodiscard]]
		constexpr DayOfWeek dayOfWeek() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isToday
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在のローカルの年月日と一致するかを返します。
		/// @return 現在のローカルの年月日と一致する場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isToday() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isLeapYear
		//
		////////////////////////////////////////////////////////////////

		/// @brief うるう年であるかを返します。
		/// @return うるう年である場合 true, それ以外の場合は false
		[[nodiscard]]
		constexpr bool isLeapYear() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	daysInYear
		//
		////////////////////////////////////////////////////////////////

		/// @brief 1 年の日数を返します。
		/// @return 1 年の日数
		[[nodiscard]]
		constexpr int32 daysInYear() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	daysInMonth
		//
		////////////////////////////////////////////////////////////////

		/// @brief 月の日数を返します。
		/// @return 月の日数
		[[nodiscard]]
		constexpr int32 daysInMonth() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isValid
		//
		////////////////////////////////////////////////////////////////

		/// @brief 日付の妥当性を返します。
		/// @return 日付が正しい範囲の値であれば true, それ以外の場合は false
		[[nodiscard]]
		constexpr bool isValid() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	format
		//
		////////////////////////////////////////////////////////////////

		/// @brief 日付を指定したフォーマットの文字列で返します。
		/// yyyy	4 桁の年 (0001-)
		/// yy		2 桁の年 (00-99)
		/// y		年 (1-)
		/// MMMM	英語の月 (January-December)
		/// MMM		英語の月の略称 (Jan-Dec)
		/// MM		2 桁の月 (01-12)
		/// M		1-2 桁の月 (1-12)
		/// dd		2 桁の日 (01-31)
		/// d		1-2 桁の日 (1-31)
		/// EEEE	英語の曜日 (Sunday-Saturday)
		/// EEE		英語の曜日の略称 (Sun-Sat)
		/// @param format フォーマット指定
		/// @return フォーマットされた日付
		[[nodiscard]]
		String format(StringView format = U"yyyy-MM-dd"_sv) const;

		////////////////////////////////////////////////////////////////
		//
		//	operator +
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した日数だけ進めた日付を返します。
		/// @param days 日数
		/// @return 指定した日数だけ進めた日付
		Date operator +(const Days& days) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator -
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した日数だけ戻した日付を返します。
		/// @param days 日数
		/// @return 指定した日数だけ戻した日付
		Date operator -(const Days& days) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator ++
		//
		////////////////////////////////////////////////////////////////

		/// @brief 日付を進めます。
		/// @return *this
		Date& operator ++() noexcept;

		/// @brief 日付を進めます。
		/// @return 進める前の日付
		Date operator ++(int) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator --
		//
		////////////////////////////////////////////////////////////////

		/// @brief 日付を戻します。
		/// @return *this
		Date& operator --() noexcept;

		/// @brief 日付を戻します。
		/// @return 戻す前の日付
		Date operator --(int) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator -
		//
		////////////////////////////////////////////////////////////////

		/// @brief 2 つの日付の差を計算します。
		/// @param to 終了日
		/// @param from 開始日
		/// @return `from` から `to` までの日数
		[[nodiscard]]
		friend constexpr Days operator -(const Date& to, const Date& from) noexcept
		{
			return Date::Subtract(to, from);
		}

		////////////////////////////////////////////////////////////////
		//
		//	operator +=
		//
		////////////////////////////////////////////////////////////////

		/// @brief 日付を進めます
		/// @param days 進める日数
		/// @return *this
		Date& operator +=(const Days& days) & noexcept;

		/// @brief 日付を戻します
		/// @param days 戻す日数
		/// @return *this
		Date& operator -=(const Days& days) & noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator ==, operator <=>
		//
		////////////////////////////////////////////////////////////////

		friend constexpr bool operator ==(const Date&, const Date&) = default;

		/// @brief 二つの Date オブジェクトを比較して順序を判断します。
		/// @param lhs 比較する最初の Date オブジェクト
		/// @param rhs 比較する二番目の Date オブジェクト
		/// @return 三方向比較結果 (std::strong_ordering)
		friend constexpr auto operator <=>(const Date&, const Date&) = default;

		////////////////////////////////////////////////////////////////
		//
		//	hash
		//
		////////////////////////////////////////////////////////////////

		/// @brief 日付のハッシュ値を返します
		/// @return 日付のハッシュ値
		[[nodiscard]]
		uint64 hash() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Yesterday
		//
		////////////////////////////////////////////////////////////////

		/// @brief 昨日の日付（ローカルタイム）を返します。
		/// @return 昨日の日付（ローカルタイム）
		[[nodiscard]]
		static Date Yesterday() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Today
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在の日付（ローカルタイム）を返します。
		/// @return 現在の日付（ローカルタイム）
		[[nodiscard]]
		static Date Today() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Tomorrow
		//
		////////////////////////////////////////////////////////////////

		/// @brief 明日の日付（ローカルタイム）を返します。
		/// @return 明日の日付（ローカルタイム）
		[[nodiscard]]
		static Date Tomorrow() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	IsLeapYear
		//
		////////////////////////////////////////////////////////////////

		/// @brief うるう年であるかを返します。
		/// @param year 年
		/// @return うるう年の場合 true, それ以外の場合は false
		[[nodiscard]]
		static constexpr bool IsLeapYear(int32 year) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	DaysInYear
		//
		////////////////////////////////////////////////////////////////

		/// @brief 1 年の日数を返します。
		/// @param year 年
		/// @return 1 年の日数
		[[nodiscard]]
		static constexpr int32 DaysInYear(int32 year) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	DaysInMonth
		//
		////////////////////////////////////////////////////////////////

		/// @brief 1 か月の日数を返します。
		/// @param year 年
		/// @param month 月
		/// @return 1 か月の日数
		[[nodiscard]]
		static constexpr int32 DaysInMonth(int32 year, int32 month) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Subtract
		//
		////////////////////////////////////////////////////////////////

		/// @brief 2 つの日付の差を計算します。
		/// @param to 終了日
		/// @param from 開始日
		/// @return `from` から `to` までの日数
		[[nodiscard]]
		static constexpr Days Subtract(const Date& to, const Date& from) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator <<
		//
		////////////////////////////////////////////////////////////////

		/// @brief 日付をストリームに出力します。
		/// @tparam CharType 文字型
		/// @param output 出力先のストリーム
		/// @param value 日付
		/// @return 出力ストリーム
		template <class CharType>
		friend std::basic_ostream<CharType>& operator <<(std::basic_ostream<CharType>& output, const Date& value)
		{
			return output << value.format();
		}

		////////////////////////////////////////////////////////////////
		//
		//	Formatter
		//
		////////////////////////////////////////////////////////////////

		/// @brief 日付を文字列に変換します。
		/// @param formatData 文字列バッファ
		/// @param value 日付
		/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。		
		friend void Formatter(FormatData& formatData, const Date& value);
	};

	////////////////////////////////////////////////////////////////
	//
	//	FormatDate
	//
	////////////////////////////////////////////////////////////////

	/// @brief 日付を文字列に変換します。
	/// yyyy	4 桁の年 (0001-)
	/// yy		2 桁の年 (00-99)
	/// y		年 (1-)
	/// MMMM	英語の月 (January-December)
	/// MMM		英語の月の略称 (Jan-Dec)
	/// MM		2 桁の月 (01-12)
	/// M		1-2 桁の月 (1-12)
	/// dd		2 桁の日 (01-31)
	/// d		1-2 桁の日 (1-31)
	/// EEEE	英語の曜日 (Sunday-Saturday)
	/// EEE		英語の曜日の略称 (Sun-Sat)
	/// @param date 日付
	/// @param format フォーマット指定
	/// @return フォーマットされた日付
	[[nodiscard]]
	String FormatDate(const Date& date, StringView format = U"yyyy-MM-dd"_sv);
}

////////////////////////////////////////////////////////////////
//
//	std::hash
//
////////////////////////////////////////////////////////////////

template <>
struct std::hash<s3d::Date>
{
	[[nodiscard]]
	size_t operator ()(const s3d::Date& value) const noexcept
	{
		return value.hash();
	}
};

# include "detail/Date.ipp"

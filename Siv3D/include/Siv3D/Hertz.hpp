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
# include <compare>
# include "Concepts.hpp"
# include "Duration.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	Hertz
	//
	////////////////////////////////////////////////////////////////

	/// @brief 1 秒あたりの繰り返し回数を表す周波数（Hz）
	/// @remark `2_Hz` は 1 秒間に 2 回、`0.5_Hz` は 2 秒間に 1 回を表します。
	/// `Periodic::Sine0_1(2_Hz)` と `Periodic::Sine0_1(500ms)` は同じ周期です。
	/// @remark 数値から構築できます。数値を取り出すには count()、周期を求めるには period() を使います。
	/// 有限の値を使い、演算結果が double で表現できるようにしてください。
	class Hertz
	{
	public:

		/// @brief 0 Hz の周波数を作成します。
		[[nodiscard]]
		constexpr Hertz() noexcept = default;

		/// @brief Hz 単位の数値から周波数を作成します。
		/// @param frequency 1 秒あたりの回数
		[[nodiscard]]
		constexpr Hertz(Concept::Number auto frequency) noexcept;

		/// @brief 周波数を Hz 単位の数値で返します。
		[[nodiscard]]
		constexpr double count() const noexcept;

		/// @brief 1 周期の長さを返します。
		/// @return 例えば `(2_Hz).period()` は 500 ms です。
		/// @throws Error 周波数が 0 以下の場合
		[[nodiscard]]
		constexpr Duration period() const;

		/// @brief 周期から周波数を求めます。
		/// @param period 1 周期の長さ
		/// @return 例えば `Hertz::FromPeriod(250ms)` は 4 Hz です。
		/// @throws Error 周期が 0 以下の場合
		[[nodiscard]]
		static constexpr Hertz FromPeriod(Duration period);

		/// @brief 2 つの周波数を比較します。
		[[nodiscard]]
		friend constexpr auto operator <=>(Hertz, Hertz) noexcept = default;

		/// @brief 周波数を指定した倍率で拡大・縮小します。
		[[nodiscard]]
		friend constexpr Hertz operator *(const Hertz frequency, const Concept::Number auto scale) noexcept
		{
			return Hertz{ frequency.m_count * static_cast<double>(scale) };
		}

		/// @brief 周波数を指定した倍率で拡大・縮小します。
		[[nodiscard]]
		friend constexpr Hertz operator *(const Concept::Number auto scale, const Hertz frequency) noexcept
		{
			return (frequency * scale);
		}

		/// @brief 周波数を 0 以外の数で割った周波数を返します。
		[[nodiscard]]
		friend constexpr Hertz operator /(const Hertz frequency, const Concept::Number auto divisor) noexcept
		{
			return Hertz{ frequency.m_count / static_cast<double>(divisor) };
		}

	private:

		double m_count = 0.0;
	};

	/// @brief 周波数を `3.5 Hz` のように単位付きで書式化します。
	/// @param formatData 文字列バッファ
	/// @param frequency 周波数
	void Formatter(FormatData& formatData, Hertz frequency);

	inline namespace Literals
	{
		inline namespace HertzLiterals
		{
			/// @brief 整数リテラルで周波数を指定します。
			/// @param frequency 周波数（Hz）
			[[nodiscard]]
			constexpr Hertz operator ""_Hz(unsigned long long frequency) noexcept;

			/// @brief 浮動小数点数リテラルで周波数を指定します。
			/// @param frequency 周波数（Hz）
			[[nodiscard]]
			constexpr Hertz operator ""_Hz(long double frequency) noexcept;
		}
	}
}

# include "detail/Hertz.ipp"

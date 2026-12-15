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
# include "Time.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	ISteadyClock
	//
	////////////////////////////////////////////////////////////////

	/// @brief タイムポイント提供インタフェース
	/// @remark `BasicStopwatch<ISteadyClock>` と `BasicTimer<ISteadyClock>` は先頭引数に渡した時計の `getNanosec()` を使います。
	/// 時計は時刻が逆戻りせず、コピー先を含むすべての利用期間中に有効である必要があります。
	class ISteadyClock
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(destructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デストラクタ
		virtual ~ISteadyClock() = default;

		////////////////////////////////////////////////////////////////
		//
		//	getMicrosec
		//
		////////////////////////////////////////////////////////////////

		/// @brief タイムポイント（マイクロ秒）を返します。
		/// @return タイムポイント（マイクロ秒）
		[[nodiscard]]
		virtual uint64 getMicrosec() noexcept = 0;

		////////////////////////////////////////////////////////////////
		//
		//	getNanosec
		//
		////////////////////////////////////////////////////////////////

		/// @brief タイムポイント（ナノ秒）を返します。
		/// @remark 既定では `getMicrosec()` の戻り値を 1,000 倍します。
		/// @return タイムポイント（ナノ秒）
		[[nodiscard]]
		virtual uint64 getNanosec() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	GetMicrosec
		//
		////////////////////////////////////////////////////////////////

		/// @brief タイムポイント（マイクロ秒）を返します。
		/// @param pSteadyClock 計測に使う時計。nullptr の場合は `Time::GetMicrosec()` を使います。
		/// @return タイムポイント（マイクロ秒）
		[[nodiscard]]
		static uint64 GetMicrosec(ISteadyClock* pSteadyClock) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	GetNanosec
		//
		////////////////////////////////////////////////////////////////

		/// @brief タイムポイント（ナノ秒）を返します。
		/// @param pSteadyClock 計測に使う時計。nullptr の場合は `Time::GetNanosec()` を使います。
		/// @return タイムポイント（ナノ秒）
		[[nodiscard]]
		static uint64 GetNanosec(ISteadyClock* pSteadyClock) noexcept;
	};
}

# include "detail/ISteadyClock.ipp"

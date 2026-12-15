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
# include "Concepts.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	YesNo
	//
	////////////////////////////////////////////////////////////////

	/// @brief 用途ごとに型を区別する Yes/No パラメータ
	/// @tparam Tag 用途を表すタグ
	/// @remark `CloseRing::Yes` や `CloseRing::No` を引数に指定します。実行時の `bool` 値からは `CloseRing{ closed }` のように明示的に作成します。
	template <class Tag>
	struct YesNo
	{
	private:

		bool m_yesNo;

		class Helper
		{
		public:

			[[nodiscard]]
			constexpr explicit operator bool() const noexcept
			{
				return m_yesNo;
			}

			[[nodiscard]]
			constexpr bool getBool() const noexcept
			{
				return m_yesNo;
			}

		private:

			friend struct YesNo;

			bool m_yesNo;

			explicit constexpr Helper(const bool yesNo) noexcept
				: m_yesNo{ yesNo } {}
		};

	public:

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief YesNo 値を作成します。
		/// @param yesNo Yes の場合は true、No の場合は false
		[[nodiscard]]
		explicit constexpr YesNo(Concept::ExactlyBool auto yesNo) noexcept;

		/// @brief YesNo 値を作成します。
		/// @param helper 同じタグの `Yes` または `No`
		[[nodiscard]]
		constexpr YesNo(Helper helper) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator bool
		//
		////////////////////////////////////////////////////////////////

		/// @brief Yes であるかを返します。
		/// @return Yes である場合 true, それ以外の場合は false
		[[nodiscard]]
		constexpr explicit operator bool() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	getBool
		//
		////////////////////////////////////////////////////////////////

		/// @brief Yes であるかを返します。
		/// @return Yes である場合 true, それ以外の場合は false
		[[nodiscard]]
		constexpr bool getBool() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator ==
		//
		////////////////////////////////////////////////////////////////

		/// @brief 同じタグの YesNo 値が等しいかを返します。
		/// @param lhs 一方の YesNo 値
		/// @param rhs もう一方の YesNo 値
		/// @return 等しい場合は true、それ以外の場合は false
		[[nodiscard]]
		friend constexpr bool operator ==(YesNo lhs, YesNo rhs) noexcept = default;

		////////////////////////////////////////////////////////////////
		//
		//	Yes, No
		//
		////////////////////////////////////////////////////////////////

		/// @brief Yes を示す定数
		static constexpr Helper Yes{ true };

		/// @brief No を示す定数
		static constexpr Helper No{ false };
	};
}

# include "detail/YesNo.ipp"

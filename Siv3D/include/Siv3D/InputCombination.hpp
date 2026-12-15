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
# include "Input.hpp"

namespace s3d
{
	class InputGroup;

	////////////////////////////////////////////////////////////////
	//
	//	InputCombination
	//
	////////////////////////////////////////////////////////////////

	class InputCombination
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		InputCombination() = default;

		[[nodiscard]]
		constexpr InputCombination(Input input1, Input input2) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	name
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		String name() const;

		////////////////////////////////////////////////////////////////
		//
		//	down, pressed, up
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		bool down() const;

		/// @brief 2 つの入力が指定順または同時に押され続けているかを返します。
		/// @return 両方が押されていて、1 番目の入力の押下時間が 2 番目以上の場合は true、それ以外の場合は false
		[[nodiscard]]
		bool pressed() const;

		[[nodiscard]]
		bool up() const;

		////////////////////////////////////////////////////////////////
		//
		//	pressedDuration
		//
		////////////////////////////////////////////////////////////////

		/// @brief 組み合わせが成立している時間を実時間で返します。
		/// @return `pressed()` が true の場合は 2 番目の入力の押下時間、それ以外の場合は 0 秒
		/// @see Input::pressedDuration()
		[[nodiscard]]
		Duration pressedDuration() const;

		////////////////////////////////////////////////////////////////
		//
		//	input1, input2
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		constexpr const Input& input1() const noexcept;

		[[nodiscard]]
		constexpr const Input& input2() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator |
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		InputGroup operator |(Input other) const;

		[[nodiscard]]
		InputGroup operator |(const InputCombination& other) const;

		[[nodiscard]]
		InputGroup operator |(const InputGroup& other) const;

		////////////////////////////////////////////////////////////////
		//
		//	asUint64
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		constexpr uint64 asUint64() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator ==
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		friend constexpr bool operator ==(InputCombination lhs, InputCombination rhs) noexcept
		{
			return (lhs.asUint64() == rhs.asUint64());
		}

		////////////////////////////////////////////////////////////////
		//
		//	operator <=>
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		friend constexpr auto operator <=>(InputCombination lhs, InputCombination rhs) noexcept
		{
			return (lhs.asUint64() <=> rhs.asUint64());
		}

		////////////////////////////////////////////////////////////////
		//
		//	operator <<
		//
		////////////////////////////////////////////////////////////////

		template <class CharType>
		friend std::basic_ostream<CharType>& operator <<(std::basic_ostream<CharType>& output, const InputCombination& value)
		{
			return output << value.name();
		}

		////////////////////////////////////////////////////////////////
		//
		//	Formatter
		//
		////////////////////////////////////////////////////////////////

		/// @brief 入力オブジェクトの組み合わせを文字列に変換します。
		/// @param formatData 文字列バッファ
		/// @param value 入力オブジェクトの組み合わせ
		/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
		friend void Formatter(FormatData& formatData, const InputCombination& value);

	private:

		Input m_input1, m_input2;
	};
}

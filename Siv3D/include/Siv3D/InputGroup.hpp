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
# include "Array.hpp"
# include "Input.hpp"
# include "InputCombination.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	InputGroup
	//
	////////////////////////////////////////////////////////////////

	class InputGroup
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		InputGroup() = default;

		[[nodiscard]]
		InputGroup(const Array<Input>& inputs, const Array<InputCombination>& inputCombinations);

		template <class ...Args>
		[[nodiscard]]
		InputGroup(const Args&... args);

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

		[[nodiscard]]
		bool pressed() const;

		[[nodiscard]]
		bool up() const;

		////////////////////////////////////////////////////////////////
		//
		//	pressedDuration
		//
		////////////////////////////////////////////////////////////////

		/// @brief グループ内で最も長い押下時間を実時間で返します。
		/// @return 各入力と組み合わせの `pressedDuration()` の最大値。空のグループでは 0 秒
		/// @see Input::pressedDuration(), InputCombination::pressedDuration()
		[[nodiscard]]
		Duration pressedDuration() const;

		////////////////////////////////////////////////////////////////
		//
		//	pressedCount
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		int32 pressedCount() const;

		////////////////////////////////////////////////////////////////
		//
		//	inputs
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		const Array<Input>& inputs() const;

		////////////////////////////////////////////////////////////////
		//
		//	inputCombinations
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		const Array<InputCombination>& inputCombinations() const;

		////////////////////////////////////////////////////////////////
		//
		//	operator |
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		InputGroup operator |(Input other) const noexcept;

		[[nodiscard]]
		InputGroup operator |(const InputCombination& other) const noexcept;

		[[nodiscard]]
		InputGroup operator |(const InputGroup& other) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator ==
		//
		////////////////////////////////////////////////////////////////

		friend bool operator ==(const InputGroup& lhs, const InputGroup& rhs);

		////////////////////////////////////////////////////////////////
		//
		//	operator <<
		//
		////////////////////////////////////////////////////////////////

		template <class CharType>
		friend std::basic_ostream<CharType>& operator <<(std::basic_ostream<CharType>& output, const InputGroup& value)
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
		friend void Formatter(FormatData& formatData, const InputGroup& value);

	private:

		Array<Input> m_inputs;

		Array<InputCombination> m_inputCombinations;

		template <class Type, class ...Args>
		void append(const Type& input, const Args&... args);

		void append();

		void append(const Input other);

		void append(const InputCombination& other);

		void append(const InputGroup& other);
	};
}

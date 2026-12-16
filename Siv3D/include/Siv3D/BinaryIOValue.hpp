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
# include <ranges>
# include <type_traits>
# include "Concepts.hpp"

namespace s3d
{
	struct MutableMappedMemoryView;
	struct MappedMemoryView;

	namespace Concept
	{
		////////////////////////////////////////////////////////////////
		//
		//	BinaryIOValue
		//
		////////////////////////////////////////////////////////////////

		/// @brief バイナリ入出力で値として読み書きする型のコンセプト
		/// @tparam Type 判定する型
		/// @remark トリビアルコピー可能な型から、ポインタ、メンバポインタ、std::nullptr_t、std::ranges::view、MutableMappedMemoryView、MappedMemoryView を除きます。
		/// @remark 構造体のメンバや配列の要素の型は個別に検査しません。
		template <class Type>
		concept BinaryIOValue = TriviallyCopyable<Type>
			&& (not Pointer<Type>)
			&& (not std::is_member_pointer_v<Type>)
			&& (not std::is_null_pointer_v<Type>)
			&& (not std::ranges::view<std::remove_cv_t<Type>>)
			&& (not std::same_as<std::remove_cv_t<Type>, MutableMappedMemoryView>)
			&& (not std::same_as<std::remove_cv_t<Type>, MappedMemoryView>);
	}

	namespace detail
	{
		template <class Type>
		concept BinaryWriteSource = Concept::BinaryIOValue<Type> && (not std::is_volatile_v<Type>);

		template <class Type>
		concept BinaryReadDestination = Concept::BinaryIOValue<Type>
			&& (not std::is_const_v<Type>) && (not std::is_volatile_v<Type>);

		template <class Type>
		concept BinaryReadValue = BinaryReadDestination<Type>
			&& std::default_initializable<Type> && std::move_constructible<Type>;
	}
}

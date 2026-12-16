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
# include <bit>
# include <limits>
# include "Memory.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	AlignedAllocator
	//
	////////////////////////////////////////////////////////////////

	/// @brief アライメント指定付きのメモリアロケータ
	/// @tparam Type アロケーションするオブジェクトの型
	/// @tparam Alignment `alignof(Type)` 以上の 2 のべき乗で指定するアライメント（バイト）
	template <class Type, size_t Alignment = alignof(Type)>
	class AlignedAllocator
	{
	public:

		static_assert(std::has_single_bit(Alignment), "Alignment must be a power of two");
		static_assert((alignof(Type) <= Alignment), "Alignment must be at least alignof(Type)");

		using value_type								= Type;
		using size_type									= std::size_t;
		using difference_type							= std::ptrdiff_t;

		using propagate_on_container_copy_assignment	= std::false_type;
		using propagate_on_container_move_assignment	= std::true_type;
		using propagate_on_container_swap				= std::true_type;
		using is_always_equal							= std::true_type;

		static constexpr size_t alignment = Alignment;

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		constexpr AlignedAllocator() noexcept = default;

		template <class U, size_t A>
		constexpr AlignedAllocator(const AlignedAllocator<U, A>&) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator ==
		//
		////////////////////////////////////////////////////////////////

		template <class U, size_t A>
		friend constexpr bool operator ==(const AlignedAllocator<Type, Alignment>&, const AlignedAllocator<U, A>&) noexcept
		{
			return (Alignment == A);
		}

		////////////////////////////////////////////////////////////////
		//
		//	allocate
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した要素数の未初期化メモリを確保します。
		/// @param n 要素数
		/// @return 指定のアライメントを満たすメモリの先頭ポインタ
		/// @throws std::bad_array_new_length 必要なバイト数が size_type に収まらない場合
		/// @throws std::bad_alloc メモリを確保できなかった場合
		[[nodiscard]]
		Type* allocate(size_type n);

		////////////////////////////////////////////////////////////////
		//
		//	deallocate
		//
		////////////////////////////////////////////////////////////////

		/// @brief allocate() で確保したメモリを解放します。
		/// @param p 確保したメモリの先頭ポインタ
		/// @param n 確保したときの要素数
		void deallocate(Type* p, size_type n) noexcept;

		template <class U>
		struct rebind
		{
			using other = AlignedAllocator<U, Alignment>;
		};
	};
}

# include "detail/AlignedAllocator.ipp"

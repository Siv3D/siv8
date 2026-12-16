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
# include "P2ShapeRef.hpp"
# include <iterator>
# include <ranges>

namespace s3d
{
	namespace detail
	{
		class P2ShapeIterator
		{
		public:

			using iterator_concept = std::input_iterator_tag;
			using value_type = P2ShapeRef;
			using difference_type = std::ptrdiff_t;

			[[nodiscard]]
			P2ShapeRef operator *() const noexcept
			{
				return m_shape;
			}

			P2ShapeIterator& operator ++() noexcept;

			void operator ++(int) noexcept
			{
				++(*this);
			}

			friend bool operator ==(const P2ShapeIterator& it, std::default_sentinel_t) noexcept
			{
				return ((it.m_remaining == 0) || (not it.m_shape.isValid()));
			}

		private:

			friend class s3d::P2BodyRef;

			P2ShapeIterator(P2ShapeRef shape, const uint32 count) noexcept
				: m_shape{ std::move(shape) }
				, m_remaining{ count } {}

			P2ShapeRef m_shape;
			uint32 m_remaining;
		};
	}

	/// @brief 物体に取り付けられた部品を追加順にたどる範囲
	/// @remark 部品の配列を作らずに列挙します。物体の寿命は延ばしません。
	/// @see P2BodyRef::shapes()
	using P2ShapeRange = std::ranges::subrange<detail::P2ShapeIterator, std::default_sentinel_t>;
}

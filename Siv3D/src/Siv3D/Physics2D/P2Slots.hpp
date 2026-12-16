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
# include <Siv3D/Array.hpp>
# include <Siv3D/Error.hpp>
# include <Siv3D/Physics2D/P2ID.hpp>
# include "../../ThirdParty/box2d/include/box2d/id.h"

namespace s3d::detail
{
	inline constexpr uint32 P2End = UINT32_MAX;

	// A world-local key holds the slot index above the creation number.
	// Keep the two key words first in public IDs so arm64 can pass the complete key in a register.
	struct P2IDAccess
	{
		[[nodiscard]]
		static constexpr uint64 Key(const auto& id) noexcept
		{
			return P2IDKey(id.m_low, id.m_high);
		}

		[[nodiscard]]
		static constexpr uint32 Index(const uint64 key) noexcept
		{
			return static_cast<uint32>(key >> P2LocalIDBits);
		}

		[[nodiscard]]
		static constexpr uint32 Index(const auto& id) noexcept
		{
			return Index(Key(id));
		}

		template <class ID>
		[[nodiscard]]
		static constexpr ID Make(const uint32 world, const uint64 key) noexcept
		{
			ID id;
			id.m_low = static_cast<uint32>(key);
			id.m_high = static_cast<uint32>(key >> 32);
			id.m_world = world;
			return id;
		}
	};

	template <class T>
	struct P2Slots
	{
		using ID = typename T::ID;
		static constexpr uint32 MaxSlots = ((1u << (64 - P2LocalIDBits)) - 1);

		struct Slot : T
		{
			// The upper 24 bits link free slots or live slots awaiting destruction after a query.
			// Store index + 1 so that zero encodes P2End. Queuing must preserve the local ID.
			uint64 serialAndLink = 0;

			[[nodiscard]]
			constexpr uint32 nextFree() const noexcept
			{
				return (static_cast<uint32>(serialAndLink >> P2LocalIDBits) - 1u);
			}

			constexpr void setNextFree(const uint32 index) noexcept
			{
				serialAndLink = ((serialAndLink & P2LocalIDMask) | (static_cast<uint64>(index + 1u) << P2LocalIDBits));
			}
		};

		Array<Slot> data;
		uint32 freeHead = P2End;
		uint32 count = 0;
		uint64 lastLocalID = 0;

		// Preflight the whole operation before creating any native bodies, shapes or joints.
		void checkCapacity(const size_t additional = 1, const bool internal = false) const
		{
			if ((additional > (MaxSlots - count)) || (!internal && (additional > (P2LocalIDMask - lastLocalID))))
			{
				throw Error{ "Physics2D: no more slots or local IDs available." };
			}
		}

		// Call checkCapacity() before acquiring a batch. Internal drag anchors use number zero.
		uint32 acquireUnchecked(const bool internal = false)
		{
			uint32 index = freeHead;
			if (index == P2End)
			{
				index = static_cast<uint32>(data.size());
				data.emplace_back();
			}
			else
			{
				auto& slot = data[index];
				freeHead = slot.nextFree();
				static_cast<T&>(slot) = T{};
			}
			++count;
			data[index].serialAndLink = (internal ? 0 : ++lastLocalID);
			return index;
		}

		void release(const uint32 index) noexcept
		{
			auto& slot = data[index];
			slot.handle = {};
			slot.setNextFree(freeHead);
			freeHead = index;
			--count;
		}

		[[nodiscard]]
		ID id(const uint32 world, const uint32 index) const noexcept
		{
			const uint64 key = ((static_cast<uint64>(index) << P2LocalIDBits) | (data[index].serialAndLink & P2LocalIDMask));
			return P2IDAccess::Make<ID>(world, key);
		}

		[[nodiscard]]
		bool contains(const ID id) const noexcept
		{
			const uint64 key = P2IDAccess::Key(id);
			const uint32 index = P2IDAccess::Index(key);
			return ((index < data.size()) && (((key ^ data[index].serialAndLink) & P2LocalIDMask) == 0)
				&& B2_IS_NON_NULL(data[index].handle));
		}
	};
}

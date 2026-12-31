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

namespace s3d
{
	constexpr AudioBus::AudioBus(const uint32 index) noexcept
		: m_index{ index } {}

	constexpr uint32 AudioBus::index() const noexcept
	{
		return m_index;
	}

	namespace detail
	{
		struct AudioBusFactory
		{
			template <uint32 Index>
			static consteval AudioBus Make() noexcept
			{
				static_assert(Index < 8);
				return AudioBus{ Index };
			}
		};
	}
}

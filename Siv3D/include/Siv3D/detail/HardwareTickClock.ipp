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
	////////////////////////////////////////////////////////////////
	//
	//	GetHardwareTickCount
	//
	////////////////////////////////////////////////////////////////

	inline uint64 GetHardwareTickCount() noexcept
	{
	# if SIV3D_PLATFORM(WINDOWS) && SIV3D_CPU(X86_64)

		return ::__rdtsc();

	# elif SIV3D_CPU(X86_64)

		uint32 hi, lo;
		__asm__ __volatile__("rdtsc" : "=a"(lo), "=d"(hi));
		return (static_cast<uint64>(lo) | (static_cast<uint64>(hi) << 32));

	# elif SIV3D_CPU(ARM64)

		uint64 value;
		__asm__ __volatile__("mrs %0, cntvct_el0" : "=r"(value));
		return value;

	# else

		# error Unimplemented

	# endif
	}

	////////////////////////////////////////////////////////////////
	//
	//	GetHardwareTickFrequency
	//
	////////////////////////////////////////////////////////////////

	inline uint64 GetHardwareTickFrequency() noexcept
	{
	# if SIV3D_CPU(ARM64)

		uint64 value;
		__asm__ __volatile__("mrs %0, cntfrq_el0" : "=r"(value));
		return value;

	# else

		return 0;

	# endif
	}

	////////////////////////////////////////////////////////////////
	//
	//	ticks
	//
	////////////////////////////////////////////////////////////////

	inline uint64 HardwareTickClock::ticks() const noexcept
	{
		return (GetHardwareTickCount() - m_start);
	}
}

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

# include <Siv3D/HardwareTickClock.hpp>
# include <Siv3D/Logger.hpp>
# include <Siv3D/Console.hpp>
# include <Siv3D/IntToString.hpp>
# include <Siv3D/Print.hpp>

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	log
	//
	////////////////////////////////////////////////////////////////

	void HardwareTickClock::log() const
	{
		const uint64 count = ticks();

		Logger.writeln(ToString(count).append(U" ticks"_sv));
	}

	////////////////////////////////////////////////////////////////
	//
	//	console
	//
	////////////////////////////////////////////////////////////////

	void HardwareTickClock::console() const
	{
		const uint64 count = ticks();

		Console.writeln(ToString(count).append(U" ticks"_sv));
	}

	////////////////////////////////////////////////////////////////
	//
	//	print
	//
	////////////////////////////////////////////////////////////////

	void HardwareTickClock::print() const
	{
		const uint64 count = ticks();

		Print.writeln(ToString(count).append(U" ticks"_sv));
	}
}

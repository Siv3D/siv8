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
# include <dlfcn.h>

namespace s3d::Test
{
	struct WriterFaultInjection
	{
		using Arm = void (*)(const char*, int);
		using Hits = int (*)();
		Arm arm = reinterpret_cast<Arm>(::dlsym(RTLD_DEFAULT, "Siv3DWriterCheckArm"));
		Hits hits = reinterpret_cast<Hits>(::dlsym(RTLD_DEFAULT, "Siv3DWriterCheckHits"));

		~WriterFaultInjection()
		{
			if (arm) { arm("", 0); }
		}
	};

	// Applies once to a .siv3d-* file directly inside the specified test directory, on any thread.
	struct StagedWriterFaultInjection
	{
		using Arm = bool (*)(const char*, int);
		using Check = bool (*)();
		using Release = void (*)();
		using Hits = int (*)();
		Arm arm = reinterpret_cast<Arm>(::dlsym(RTLD_DEFAULT, "Siv3DStagedWriterArm"));
		Check wait = reinterpret_cast<Check>(::dlsym(RTLD_DEFAULT, "Siv3DStagedWriterWait"));
		Release release = reinterpret_cast<Release>(::dlsym(RTLD_DEFAULT, "Siv3DStagedWriterRelease"));
		Hits hits = reinterpret_cast<Hits>(::dlsym(RTLD_DEFAULT, "Siv3DStagedWriterHits"));
		Check timedOut = reinterpret_cast<Check>(::dlsym(RTLD_DEFAULT, "Siv3DStagedWriterTimedOut"));

		[[nodiscard]]
		bool available() const noexcept
		{
			return (arm && wait && release && hits && timedOut);
		}

		~StagedWriterFaultInjection()
		{
			if (release) { release(); }
		}
	};
}

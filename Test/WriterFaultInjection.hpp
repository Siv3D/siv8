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
}

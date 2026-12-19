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
# include <Siv3D.hpp>

// ベンチマークを実行する場合 1, 実行しない場合 0
# define SIV3D_RUN_BENCHMARK 0

// 所用時間の長いテストを実行する場合 1, 実行しない場合 0
# define SIV3D_RUN_HEAVY_TEST 0

# if SIV3D_RUN_BENCHMARK

	//
	// nanobench
	//
	# include <ThirdParty/nanobench/nanobench.h>
	using ankerl::nanobench::Bench;
	using ankerl::nanobench::doNotOptimizeAway;

# endif

# include "Siv3DTestFramework.hpp"

namespace Catch
{
	// Image is a range, but printing every pixel obscures assertion diagnostics.
	template <>
	struct StringMaker<s3d::Image>
	{
		static std::string convert(const s3d::Image& image)
		{
			return "Image(" + std::to_string(image.width()) + "x" + std::to_string(image.height()) + ")";
		}
	};
}

s3d::int32 RunTest();

namespace s3d
{
	namespace Test
	{
		// Returns an absolute path beneath the output root established by RunTest().
		// Use '/' separators; absolute paths and '.' / '..' components are rejected.
		[[nodiscard]]
		FilePath OutputPath(FilePathView relativePath);

		// A required, read-only binary resource on both platforms.
		[[nodiscard]]
		FilePath BinaryResourcePath();

	# if SIV3D_PLATFORM(WINDOWS)
		// The caller removes the junction with RemoveDirectoryW before test cleanup.
		void CreateJunction(const NativeFilePath& link, FilePathView targetPath);
	# endif
	}

	class ScopedLogSilencer
	{
	public:

		ScopedLogSilencer()
		{
			Logger.setOutputLevel(LogLevel::Error);
		}

		~ScopedLogSilencer()
		{
			Logger.setOutputLevel(m_oldOutputLevel);
		}

	private:

		LogLevel m_oldOutputLevel = Logger.getOutputLevel();
	};
}

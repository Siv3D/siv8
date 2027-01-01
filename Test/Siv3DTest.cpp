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

# include <Siv3D.hpp>
# include "../Siv3D/src/Siv3D/AssetMonitor/CAssetMonitor.hpp"
# include "../Siv3D/src/Siv3D/Engine/Siv3DEngine.hpp"

# define ANKERL_NANOBENCH_IMPLEMENT
# include "ThirdParty/nanobench/nanobench.h"

# include "Siv3DTest.hpp"

# if SIV3D_PLATFORM(WINDOWS)
	# include <Siv3D/Windows/Windows.hpp>
	# include <winioctl.h>
# endif

namespace
{
	FilePath g_outputDirectory;

	// Unrelated tests create and release their own assets. Keep W100 active within
	// each test without treating consecutive tests as frames of one application.
	struct IsolateAssetMonitor final : Catch::EventListenerBase
	{
		using EventListenerBase::EventListenerBase;

		s3d::CAssetMonitor& monitor = *static_cast<s3d::CAssetMonitor*>(SIV3D_ENGINE(AssetMonitor));
		const s3d::CAssetMonitor initial = monitor;

		void testCaseEnded(const Catch::TestCaseStats&) override
		{
			monitor = initial;
		}
	};
}

CATCH_REGISTER_LISTENER(IsolateAssetMonitor)

FilePath s3d::Test::OutputPath(const FilePathView relativePath)
{
	if (g_outputDirectory.isEmpty())
	{
		throw Error{ U"Test output is available only while RunTest is executing." };
	}

	if (relativePath.isEmpty() || relativePath.starts_with(U'/')
		|| relativePath.contains(U'\\') || relativePath.contains(U':') || relativePath.contains(U'\0'))
	{
		throw Error{ U"Test output requires a relative path with '/' separators." };
	}

	for (size_t start = 0; start < relativePath.size();)
	{
		const size_t separator = relativePath.find(U'/', start);
		const size_t end = (separator == FilePathView::npos) ? relativePath.size() : separator;
		const FilePathView component = relativePath.substr(start, (end - start));
		if ((component == U".") || (component == U".."))
		{
			throw Error{ U"Test output paths must not contain '.' or '..' components." };
		}
		start = (end + 1);
	}

	return (g_outputDirectory + relativePath);
}

FilePath s3d::Test::BinaryResourcePath()
{
	return Resource(U"engine/font/min/siv3d-min.otf.zstdcmp");
}

# if SIV3D_PLATFORM(WINDOWS)

void s3d::Test::CreateJunction(const NativeFilePath& link, const FilePathView targetPath)
{
	std::wstring target = FileSystem::NativePath(targetPath);
	if (target.ends_with(L'\\'))
	{
		target.pop_back();
	}
	// Junction targets use an absolute local NT path.
	REQUIRE(target.size() >= 3);
	REQUIRE(target[1] == L':');
	const std::wstring substitute = (L"\\??\\" + target);
	// MountPointReparseBuffer layout from REPARSE_DATA_BUFFER, without a WDK dependency.
	struct MountPointBuffer
	{
		DWORD tag;
		WORD dataLength;
		WORD reserved;
		WORD substituteOffset;
		WORD substituteLength;
		WORD printOffset;
		WORD printLength;
		wchar_t paths[8192 - 8];
	} buffer{};
	static_assert(offsetof(MountPointBuffer, paths) == 16);
	static_assert(sizeof(MountPointBuffer) == MAXIMUM_REPARSE_DATA_BUFFER_SIZE);
	REQUIRE((substitute.size() + target.size() + 2) <= std::size(buffer.paths));
	buffer.tag = IO_REPARSE_TAG_MOUNT_POINT;
	buffer.substituteLength = static_cast<WORD>(substitute.size() * sizeof(wchar_t));
	buffer.printOffset = static_cast<WORD>(buffer.substituteLength + sizeof(wchar_t));
	buffer.printLength = static_cast<WORD>(target.size() * sizeof(wchar_t));
	buffer.dataLength = static_cast<WORD>(8 + buffer.printOffset + buffer.printLength + sizeof(wchar_t));
	std::copy(substitute.begin(), substitute.end(), buffer.paths);
	std::copy(target.begin(), target.end(), (buffer.paths + substitute.size() + 1));

	REQUIRE(::CreateDirectoryW(link.c_str(), nullptr) != 0);
	const HANDLE handle = ::CreateFileW(link.c_str(), GENERIC_WRITE,
		(FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE), nullptr, OPEN_EXISTING,
		(FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_BACKUP_SEMANTICS), nullptr);
	REQUIRE(handle != INVALID_HANDLE_VALUE);
	const ScopeExit closeHandle{ [handle] { ::CloseHandle(handle); } };
	DWORD returned = 0;
	const BOOL created = ::DeviceIoControl(handle, FSCTL_SET_REPARSE_POINT,
		&buffer, (8 + buffer.dataLength), nullptr, 0, &returned, nullptr);
	const DWORD error = created ? ERROR_SUCCESS : ::GetLastError();
	CAPTURE(error);
	REQUIRE(created != 0);
}

# endif

int32 RunTest()
{
	const auto& commandLineArgs = System::GetCommandLineArgs();
	if (commandLineArgs.contains(U"--test-only")
		&& (not commandLineArgs.contains(U"--test-verbose")))
	{
		Logger.setOutputLevel(LogLevel::Error);
	}

	# if SIV3D_PLATFORM(WINDOWS)
	if (not commandLineArgs.contains(U"--test-only"))
	{
		Console.open();
	}
	# else
	Console.open();
	# endif

	// Test paths are relative to the repository's platform App directory.
	// Reject an unexpected working directory before writing or removing files.
	const FilePath currentDirectory = FileSystem::CurrentDirectory();
	if ((not FileSystem::IsFile(U"../../Test/Siv3DTest.cpp"))
		|| ((currentDirectory != FileSystem::FullPath(U"../../macOS/App/"))
			&& (currentDirectory != FileSystem::FullPath(U"../../WindowsDesktop/App/"))))
	{
		Console << U"Tests must run from this repository's macOS/App or WindowsDesktop/App directory.";
		return 1;
	}

	Catch::Session session;
	session.configData().defaultColourMode = Catch::ColourMode::PlatformDefault;
	std::vector<std::string> arguments;
	try
	{
		arguments = Test::CatchArguments(System::GetArgc(), System::GetArgv());
	}
	catch (const std::invalid_argument& error)
	{
		Console << Unicode::FromUTF8(error.what());
		return 1;
	}
	std::vector<const char*> argv;
	argv.reserve(arguments.size());
	for (const auto& argument : arguments)
	{
		argv.push_back(argument.c_str());
	}
	if (const int32 result = session.applyCommandLine(static_cast<int32>(argv.size()), argv.data()))
	{
		return result;
	}

	const FilePath outputDirectory = FileSystem::FullPath(U"../../Test/output/");
	g_outputDirectory = outputDirectory;
	const ScopeExit resetOutputDirectory{ [] { g_outputDirectory.clear(); } };
	if (FileSystem::Exists(outputDirectory) && (not FileSystem::Remove(outputDirectory)))
	{
		Console << U"Could not clear test output: " << outputDirectory;
		return 1;
	}

	const int32 exitCode = session.run();

	if (FileSystem::Exists(outputDirectory) && (not FileSystem::Remove(outputDirectory)))
	{
		Console << U"Could not clear test output: " << outputDirectory;
		return 1;
	}
	return exitCode;
}

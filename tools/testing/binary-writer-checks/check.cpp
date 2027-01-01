// Standalone Windows writer checks. Only the sources rebuilt by run.ps1 use the wrappers.
# include <Siv3D/Blob.hpp>
# include <Siv3D/FileSystem.hpp>
# include <Siv3D/FileSystem/AtomicFileWriter.hpp>
# include <Siv3D/JSON.hpp>
# include <Siv3D/TextFileWriter.hpp>
# include <Siv3D/Unicode.hpp>
# include <Siv3D/Windows/Libraries.hpp>
# include <Siv3D/Windows/Windows.hpp>
# include <iostream>
# include <stdexcept>

void Main() {} // Link the library without starting the engine.

namespace
{
	enum class Fault { None, Write, ShortWrite, Close, Transient, Denied, SharingViolation, CompetingCreator };

	Fault pending = Fault::None;
	s3d::int32 renameCalls = 0;

	void Require(const bool condition, const char* message)
	{
		if (not condition)
		{
			throw std::runtime_error(message);
		}
	}

	// A fault must reach the selected native call and be observed by the public API.
	template <class F>
	void ExpectFailure(const Fault fault, F operation, const char* message)
	{
		pending = fault;
		const bool result = operation();
		Require((pending == Fault::None) && (not result), message);
	}

	void CheckRename(const s3d::FilePath& root, const Fault fault, const s3d::int32 expectedCalls)
	{
		using namespace s3d;
		const FilePath path = (root + U"target.bin");
		const bool overwrite = (fault != Fault::CompetingCreator);
		const Blob original{ "keep", 4 };
		if (overwrite)
		{
			Require(original.save(path), "Could not write the original file");
		}

		s3d::detail::AtomicFileWriter writer;
		Require(writer.open(path, overwrite), "Could not open the staged output");
		Require(writer.write("new", 3) == 3, "Could not write the staged output");
		pending = fault;
		renameCalls = 0;
		const bool committed = writer.commit();
		pending = Fault::None;
		Require(renameCalls == expectedCalls, "Unexpected number of rename attempts");
		Require(committed == (fault == Fault::Transient), "Unexpected commit result");
		Require(writer.alreadyExists() == (not overwrite), "Wrong destination conflict result");
		Require(not writer.cleanupError(), "Could not clean up the staged output");
		Require(Blob{ path } == (committed ? Blob{ "new", 3 } : original), "Unexpected destination contents");
		Require(std::filesystem::remove(path.toWstr()), "Could not remove the test destination");
		Require(FileSystem::IsEmptyDirectory(root), "Staged output was left behind");
	}
}

BOOL WINAPI WriterCheckWriteFile(HANDLE file, LPCVOID src, DWORD size, LPDWORD written, LPOVERLAPPED overlapped)
{
	if (pending == Fault::Write)
	{
		pending = Fault::None;
		*written = 0;
		::SetLastError(ERROR_DISK_FULL);
		return FALSE;
	}
	if (pending == Fault::ShortWrite)
	{
		pending = Fault::None;
		size /= 2;
	}
	return ::WriteFile(file, src, size, written, overlapped);
}

BOOL WINAPI WriterCheckCloseHandle(HANDLE file)
{
	const BOOL closed = ::CloseHandle(file);
	if (closed && (pending == Fault::Close))
	{
		pending = Fault::None;
		::SetLastError(ERROR_GEN_FAILURE);
		return FALSE;
	}
	return closed;
}

BOOL WINAPI WriterCheckMoveFileExW(LPCWSTR src, LPCWSTR dst, DWORD flags)
{
	++renameCalls;
	const bool competing = (pending == Fault::CompetingCreator);
	Require(flags == (competing ? 0u : MOVEFILE_REPLACE_EXISTING), "Overwrite policy changed on retry");
	if (pending == Fault::SharingViolation)
	{
		::SetLastError(ERROR_SHARING_VIOLATION);
		return FALSE;
	}
	if ((pending == Fault::Denied) || ((pending == Fault::Transient) && (renameCalls <= 2))
		|| (competing && (renameCalls == 1)))
	{
		::SetLastError(ERROR_ACCESS_DENIED);
		return FALSE;
	}
	if (competing && (renameCalls == 2))
	{
		// A different creator wins after the first refusal and before the real retry.
		Require(s3d::Blob{ "keep", 4 }.save(s3d::Unicode::FromWstring(dst)), "Could not create the competing file");
	}
	return ::MoveFileExW(src, dst, flags);
}

int wmain(int argc, wchar_t** argv)
{
	using namespace s3d;
	try
	{
		Require((argc == 2), "Expected a test output path");
		const FilePath path = Unicode::FromWstring(argv[1]);
		const JSON json = JSON::Parse(U"{\"value\":123}");
		Require(json.isObject(), "Could not create test JSON");

		for (const auto fault : { Fault::Write, Fault::ShortWrite, Fault::Close })
		{
			TextFileWriter writer{ path, TextEncoding::UTF8_NO_BOM };
			Require(writer.writeUTF8("buffered"), "Buffered write failed");
			if (fault == Fault::Close)
			{
				ExpectFailure(fault, [&] { return writer.close(); }, "Close error was lost");
			}
			else
			{
				ExpectFailure(fault, [&] { return writer.flush(); }, "Flush error was lost");
				Require((writer.hasError() && (not writer.writeln(U"more")) && (not writer.clear())), "Output continued after error");
				Require((not writer.close()), "Close lost earlier error");
			}
			Require(((not writer.isOpen()) && writer.hasError() && (not writer.close())), "Close did not preserve error");
			Require((writer.open(path, TextEncoding::UTF8_NO_BOM) && (not writer.hasError())), "Reopen did not clear error");

			if (fault != Fault::Close)
			{
				const std::string large(16384, 'x');
				ExpectFailure(fault, [&] { return writer.writeUTF8(large); }, "Direct write error was lost");
				Require((writer.hasError() && (not writer.close())), "Close lost direct write error");
			}
			else
			{
				Require(writer.close(), "Normal close failed");
			}

			ExpectFailure(fault, [&] { return json.save(path); }, "JSON::save lost the error");
			ExpectFailure(fault, [&] { return json.saveMinified(path); }, "JSON::saveMinified lost the error");
			Require(json.save(path), "Normal save failed");
		}

		std::cout << "Passed Windows TextFileWriter and JSON write, short-write, flush and close checks.\n";
		const FilePath root = (path + U".atomic/");
		Require(FileSystem::CreateDirectories(root), "Could not create the rename check directory");
		CheckRename(root, Fault::Transient, 3);
		CheckRename(root, Fault::Denied, 3);
		CheckRename(root, Fault::SharingViolation, 1);
		CheckRename(root, Fault::CompetingCreator, 2);
		std::cout << "Passed Windows AtomicFileWriter rename retry and competing creator checks.\n";
		return 0;
	}
	catch (const std::exception& e)
	{
		std::cerr << e.what() << '\n';
		return 1;
	}
}

// Standalone Windows writer checks. Only the backend built by run.ps1 uses the two wrappers.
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
	enum class Fault { None, Write, ShortWrite, Close };

	Fault pending = Fault::None;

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
		return 0;
	}
	catch (const std::exception& e)
	{
		std::cerr << e.what() << '\n';
		return 1;
	}
}

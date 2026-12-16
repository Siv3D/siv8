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

# include <Siv3D/BinaryFileWriter/BinaryFileWriterDetail.hpp>
# include <Siv3D/EngineLog.hpp>

namespace s3d
{
	bool BinaryFileWriter::BinaryFileWriterDetail::openNative(const FilePathView path, const FileWriteMode writeMode)
	{
		const bool append = (writeMode == FileWriteMode::Append);
		const std::wstring nativePath = path.toWstr();
		const HANDLE file = ::CreateFile2(nativePath.c_str(), GENERIC_WRITE, 0,
			(append ? OPEN_ALWAYS : CREATE_ALWAYS), nullptr);

		if (file == INVALID_HANDLE_VALUE)
		{
			const DWORD error = ::GetLastError();
			const String message = Platform::Windows::GetLastErrorMessage();
			LOG_FAIL(fmt::format("❌ BinaryFileWriter: Failed to open \"{}\" (CreateFile2, Win32 error {}). {}",
				m_fullPath, error, message));
			return false;
		}

		if (append)
		{
			LARGE_INTEGER end{};
			if (not ::SetFilePointerEx(file, {}, &end, FILE_END))
			{
				const DWORD error = ::GetLastError();
				::CloseHandle(file);
				LOG_FAIL(fmt::format("❌ BinaryFileWriter \"{}\": Failed to seek to end (SetFilePointerEx, Win32 error {})",
					m_fullPath, error));
				return false;
			}

			m_filePos = end.QuadPart;
		}

		m_file = file;
		return true;
	}

	bool BinaryFileWriter::BinaryFileWriterDetail::closeNative()
	{
		const bool closed = (::CloseHandle(m_file) != 0);
		m_file = INVALID_HANDLE_VALUE;
		if (not closed)
		{
			const DWORD error = ::GetLastError();
			LOG_FAIL(fmt::format("❌ BinaryFileWriter \"{}\": CloseHandle failed (Win32 error {})", m_fullPath, error));
		}
		return closed;
	}

	bool BinaryFileWriter::BinaryFileWriterDetail::flush()
	{
		return flushBuffer();
	}

	bool BinaryFileWriter::BinaryFileWriterDetail::seekNative(const int64 pos)
	{
		const LARGE_INTEGER distance{ .QuadPart = pos };
		if (not ::SetFilePointerEx(m_file, distance, nullptr, FILE_BEGIN))
		{
			const DWORD error = ::GetLastError();
			LOG_FAIL(fmt::format("❌ BinaryFileWriter \"{}\": SetFilePointerEx to byte {} failed (Win32 error {})",
				m_fullPath, pos, error));
			return false;
		}

		return true;
	}

	bool BinaryFileWriter::BinaryFileWriterDetail::truncateNative()
	{
		if (not ::SetEndOfFile(m_file))
		{
			const DWORD error = ::GetLastError();
			LOG_FAIL(fmt::format("❌ BinaryFileWriter \"{}\": SetEndOfFile failed (Win32 error {})", m_fullPath, error));
			return false;
		}

		return true;
	}

	size_t BinaryFileWriter::BinaryFileWriterDetail::writeNative(const Byte* const src, const size_t size)
	{
		size_t total = 0;
		while (total < size)
		{
			const DWORD count = static_cast<DWORD>(Min<size_t>((size - total), MAXDWORD));
			DWORD written = 0;
			if (not ::WriteFile(m_file, (src + total), count, &written, nullptr))
			{
				const DWORD error = ::GetLastError();
				LOG_FAIL(fmt::format("❌ BinaryFileWriter \"{}\": WriteFile failed at byte {} ({} of {} bytes written, Win32 error {})",
					m_fullPath, (m_filePos + static_cast<int64>(total)), total, size, error));
				break;
			}

			total += written;
			if (written != count)
			{
				LOG_FAIL(fmt::format("❌ BinaryFileWriter \"{}\": Short WriteFile at byte {} ({} of {} bytes written)",
					m_fullPath, m_filePos, total, size));
				break;
			}
		}

		return total;
	}
}

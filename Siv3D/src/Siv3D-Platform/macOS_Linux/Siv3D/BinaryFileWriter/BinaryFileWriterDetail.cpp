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

# include <cerrno>
# include <fcntl.h>
# include <unistd.h>
# include <Siv3D/BinaryFileWriter/BinaryFileWriterDetail.hpp>
# include <Siv3D/EngineLog.hpp>

namespace s3d
{
	bool BinaryFileWriter::BinaryFileWriterDetail::openNative(const FilePathView, const FileWriteMode writeMode)
	{
		const bool append = (writeMode == FileWriteMode::Append);
		// Append selects the initial position only. O_APPEND would override later setPos() calls.
		const auto nativePath = m_fullPath.toUTF8();
		const int fd = ::open(nativePath.c_str(), (O_WRONLY | O_CREAT | (append ? 0 : O_TRUNC)), 0666);
		if (fd == -1)
		{
			const int error = errno;
			LOG_FAIL(fmt::format("❌ BinaryFileWriter: Failed to open \"{}\" (errno {})", m_fullPath, error));
			return false;
		}

		// fdopen() does not truncate the file. Keep stdio for buffered writes and flush diagnostics.
		std::FILE* const file = ::fdopen(fd, "w");
		if (not file)
		{
			const int error = errno;
			::close(fd);
			LOG_FAIL(fmt::format("❌ BinaryFileWriter \"{}\": fdopen failed (errno {})", m_fullPath, error));
			return false;
		}

		if (append)
		{
			const auto end = ((::fseeko(file, 0, SEEK_END) == 0) ? ::ftello(file) : -1);
			if (end < 0)
			{
				const int error = errno;
				std::fclose(file);
				LOG_FAIL(fmt::format("❌ BinaryFileWriter \"{}\": Failed to seek to end (errno {})", m_fullPath, error));
				return false;
			}

			m_filePos = end;
		}

		m_file = file;
		return true;
	}

	bool BinaryFileWriter::BinaryFileWriterDetail::closeNative()
	{
		const bool closed = (std::fclose(m_file) == 0);
		m_file = nullptr;
		if (not closed)
		{
			const int error = errno;
			LOG_FAIL(fmt::format("❌ BinaryFileWriter \"{}\": fclose failed (errno {})", m_fullPath, error));
		}
		return closed;
	}

	bool BinaryFileWriter::BinaryFileWriterDetail::flush()
	{
		if ((not isOpen()) || (not flushBuffer()))
		{
			return (not m_hasError);
		}

		// Direct writes may still be buffered by stdio, even when our buffer is empty.
		if (std::fflush(m_file) != 0)
		{
			const int error = errno;
			m_hasError = true;
			LOG_FAIL(fmt::format("❌ BinaryFileWriter \"{}\": fflush failed at byte {} (errno {})", m_fullPath, m_filePos, error));
		}

		return (not m_hasError);
	}

	bool BinaryFileWriter::BinaryFileWriterDetail::seekNative(const int64 pos)
	{
		if (::fseeko(m_file, pos, SEEK_SET) != 0)
		{
			const int error = errno;
			LOG_FAIL(fmt::format("❌ BinaryFileWriter \"{}\": fseeko to byte {} failed (errno {})", m_fullPath, pos, error));
			return false;
		}

		return true;
	}

	bool BinaryFileWriter::BinaryFileWriterDetail::truncateNative()
	{
		if (::ftruncate(::fileno(m_file), 0) != 0)
		{
			const int error = errno;
			LOG_FAIL(fmt::format("❌ BinaryFileWriter \"{}\": ftruncate failed (errno {})", m_fullPath, error));
			return false;
		}

		return true;
	}

	size_t BinaryFileWriter::BinaryFileWriterDetail::writeNative(const Byte* const src, const size_t size)
	{
		const size_t written = std::fwrite(src, 1, size, m_file);
		if (written != size)
		{
			const int error = errno;
			LOG_FAIL(fmt::format("❌ BinaryFileWriter \"{}\": Short fwrite at byte {} ({} of {} bytes written, errno {})",
				m_fullPath, m_filePos, written, size, error));
		}

		return written;
	}
}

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

# include <cstring>
# include <Siv3D/EngineLog.hpp>
# include <Siv3D/Error.hpp>
# include <Siv3D/FileSystem.hpp>
# include "BinaryFileWriterDetail.hpp"

namespace s3d
{
	namespace
	{
		static const FilePath EmptyFilePath;

		[[noreturn]]
		static void ThrowWriteSrcError()
		{
			throw Error{ "BinaryFileWriter::write(): A non-null source pointer is required when writeSize is greater than 0." };
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	BinaryFileWriter::BinaryFileWriter() = default;

	BinaryFileWriter::BinaryFileWriter(const FilePathView path, const FileWriteMode writeMode)
		: BinaryFileWriter{}
	{
		open(path, writeMode);
	}

	BinaryFileWriter::BinaryFileWriter(BinaryFileWriter&& other) noexcept = default;

	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	BinaryFileWriter::~BinaryFileWriter() = default;

	////////////////////////////////////////////////////////////////
	//
	//	operator =
	//
	////////////////////////////////////////////////////////////////

	BinaryFileWriter& BinaryFileWriter::operator =(BinaryFileWriter&& other) noexcept = default;

	////////////////////////////////////////////////////////////////
	//
	//	open
	//
	////////////////////////////////////////////////////////////////

	bool BinaryFileWriter::open(const FilePathView path, const FileWriteMode writeMode)
	{
		if (path.contains(U'\0'))
		{
			close();
			LOG_FAIL("❌ BinaryFileWriter: The path contains a null character.");
			return false;
		}

		if (not pImpl)
		{
			pImpl = std::make_unique<BinaryFileWriterDetail>();
		}
		else if (pImpl->isOpen())
		{
			// Preserve views into path() while closing the current file.
			return pImpl->open(path.toString(), writeMode);
		}

		return pImpl->open(path, writeMode);
	}

	////////////////////////////////////////////////////////////////
	//
	//	close
	//
	////////////////////////////////////////////////////////////////

	bool BinaryFileWriter::close()
	{
		return ((not pImpl) || pImpl->close());
	}

	////////////////////////////////////////////////////////////////
	//
	//	isOpen
	//
	////////////////////////////////////////////////////////////////

	bool BinaryFileWriter::isOpen() const noexcept
	{
		return (pImpl && pImpl->isOpen());
	}

	////////////////////////////////////////////////////////////////
	//
	//	hasError
	//
	////////////////////////////////////////////////////////////////

	bool BinaryFileWriter::hasError() const noexcept
	{
		return (pImpl && pImpl->hasError());
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator bool
	//
	////////////////////////////////////////////////////////////////

	BinaryFileWriter::operator bool() const noexcept
	{
		return isOpen();
	}

	////////////////////////////////////////////////////////////////
	//
	//	flush
	//
	////////////////////////////////////////////////////////////////

	bool BinaryFileWriter::flush()
	{
		return ((not pImpl) || pImpl->flush());
	}

	////////////////////////////////////////////////////////////////
	//
	//	clear
	//
	////////////////////////////////////////////////////////////////

	void BinaryFileWriter::clear()
	{
		if (pImpl)
		{
			pImpl->clear();
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	size
	//
	////////////////////////////////////////////////////////////////

	int64 BinaryFileWriter::size() const
	{
		return (pImpl ? pImpl->size() : 0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getPos
	//
	////////////////////////////////////////////////////////////////

	int64 BinaryFileWriter::getPos() const
	{
		return (pImpl ? pImpl->getPos() : 0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	setPos
	//
	////////////////////////////////////////////////////////////////

	bool BinaryFileWriter::setPos(const int64 pos)
	{
		return (pImpl && pImpl->setPos(pos));
	}

	////////////////////////////////////////////////////////////////
	//
	//	seekToEnd
	//
	////////////////////////////////////////////////////////////////

	int64 BinaryFileWriter::seekToEnd()
	{
		if (not isOpen())
		{
			return 0;
		}

		const int64 end = pImpl->size();
		return (pImpl->setPos(end) ? end : -1);
	}

	////////////////////////////////////////////////////////////////
	//
	//	write
	//
	////////////////////////////////////////////////////////////////

	int64 BinaryFileWriter::write(const void* src, const int64 writeSize)
	{
		if (writeSize <= 0)
		{
			return 0;
		}

		if (src == nullptr)
		{
			ThrowWriteSrcError();
		}

		return (pImpl ? pImpl->write(NonNull{ src }, static_cast<size_t>(writeSize)) : 0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	path
	//
	////////////////////////////////////////////////////////////////

	const FilePath& BinaryFileWriter::path() const noexcept
	{
		return (pImpl ? pImpl->path() : EmptyFilePath);
	}

	////////////////////////////////////////////////////////////////
	//
	//	BinaryFileWriterDetail
	//
	////////////////////////////////////////////////////////////////

	BinaryFileWriter::BinaryFileWriterDetail::~BinaryFileWriterDetail()
	{
		close();
	}

	bool BinaryFileWriter::BinaryFileWriterDetail::open(const FilePathView path, const FileWriteMode writeMode)
	{
		close();

		if (not path)
		{
			LOG_FAIL("❌ BinaryFileWriter: path is empty");
			return false;
		}

		if ((writeMode != FileWriteMode::Trunc) && (writeMode != FileWriteMode::Append))
		{
			LOG_FAIL("❌ BinaryFileWriter: Invalid write mode");
			return false;
		}

		if (FileSystem::IsResourcePath(path))
		{
			LOG_FAIL(fmt::format("❌ BinaryFileWriter: Cannot write to resource \"{}\"", path.toUTF8()));
			return false;
		}

		FilePath fullPath;
		const FilePath parent = FileSystem::ParentPath(path, 0, fullPath);
		if (parent && (not FileSystem::Exists(parent)) && (not FileSystem::CreateDirectories(parent)))
		{
			LOG_FAIL(fmt::format("❌ BinaryFileWriter: Failed to create parent directories \"{}\"", parent));
			return false;
		}

		m_fullPath = (fullPath ? std::move(fullPath) : path.toString());
		if (not openNative(path, writeMode))
		{
			m_fullPath.clear();
			return false;
		}

		m_fileSize = m_filePos;
		m_hasError = false;
		LOG_DEBUG(fmt::format("BinaryFileWriter: Opened \"{}\" at byte {}", m_fullPath, m_filePos));
		return true;
	}

	bool BinaryFileWriter::BinaryFileWriterDetail::close()
	{
		if (not isOpen())
		{
			return (not m_hasError);
		}

		flush();
		if (not closeNative())
		{
			m_hasError = true;
		}

		LOG_DEBUG(fmt::format("BinaryFileWriter: Closed \"{}\"", m_fullPath));
		m_fullPath.clear();
		m_filePos = m_fileSize = 0;
		m_buffered = 0;
		return (not m_hasError);
	}

	void BinaryFileWriter::BinaryFileWriterDetail::clear()
	{
		if ((not isOpen()) || m_hasError)
		{
			return;
		}

		m_buffered = 0;
		if (not seekNative(0))
		{
			m_hasError = true;
			return;
		}

		m_filePos = 0;
		if (not truncateNative())
		{
			m_hasError = true;
			return;
		}

		m_fileSize = 0;
	}

	bool BinaryFileWriter::BinaryFileWriterDetail::setPos(const int64 pos)
	{
		if ((not isOpen()) || m_hasError || (not InRange<int64>(pos, 0, size())))
		{
			return false;
		}

		if (pos == getPos())
		{
			return true;
		}

		if ((not flush()) || (not seekNative(pos)))
		{
			m_hasError = true;
			return false;
		}

		m_filePos = pos;
		return true;
	}

	int64 BinaryFileWriter::BinaryFileWriterDetail::write(const NonNull<const void*> src, const size_t size)
	{
		if ((not isOpen()) || m_hasError)
		{
			return 0;
		}

		if ((BufferSize - m_buffered) < size)
		{
			if (m_buffered && (not flush()))
			{
				return 0;
			}

			if (BufferSize < size)
			{
				return writeThrough(static_cast<const Byte*>(src.get()), size);
			}
		}

		if (not m_buffer)
		{
			m_buffer = std::make_unique_for_overwrite<Byte[]>(BufferSize);
		}

		std::memcpy((m_buffer.get() + m_buffered), src.get(), size);
		m_buffered += size;
		return static_cast<int64>(size);
	}

	bool BinaryFileWriter::BinaryFileWriterDetail::flushBuffer()
	{
		if (m_buffered)
		{
			writeThrough(m_buffer.get(), m_buffered);
			m_buffered = 0;
		}

		return (not m_hasError);
	}

	int64 BinaryFileWriter::BinaryFileWriterDetail::writeThrough(const Byte* const src, const size_t size)
	{
		const size_t written = writeNative(src, size);
		m_filePos += static_cast<int64>(written);
		m_fileSize = Max(m_fileSize, m_filePos);
		m_hasError = (written != size);
		return static_cast<int64>(written);
	}
}

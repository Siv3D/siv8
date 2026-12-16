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
# include <unistd.h>
# include <fcntl.h>
# include <sys/stat.h>
# include <sys/mman.h>
# include <Siv3D/FileSystem.hpp>
# include <Siv3D/FormatUtility.hpp>
# include <Siv3D/EngineLog.hpp>
# include <Siv3D/MemoryMappedFile/MemoryMapping.hpp>
# include "ReadOnlyMemoryMappedFileDetail.hpp"

namespace s3d
{
	ReadOnlyMemoryMappedFile::ReadOnlyMemoryMappedFileDetail::~ReadOnlyMemoryMappedFileDetail()
	{
		close();
	}

	bool ReadOnlyMemoryMappedFile::ReadOnlyMemoryMappedFileDetail::open(FilePath path)
	{
		LOG_DEBUG(fmt::format("ReadOnlyMemoryMappedFile::ReadOnlyMemoryMappedFileDetail::open(\"{}\")", path));

		close();

		if (path.isEmpty())
		{
			return false;
		}

		{
			const auto nativePath = path.toUTF8();
			const int fileHandle = ::open(nativePath.c_str(), (O_RDONLY | O_NONBLOCK | O_CLOEXEC));

			if (fileHandle == -1)
			{
				const int error = errno;
				LOG_FAIL(fmt::format("❌ ReadOnlyMemoryMappedFile \"{}\": open failed (errno {})", path, error));
				return false;
			}

			struct stat s{};
			if (::fstat(fileHandle, &s) != 0)
			{
				const int error = errno;
				::close(fileHandle);
				LOG_FAIL(fmt::format("❌ ReadOnlyMemoryMappedFile \"{}\": fstat failed (errno {})", path, error));
				return false;
			}

			if (not S_ISREG(s.st_mode))
			{
				::close(fileHandle);
				LOG_FAIL(fmt::format("❌ ReadOnlyMemoryMappedFile \"{}\": Not a regular file", path));
				return false;
			}

			m_file =
			{
				.fileHandle		= fileHandle,
				.baseAddress	= nullptr,
				.mapLength		= 0,
			};

			m_info =
			{
				.fullPath	= std::move(path),
				.fileSize	= s.st_size,
				.isOpen		= true,
			};

			LOG_INFO(fmt::format("📤 ReadOnlyMemoryMappedFile: Opened file `{0}` size: {1}", nativePath, FormatDataSize(m_info.fileSize)));
		}

		return true;
	}

	void ReadOnlyMemoryMappedFile::ReadOnlyMemoryMappedFileDetail::close()
	{
		if (not m_info.isOpen)
		{
			return;
		}

		unmap();
		if (isMapped())
		{
			// ファイルを閉じてもマップは解除されないため、状態を破棄する前に一度だけ再試行する。
			unmap();
		}

		if (::close(m_file.fileHandle) != 0)
		{
			const int error = errno;
			LOG_FAIL(fmt::format("❌ ReadOnlyMemoryMappedFile \"{}\": close failed (errno {})", m_info.fullPath, error));
		}
		else
		{
			LOG_INFO(fmt::format("📥 ReadOnlyMemoryMappedFile: File `{0}` closed", m_info.fullPath));
		}

		m_file = {};
		m_info = {};
	}

	bool ReadOnlyMemoryMappedFile::ReadOnlyMemoryMappedFileDetail::isOpen() const
	{
		return m_info.isOpen;
	}

	bool ReadOnlyMemoryMappedFile::ReadOnlyMemoryMappedFileDetail::isMapped() const noexcept
	{
		return (m_file.baseAddress != nullptr);
	}

	MappedMemoryView ReadOnlyMemoryMappedFile::ReadOnlyMemoryMappedFileDetail::map(const size_t offset, const size_t requestSize)
	{
		if ((not isOpen()) || isMapped())
		{
			return{};
		}

		if ((static_cast<uint64>(m_info.fileSize) <= offset) || (requestSize == 0))
		{
			return{};
		}

		const size_t mapSize = Min(requestSize, (static_cast<size_t>(m_info.fileSize) - offset));
		const size_t prefix = (offset % detail::GetMappingGranularity());
		const size_t mapLength = (prefix + mapSize);
		void* const baseAddress = ::mmap(nullptr, mapLength, PROT_READ, MAP_SHARED,
			m_file.fileHandle, static_cast<off_t>(offset - prefix));

		if (baseAddress == MAP_FAILED)
		{
			const int error = errno;
			LOG_FAIL(fmt::format("❌ ReadOnlyMemoryMappedFile \"{}\": mmap failed (offset {}, size {}, file size {}, errno {})",
				m_info.fullPath, offset, mapSize, m_info.fileSize, error));
			return{};
		}

		m_file.baseAddress = static_cast<Byte*>(baseAddress);
		m_file.mapLength = mapLength;

		return{ .data = (m_file.baseAddress + prefix), .size = mapSize };
	}

	void ReadOnlyMemoryMappedFile::ReadOnlyMemoryMappedFileDetail::unmap()
	{
		if (not isMapped())
		{
			return;
		}

		if (::munmap(m_file.baseAddress, m_file.mapLength) != 0)
		{
			const int error = errno;
			LOG_FAIL(fmt::format("❌ ReadOnlyMemoryMappedFile \"{}\": munmap failed (length {}, errno {})",
				m_info.fullPath, m_file.mapLength, error));
			return;
		}

		m_file.baseAddress = nullptr;
		m_file.mapLength = 0;
	}

	int64 ReadOnlyMemoryMappedFile::ReadOnlyMemoryMappedFileDetail::size() const
	{
		return m_info.fileSize;
	}

	const FilePath& ReadOnlyMemoryMappedFile::ReadOnlyMemoryMappedFileDetail::path() const
	{
		return m_info.fullPath;
	}
}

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
# include <limits>
# include <Siv3D/FileSystem.hpp>
# include <Siv3D/FormatUtility.hpp>
# include <Siv3D/EngineLog.hpp>
# include <Siv3D/MemoryMappedFile/MemoryMapping.hpp>
# include "MemoryMappedFileDetail.hpp"
# if SIV3D_PLATFORM(MACOS)
#	include <Siv3D/FileSystem/macOSFileSystem.hpp>
# endif

namespace s3d
{
	MemoryMappedFile::MemoryMappedFileDetail::~MemoryMappedFileDetail()
	{
		close();
	}

	bool MemoryMappedFile::MemoryMappedFileDetail::open(FilePath path, const ExistingFilePolicy ifExists, const MissingFilePolicy ifNotFound)
	{
		LOG_DEBUG(fmt::format("MemoryMappedFile::MemoryMappedFileDetail::open(\"{}\")", path));

		close();

		if (path.isEmpty())
		{
			return false;
		}

		# if SIV3D_PLATFORM(MACOS)
			const bool isResource = detail::IsResourceFullPath(path);
		# else
			const bool isResource = FileSystem::IsResourcePath(path);
		# endif

		if (isResource)
		{
			LOG_FAIL(fmt::format("❌ MemoryMappedFile: Resource `{0}` cannot be opened as writable", path.toUTF8()));
			return false;
		}

		{
			int32 openMode = (O_RDWR | O_NONBLOCK | O_CLOEXEC);

			switch (ifExists)
			{
			case ExistingFilePolicy::JustOpen:
				{
					openMode |= ((ifNotFound == MissingFilePolicy::Create) ? O_CREAT : 0);
					break;
				}
			case ExistingFilePolicy::Truncate:
				{
					openMode |= ((ifNotFound == MissingFilePolicy::Create) ? (O_TRUNC | O_CREAT) : O_TRUNC);
					break;
				}
			default:
				{
					if (ifNotFound == MissingFilePolicy::Create)
					{
						openMode |= (O_EXCL | O_CREAT);
					}
					else
					{
						return false;
					}
				}
			}

			const auto nativePath = path.toUTF8();
			const int fileHandle = ::open(nativePath.c_str(), openMode, (S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH));

			if (fileHandle == -1)
			{
				const int error = errno;
				LOG_FAIL(fmt::format("❌ MemoryMappedFile \"{}\": open failed (errno {})", path, error));
				return false;
			}

			struct stat s{};
			if (::fstat(fileHandle, &s) != 0)
			{
				const int error = errno;
				::close(fileHandle);
				LOG_FAIL(fmt::format("❌ MemoryMappedFile \"{}\": fstat failed (errno {})", path, error));
				return false;
			}

			if (not S_ISREG(s.st_mode))
			{
				::close(fileHandle);
				LOG_FAIL(fmt::format("❌ MemoryMappedFile \"{}\": Not a regular file", path));
				return false;
			}

			m_file =
			{
				.fileHandle = fileHandle,
				.baseAddress = nullptr,
				.mapLength = 0,
			};

			m_info =
			{
				.fullPath = std::move(path),
				.fileSize = s.st_size,
				.isOpen = true,
			};

			LOG_INFO(fmt::format("📤 MemoryMappedFile: Opened file `{0}` size: {1}", nativePath, FormatDataSize(m_info.fileSize)));
		}

		return true;
	}

	void MemoryMappedFile::MemoryMappedFileDetail::close()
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
			LOG_FAIL(fmt::format("❌ MemoryMappedFile \"{}\": close failed (errno {})", m_info.fullPath, error));
		}
		else
		{
			LOG_INFO(fmt::format("📥 MemoryMappedFile: File `{0}` closed", m_info.fullPath));
		}

		m_file = {};
		m_info = {};
	}

	bool MemoryMappedFile::MemoryMappedFileDetail::isOpen() const
	{
		return m_info.isOpen;
	}

	bool MemoryMappedFile::MemoryMappedFileDetail::isMapped() const noexcept
	{
		return (m_file.baseAddress != nullptr);
	}

	MutableMappedMemoryView MemoryMappedFile::MemoryMappedFileDetail::map(const size_t offset, const size_t requestSize)
	{
		if ((not isOpen()) || isMapped())
		{
			return{};
		}

		// ファイルサイズよりも大きいオフセットが指定された場合は失敗
		if (static_cast<uint64>(m_info.fileSize) < offset)
		{
			return{};
		}

		if ((requestSize == 0)
			|| (requestSize > (static_cast<uint64>(std::numeric_limits<int64>::max()) - offset)))
		{
			return{};
		}

		const int64 end = static_cast<int64>(offset + requestSize);
		if (m_info.fileSize < end)
		{
			if (::ftruncate(m_file.fileHandle, end) != 0)
			{
				const int error = errno;
				LOG_FAIL(fmt::format("❌ MemoryMappedFile \"{}\": ftruncate failed (size {} to {}, errno {})",
					m_info.fullPath, m_info.fileSize, end, error));
				return{};
			}

			m_info.fileSize = end;
		}

		const size_t prefix = (offset % detail::GetMappingGranularity());
		const size_t mapLength = (prefix + requestSize);
		void* const baseAddress = ::mmap(nullptr, mapLength, (PROT_READ | PROT_WRITE), MAP_SHARED,
			m_file.fileHandle, static_cast<off_t>(offset - prefix));

		if (baseAddress == MAP_FAILED)
		{
			const int error = errno;
			LOG_FAIL(fmt::format("❌ MemoryMappedFile \"{}\": mmap failed (offset {}, size {}, file size {}, errno {})",
				m_info.fullPath, offset, requestSize, m_info.fileSize, error));
			return{};
		}

		m_file.baseAddress = static_cast<Byte*>(baseAddress);
		m_file.mapLength = mapLength;

		return{ .data = (m_file.baseAddress + prefix), .size = requestSize };
	}

	void MemoryMappedFile::MemoryMappedFileDetail::unmap()
	{
		if (not isMapped())
		{
			return;
		}

		if (::munmap(m_file.baseAddress, m_file.mapLength) != 0)
		{
			const int error = errno;
			LOG_FAIL(fmt::format("❌ MemoryMappedFile \"{}\": munmap failed (length {}, errno {})",
				m_info.fullPath, m_file.mapLength, error));
			return;
		}

		m_file.baseAddress = nullptr;
		m_file.mapLength = 0;
	}

	bool MemoryMappedFile::MemoryMappedFileDetail::flush() const
	{
		if (not m_info.isOpen)
		{
			return false;
		}

		if (isMapped() && (::msync(m_file.baseAddress, m_file.mapLength, MS_SYNC) != 0))
		{
			const int error = errno;
			LOG_FAIL(fmt::format("❌ MemoryMappedFile \"{}\": msync failed (length {}, errno {})",
				m_info.fullPath, m_file.mapLength, error));
			return false;
		}

		if (::fsync(m_file.fileHandle) != 0)
		{
			const int error = errno;
			LOG_FAIL(fmt::format("❌ MemoryMappedFile \"{}\": fsync failed (errno {})", m_info.fullPath, error));
			return false;
		}

		return true;
	}

	int64 MemoryMappedFile::MemoryMappedFileDetail::size() const
	{
		return m_info.fileSize;
	}

	const FilePath& MemoryMappedFile::MemoryMappedFileDetail::path() const
	{
		return m_info.fullPath;
	}
}

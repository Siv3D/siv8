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

# include <limits>
# include <Siv3D/FileSystem.hpp>
# include <Siv3D/FormatUtility.hpp>
# include <Siv3D/EngineLog.hpp>
# include <Siv3D/MemoryMappedFile/MemoryMapping.hpp>
# include "MemoryMappedFileDetail.hpp"

namespace s3d
{
	namespace detail
	{
		HANDLE OpenFileForMapping(const FilePath& path, const DWORD access, const DWORD mode, int64& fileSize)
		{
			const char* const owner = ((access & GENERIC_WRITE) ? "MemoryMappedFile" : "ReadOnlyMemoryMappedFile");
			const std::wstring nativePath = path.toWstr();
			const HANDLE file = ::CreateFileW(nativePath.c_str(), access, (FILE_SHARE_READ | FILE_SHARE_WRITE),
				nullptr, mode, FILE_ATTRIBUTE_NORMAL, nullptr);

			if (file == INVALID_HANDLE_VALUE)
			{
				const DWORD error = ::GetLastError();
				LOG_FAIL(fmt::format("❌ {} \"{}\": CreateFileW failed (Win32 error {})", owner, path, error));
				return INVALID_HANDLE_VALUE;
			}

			const DWORD type = ::GetFileType(file);
			if (type != FILE_TYPE_DISK)
			{
				const DWORD error = ((type == FILE_TYPE_UNKNOWN) ? ::GetLastError() : NO_ERROR);
				CloseMappedHandle(file, path, "file");
				if (error)
				{
					LOG_FAIL(fmt::format("❌ {} \"{}\": GetFileType failed (Win32 error {})", owner, path, error));
				}
				else
				{
					LOG_FAIL(fmt::format("❌ {} \"{}\": Unsupported file type ({})", owner, path, type));
				}
				return INVALID_HANDLE_VALUE;
			}

			LARGE_INTEGER size{};
			if (not ::GetFileSizeEx(file, &size))
			{
				const DWORD error = ::GetLastError();
				CloseMappedHandle(file, path, "file");
				LOG_FAIL(fmt::format("❌ {} \"{}\": GetFileSizeEx failed (Win32 error {})", owner, path, error));
				return INVALID_HANDLE_VALUE;
			}
			if (size.QuadPart < 0)
			{
				CloseMappedHandle(file, path, "file");
				LOG_FAIL(fmt::format("❌ {} \"{}\": Invalid file size ({})", owner, path, size.QuadPart));
				return INVALID_HANDLE_VALUE;
			}

			fileSize = size.QuadPart;
			return file;
		}

		void CloseMappedHandle(const HANDLE handle, const FilePath& path, const char* const kind)
		{
			if (not ::CloseHandle(handle))
			{
				const DWORD error = ::GetLastError();
				LOG_FAIL(fmt::format("❌ Memory mapping \"{}\": CloseHandle({}) failed (Win32 error {})", path, kind, error));
			}
		}

		bool UnmapFileView(const void* const baseAddress, const HANDLE mapping, const FilePath& path)
		{
			if (not ::UnmapViewOfFile(baseAddress))
			{
				const DWORD error = ::GetLastError();
				LOG_FAIL(fmt::format("❌ Memory mapping \"{}\": UnmapViewOfFile failed (Win32 error {})", path, error));
				return false;
			}

			CloseMappedHandle(mapping, path, "mapping");
			return true;
		}

		void CloseMappedFile(const HANDLE file, const void* const baseAddress, const HANDLE mapping, const FilePath& path)
		{
			// unmap() に失敗していたら最後に一度だけ再試行し、成否にかかわらずハンドルを閉じる
			if (mapping && (not UnmapFileView(baseAddress, mapping, path)))
			{
				CloseMappedHandle(mapping, path, "mapping");
			}
			CloseMappedHandle(file, path, "file");
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	MemoryMappedFile::MemoryMappedFileDetail::~MemoryMappedFileDetail()
	{
		close();
	}

	////////////////////////////////////////////////////////////////
	//
	//	open
	//
	////////////////////////////////////////////////////////////////

	bool MemoryMappedFile::MemoryMappedFileDetail::open(FilePath path, const ExistingFilePolicy ifExists, const MissingFilePolicy ifNotFound)
	{
		LOG_DEBUG(fmt::format("MemoryMappedFile::MemoryMappedFileDetail::open(\"{0}\")", path.toUTF8()));

		close();

		if (path.isEmpty())
		{
			return false;
		}

		if (FileSystem::IsResourcePath(path))
		{
			LOG_FAIL(fmt::format("❌ MemoryMappedFile: Resource `{0}` cannot be opened as writable", path.toUTF8()));

			return false;
		}

		DWORD openMode;

		switch (ifExists)
		{
		case ExistingFilePolicy::JustOpen:
			{
				openMode = ((ifNotFound == MissingFilePolicy::Create) ? OPEN_ALWAYS : OPEN_EXISTING);
				break;
			}
		case ExistingFilePolicy::Truncate:
			{
				openMode = ((ifNotFound == MissingFilePolicy::Create) ? CREATE_ALWAYS : TRUNCATE_EXISTING);
				break;
			}
		default: // ExistingFilePolicy::Fail
			{
				if (ifNotFound == MissingFilePolicy::Create)
				{
					openMode = CREATE_NEW;
				}
				else
				{
					return false;
				}
			}
		}

		int64 fileSize;
		const HANDLE fileHandle = detail::OpenFileForMapping(path, (GENERIC_READ | GENERIC_WRITE), openMode, fileSize);
		if (fileHandle == INVALID_HANDLE_VALUE)
		{
			return false;
		}

		m_file =
		{
			.fileHandle		= fileHandle,
			.fileMapping	= nullptr,
			.baseAddress	= nullptr,
			.mapLength		= 0,
		};

		m_info =
		{
			.fullPath	= std::move(path),
			.fileSize	= fileSize,
			.isOpen		= true,
		};

		LOG_INFO(fmt::format("📤 MemoryMappedFile: Opened file `{0}` size: {1}", m_info.fullPath, FormatDataSize(m_info.fileSize)));

		return true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	close
	//
	////////////////////////////////////////////////////////////////

	void MemoryMappedFile::MemoryMappedFileDetail::close()
	{
		if (not m_info.isOpen)
		{
			return;
		}

		unmap();

		detail::CloseMappedFile(m_file.fileHandle, m_file.baseAddress, m_file.fileMapping, m_info.fullPath);
		m_file = {};

		LOG_INFO(fmt::format("📥 MemoryMappedFile: File `{0}` closed", m_info.fullPath));

		m_info = {};
	}

	////////////////////////////////////////////////////////////////
	//
	//	isOpen
	//
	////////////////////////////////////////////////////////////////

	bool MemoryMappedFile::MemoryMappedFileDetail::isOpen() const
	{
		return m_info.isOpen;
	}

	////////////////////////////////////////////////////////////////
	//
	//	isMapped
	//
	////////////////////////////////////////////////////////////////

	bool MemoryMappedFile::MemoryMappedFileDetail::isMapped() const noexcept
	{
		return (m_file.fileMapping != nullptr);
	}

	////////////////////////////////////////////////////////////////
	//
	//	map
	//
	////////////////////////////////////////////////////////////////

	MutableMappedMemoryView MemoryMappedFile::MemoryMappedFileDetail::map(const size_t offset, const size_t requestSize)
	{
		if ((not m_info.isOpen) || isMapped())
		{
			return{};
		}

		// ファイルサイズよりも大きいオフセットが指定された場合は失敗
		if (static_cast<uint64>(m_info.fileSize) < offset)
		{
			return{};
		}

		const size_t mapSize = requestSize;

		if ((mapSize == 0)
			|| (mapSize > (static_cast<uint64>(std::numeric_limits<int64>::max()) - offset)))
		{
			return{};
		}

		const size_t granularity = detail::GetMappingGranularity();
		const size_t internalOffset = (offset / granularity * granularity);
		const size_t mapLength = (offset - internalOffset + mapSize);

		const HANDLE fileMapping = ::CreateFileMappingW(
			m_file.fileHandle, 0, PAGE_READWRITE,
			static_cast<DWORD>(static_cast<uint64>(offset + mapSize) >> 32), static_cast<DWORD>(offset + mapSize), nullptr);

		if (fileMapping == nullptr)
		{
			const DWORD error = ::GetLastError();
			LOG_FAIL(fmt::format("❌ MemoryMappedFile \"{}\": CreateFileMappingW failed (offset {}, size {}, file size {}, Win32 error {})",
				m_info.fullPath, offset, mapSize, m_info.fileSize, error));
			return{};
		}

		if (static_cast<size_t>(m_info.fileSize) < (offset + mapSize))
		{
			m_info.fileSize = static_cast<int64>(offset + mapSize);
		}

		m_file.baseAddress = static_cast<Byte*>(::MapViewOfFile(
			fileMapping, FILE_MAP_WRITE, static_cast<DWORD>(static_cast<uint64>(internalOffset) >> 32),
			static_cast<DWORD>(internalOffset), mapLength));

		if (m_file.baseAddress == nullptr)
		{
			const DWORD error = ::GetLastError();
			detail::CloseMappedHandle(fileMapping, m_info.fullPath, "mapping");
			LOG_FAIL(fmt::format("❌ MemoryMappedFile \"{}\": MapViewOfFile failed (offset {}, size {}, file size {}, Win32 error {})",
				m_info.fullPath, offset, mapSize, m_info.fileSize, error));
			return{};
		}

		m_file.fileMapping = fileMapping;
		m_file.mapLength = mapLength;

		return{ .data = (m_file.baseAddress + (offset - internalOffset)), .size = mapSize };
	}

	////////////////////////////////////////////////////////////////
	//
	//	unmap
	//
	////////////////////////////////////////////////////////////////

	void MemoryMappedFile::MemoryMappedFileDetail::unmap()
	{
		if (not isMapped())
		{
			return;
		}

		if (not detail::UnmapFileView(m_file.baseAddress, m_file.fileMapping, m_info.fullPath))
		{
			return;
		}

		m_file.baseAddress = nullptr;
		m_file.fileMapping = nullptr;
		m_file.mapLength = 0;
	}

	////////////////////////////////////////////////////////////////
	//
	//	flush
	//
	////////////////////////////////////////////////////////////////

	bool MemoryMappedFile::MemoryMappedFileDetail::flush() const
	{
		if (not m_info.isOpen)
		{
			return false;
		}

		if (isMapped() && (not ::FlushViewOfFile(m_file.baseAddress, m_file.mapLength)))
		{
			const DWORD error = ::GetLastError();
			LOG_FAIL(fmt::format("❌ MemoryMappedFile \"{}\": FlushViewOfFile failed (view size {}, Win32 error {})",
				m_info.fullPath, m_file.mapLength, error));
			return false;
		}

		if (not ::FlushFileBuffers(m_file.fileHandle))
		{
			const DWORD error = ::GetLastError();
			LOG_FAIL(fmt::format("❌ MemoryMappedFile \"{}\": FlushFileBuffers failed (Win32 error {})", m_info.fullPath, error));
			return false;
		}

		return true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	size
	//
	////////////////////////////////////////////////////////////////

	int64 MemoryMappedFile::MemoryMappedFileDetail::size() const
	{
		return m_info.fileSize;
	}

	////////////////////////////////////////////////////////////////
	//
	//	path
	//
	////////////////////////////////////////////////////////////////

	const FilePath& MemoryMappedFile::MemoryMappedFileDetail::path() const
	{
		return m_info.fullPath;
	}
}

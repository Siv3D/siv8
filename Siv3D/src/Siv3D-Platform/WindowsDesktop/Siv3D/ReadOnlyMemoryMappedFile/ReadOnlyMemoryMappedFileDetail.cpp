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

# include <Siv3D/FileSystem.hpp>
# include <Siv3D/FormatUtility.hpp>
# include <Siv3D/Resource.hpp>
# include <Siv3D/EngineLog.hpp>
# include <Siv3D/MemoryMappedFile/MemoryMapping.hpp>
# include <Siv3D/MemoryMappedFile/MemoryMappedFileDetail.hpp>
# include "ReadOnlyMemoryMappedFileDetail.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	ReadOnlyMemoryMappedFile::ReadOnlyMemoryMappedFileDetail::~ReadOnlyMemoryMappedFileDetail()
	{
		close();
	}

	////////////////////////////////////////////////////////////////
	//
	//	open
	//
	////////////////////////////////////////////////////////////////

	bool ReadOnlyMemoryMappedFile::ReadOnlyMemoryMappedFileDetail::open(FilePath path)
	{
		LOG_DEBUG(fmt::format("ReadOnlyMemoryMappedFile::ReadOnlyMemoryMappedFileDetail::open(\"{0}\")", path.toUTF8()));

		close();

		if (path.isEmpty())
		{
			return false;
		}

		if (FileSystem::IsResourcePath(path))
		{
			const HMODULE hModule = ::GetModuleHandleW(nullptr);

			if (not hModule)
			{
				const DWORD error = ::GetLastError();
				LOG_FAIL(fmt::format("❌ ReadOnlyMemoryMappedFile \"{}\": GetModuleHandleW failed (Win32 error {})", path, error));
				return false;
			}

			const std::wstring name = Platform::Windows::ToResourceName(path);
			const HRSRC hrs = ::FindResourceW(hModule, name.c_str(), L"FILE");

			if (not hrs)
			{
				const DWORD error = ::GetLastError();
				LOG_FAIL(fmt::format("❌ ReadOnlyMemoryMappedFile \"{}\": FindResourceW failed (Win32 error {})", path, error));
				return false;
			}

			const HGLOBAL pResource = ::LoadResource(hModule, hrs);

			if (not pResource)
			{
				const DWORD error = ::GetLastError();
				LOG_FAIL(fmt::format("❌ ReadOnlyMemoryMappedFile \"{}\": LoadResource failed (Win32 error {})", path, error));
				return false;
			}

			const auto pointer = static_cast<const Byte*>(::LockResource(pResource));
			if (pointer == nullptr)
			{
				LOG_FAIL(fmt::format("❌ ReadOnlyMemoryMappedFile \"{}\": LockResource returned null", path));
				return false;
			}

			// サイズが 0 のリソースと API の失敗を区別する
			::SetLastError(ERROR_SUCCESS);
			const DWORD size = ::SizeofResource(hModule, hrs);
			if (size == 0)
			{
				if (const DWORD error = ::GetLastError(); error != ERROR_SUCCESS)
				{
					LOG_FAIL(fmt::format("❌ ReadOnlyMemoryMappedFile \"{}\": SizeofResource failed (Win32 error {})", path, error));
					return false;
				}
			}

			m_resource =
			{
				.pointer	= pointer,
			};

			m_info =
			{
				.fullPath	= std::move(path),
				.fileSize	= size,
				.isOpen		= true,
			};

			LOG_INFO(fmt::format("📤 ReadOnlyMemoryMappedFile: Opened resource \"{0}\" size: {1}", m_info.fullPath, FormatDataSize(m_info.fileSize)));
		}
		else
		{
			int64 fileSize;
			const HANDLE fileHandle = detail::OpenFileForMapping(path, GENERIC_READ, OPEN_EXISTING, fileSize);
			if (fileHandle == INVALID_HANDLE_VALUE)
			{
				return false;
			}

			m_file =
			{
				.fileHandle		= fileHandle,
				.fileMapping	= nullptr,
				.baseAddress	= nullptr,
			};

			m_info =
			{
				.fullPath	= std::move(path),
				.fileSize	= fileSize,
				.isOpen		= true,
			};

			LOG_INFO(fmt::format("📤 ReadOnlyMemoryMappedFile: Opened file `{0}` size: {1}", m_info.fullPath, FormatDataSize(m_info.fileSize)));
		}

		return true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	close
	//
	////////////////////////////////////////////////////////////////

	void ReadOnlyMemoryMappedFile::ReadOnlyMemoryMappedFileDetail::close()
	{
		if (not m_info.isOpen)
		{
			return;
		}

		unmap();

		if (isResource())
		{
			m_resource = {};

			LOG_INFO(fmt::format("📥 ReadOnlyMemoryMappedFile: Resource `{0}` closed", m_info.fullPath));
		}
		else
		{
			detail::CloseMappedFile(m_file.fileHandle, m_file.baseAddress, m_file.fileMapping, m_info.fullPath);
			m_file = {};

			LOG_INFO(fmt::format("📥 ReadOnlyMemoryMappedFile: File `{0}` closed", m_info.fullPath));
		}

		m_info = {};
	}

	////////////////////////////////////////////////////////////////
	//
	//	isOpen
	//
	////////////////////////////////////////////////////////////////

	bool ReadOnlyMemoryMappedFile::ReadOnlyMemoryMappedFileDetail::isOpen() const
	{
		return m_info.isOpen;
	}

	////////////////////////////////////////////////////////////////
	//
	//	isMapped
	//
	////////////////////////////////////////////////////////////////

	bool ReadOnlyMemoryMappedFile::ReadOnlyMemoryMappedFileDetail::isMapped() const noexcept
	{
		return (m_file.fileMapping || m_resource.isMapped);
	}

	////////////////////////////////////////////////////////////////
	//
	//	map
	//
	////////////////////////////////////////////////////////////////

	MappedMemoryView ReadOnlyMemoryMappedFile::ReadOnlyMemoryMappedFileDetail::map(const size_t offset, const size_t requestSize)
	{
		if ((not m_info.isOpen) || isMapped())
		{
			return{};
		}

		// ファイルサイズよりも大きいオフセットが指定された場合は失敗
		if (static_cast<uint64>(m_info.fileSize) <= offset)
		{
			return{};
		}

		const size_t mapSize = Min(requestSize, (static_cast<size_t>(m_info.fileSize) - offset));

		if (mapSize == 0)
		{
			return{};
		}

		if (isResource())
		{
			m_resource.isMapped = true;
			return{ .data = (m_resource.pointer + offset), .size = mapSize };
		}
		else
		{
			const size_t granularity = detail::GetMappingGranularity();
			const size_t internalOffset = (offset / granularity * granularity);

			const HANDLE fileMapping = ::CreateFileMappingW(
				m_file.fileHandle, 0, PAGE_READONLY,
				static_cast<DWORD>(static_cast<uint64>(offset + mapSize) >> 32), static_cast<DWORD>(offset + mapSize), nullptr);

			if (fileMapping == nullptr)
			{
				const DWORD error = ::GetLastError();
				LOG_FAIL(fmt::format("❌ ReadOnlyMemoryMappedFile \"{}\": CreateFileMappingW failed (offset {}, request {}, size {}, file size {}, Win32 error {})",
					m_info.fullPath, offset, requestSize, mapSize, m_info.fileSize, error));
				return{};
			}

			m_file.baseAddress = static_cast<const Byte*>(::MapViewOfFile(
				fileMapping, FILE_MAP_READ, static_cast<DWORD>(static_cast<uint64>(internalOffset) >> 32),
				static_cast<DWORD>(internalOffset), (offset - internalOffset + mapSize)));

			if (m_file.baseAddress == nullptr)
			{
				const DWORD error = ::GetLastError();
				detail::CloseMappedHandle(fileMapping, m_info.fullPath, "mapping");
				LOG_FAIL(fmt::format("❌ ReadOnlyMemoryMappedFile \"{}\": MapViewOfFile failed (offset {}, request {}, size {}, file size {}, Win32 error {})",
					m_info.fullPath, offset, requestSize, mapSize, m_info.fileSize, error));
				return{};
			}

			m_file.fileMapping = fileMapping;

			return{ .data = (m_file.baseAddress + (offset - internalOffset)), .size = mapSize };
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	unmap
	//
	////////////////////////////////////////////////////////////////

	void ReadOnlyMemoryMappedFile::ReadOnlyMemoryMappedFileDetail::unmap()
	{
		m_resource.isMapped = false;

		// ファイルがマップされていなければ何もしない
		if (not m_file.fileMapping)
		{
			return;
		}

		if (not detail::UnmapFileView(m_file.baseAddress, m_file.fileMapping, m_info.fullPath))
		{
			return;
		}

		m_file.baseAddress = nullptr;
		m_file.fileMapping = nullptr;
	}

	////////////////////////////////////////////////////////////////
	//
	//	size
	//
	////////////////////////////////////////////////////////////////

	int64 ReadOnlyMemoryMappedFile::ReadOnlyMemoryMappedFileDetail::size() const
	{
		return m_info.fileSize;
	}

	////////////////////////////////////////////////////////////////
	//
	//	path
	//
	////////////////////////////////////////////////////////////////

	const FilePath& ReadOnlyMemoryMappedFile::ReadOnlyMemoryMappedFileDetail::path() const
	{
		return m_info.fullPath;
	}

	////////////////////////////////////////////////////////////////
	//
	//	(private function)
	//
	////////////////////////////////////////////////////////////////

	bool ReadOnlyMemoryMappedFile::ReadOnlyMemoryMappedFileDetail::isResource() const noexcept
	{
		return (m_resource.pointer != nullptr);
	}
}

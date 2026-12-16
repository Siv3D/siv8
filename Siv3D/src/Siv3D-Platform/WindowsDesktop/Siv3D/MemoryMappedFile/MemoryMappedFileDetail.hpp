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

# pragma once
# include <Siv3D/MemoryMappedFile.hpp>
# include <Siv3D/Windows/Windows.hpp>

namespace s3d
{
	namespace detail
	{
		[[nodiscard]]
		HANDLE OpenFileForMapping(const FilePath& path, DWORD access, DWORD mode, int64& fileSize);

		void CloseMappedHandle(HANDLE handle, const FilePath& path, const char* kind);

		[[nodiscard]]
		bool UnmapFileView(const void* baseAddress, HANDLE mapping, const FilePath& path);

		void CloseMappedFile(HANDLE file, const void* baseAddress, HANDLE mapping, const FilePath& path);
	}

	class MemoryMappedFile::MemoryMappedFileDetail
	{
	public:

		[[nodiscard]]
		MemoryMappedFileDetail() = default;

		~MemoryMappedFileDetail();

		bool open(FilePath path, ExistingFilePolicy ifExists, MissingFilePolicy ifNotFound);

		void close();

		[[nodiscard]]
		bool isOpen() const;

		[[nodiscard]]
		bool isMapped() const noexcept;

		[[nodiscard]]
		MutableMappedMemoryView map(size_t offset, size_t requestSize);

		void unmap();

		bool flush() const;

		[[nodiscard]]
		int64 size() const;

		[[nodiscard]]
		const FilePath& path() const;

	private:

		struct File
		{
			HANDLE fileHandle = INVALID_HANDLE_VALUE;

			HANDLE fileMapping = nullptr;

			Byte* baseAddress	= nullptr;

			size_t mapLength = 0;

		} m_file;

		struct Info
		{
			FilePath fullPath;

			int64 fileSize = 0;

			bool isOpen = false;

		} m_info;
	};
}

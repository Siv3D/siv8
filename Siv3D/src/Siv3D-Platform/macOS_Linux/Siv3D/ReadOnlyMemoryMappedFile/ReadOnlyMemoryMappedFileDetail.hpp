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
# include <Siv3D/ReadOnlyMemoryMappedFile.hpp>

namespace s3d
{
	class ReadOnlyMemoryMappedFile::ReadOnlyMemoryMappedFileDetail
	{
	public:

		[[nodiscard]]
		ReadOnlyMemoryMappedFileDetail() = default;

		~ReadOnlyMemoryMappedFileDetail();

		bool open(FilePath path);

		void close();

		[[nodiscard]]
		bool isOpen() const;

		[[nodiscard]]
		bool isMapped() const noexcept;

		[[nodiscard]]
		MappedMemoryView map(size_t offset, size_t requestSize);

		void unmap();

		[[nodiscard]]
		int64 size() const;

		[[nodiscard]]
		const FilePath& path() const;

	private:

		struct File
		{
			int fileHandle = -1;

			Byte* baseAddress = nullptr;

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

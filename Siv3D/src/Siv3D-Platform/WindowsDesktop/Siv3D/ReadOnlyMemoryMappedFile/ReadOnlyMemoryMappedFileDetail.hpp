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
# include <Siv3D/Windows/Windows.hpp>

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
			HANDLE fileHandle = INVALID_HANDLE_VALUE;

			HANDLE fileMapping = nullptr;

			const Byte* baseAddress	= nullptr;

		} m_file;

		struct Resource
		{
			const Byte* pointer = nullptr;

			bool isMapped = false;

		} m_resource;

		struct Info
		{
			FilePath fullPath;

			int64 fileSize = 0;

			bool isOpen = false;

		} m_info;

		[[nodiscard]]
		bool isResource() const noexcept;
	};
}

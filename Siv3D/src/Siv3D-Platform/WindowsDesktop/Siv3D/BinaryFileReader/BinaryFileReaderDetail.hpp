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
# include <Siv3D/Windows/Windows.hpp>
# include <Siv3D/BinaryFileReader.hpp>
# include <Siv3D/String.hpp>
# include <Siv3D/Byte.hpp>
# include <Siv3D/NonNull.hpp>

namespace s3d
{
	class BinaryFileReader::BinaryFileReaderDetail
	{
	public:

		[[nodiscard]]
		BinaryFileReaderDetail() = default;

		~BinaryFileReaderDetail();

		[[nodiscard]]
		bool open(FilePathView path);

		void close();

		[[nodiscard]]
		bool isOpen() const noexcept;

		[[nodiscard]]
		int64 size() const noexcept;

		int64 setPos(int64 pos);

		int64 skip(int64 offset);

		[[nodiscard]]
		int64 getPos() const;

		[[nodiscard]]
		int64 read(NonNull<void*> dst, int64 readSize);

		[[nodiscard]]
		int64 read(NonNull<void*> dst, int64 pos, int64 readSize);

		[[nodiscard]]
		bool readExact(NonNull<void*> dst, int64 pos, int64 readSize);

		[[nodiscard]]
		int64 lookahead(NonNull<void*> dst, int64 readSize);

		[[nodiscard]]
		int64 lookahead(NonNull<void*> dst, int64 pos, int64 readSize);

		[[nodiscard]]
		const FilePath& path() const noexcept;

	private:

		struct Resource
		{
			const Byte* pointer = nullptr;

			int64 readPos = 0;

			int64 read(NonNull<void*> dst, int64 pos, int64 readSize, int64 fileSize);

			int64 lookahead(NonNull<void*> dst, int64 pos, int64 readSize, int64 fileSize);

		} m_resource;

		struct File
		{
			static constexpr DWORD BufferSize = (16 * 1024);

			HANDLE handle = INVALID_HANDLE_VALUE;

			std::unique_ptr<Byte[]> buffer;

			int64 readPos = 0;

			int64 nativePos = 0;

			int64 bufferBegin = 0;

			DWORD bufferLength = 0;

			~File();

			void close();

			int64 setPos(int64 pos, const FilePath& fullPath);

			int64 read(NonNull<void*> dst, int64 readSize, int64 fileSize, const FilePath& fullPath);

			int64 lookahead(NonNull<void*> dst, int64 readSize, int64 fileSize, const FilePath& fullPath);

			int64 lookaheadAt(NonNull<void*> dst, int64 pos, int64 readSize, int64 fileSize, const FilePath& fullPath);

		private:

			bool seekNative(int64 pos, const FilePath& fullPath);

			bool readNative(void* dst, DWORD size, DWORD& actual);

			int64 readAt(NonNull<void*> dst, int64 pos, int64 readSize, int64 fileSize, const FilePath& fullPath);

		} m_file;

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

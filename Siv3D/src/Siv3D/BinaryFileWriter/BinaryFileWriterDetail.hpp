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
# include <Siv3D/BinaryFileWriter.hpp>
# include <Siv3D/Byte.hpp>
# include <Siv3D/NonNull.hpp>
# include <Siv3D/String.hpp>
# include <Siv3D/Utility.hpp>
# if SIV3D_PLATFORM(WINDOWS)
# include <Siv3D/Windows/Windows.hpp>
# else
# include <cstdio>
# endif

namespace s3d
{
	class BinaryFileWriter::BinaryFileWriterDetail
	{
	public:

		~BinaryFileWriterDetail();

		bool open(FilePathView path, FileWriteMode writeMode);

		bool close();

		[[nodiscard]]
		bool isOpen() const noexcept
		{
		# if SIV3D_PLATFORM(WINDOWS)
			return (m_file != INVALID_HANDLE_VALUE);
		# else
			return (m_file != nullptr);
		# endif
		}

		[[nodiscard]]
		bool hasError() const noexcept
		{
			return m_hasError;
		}

		bool flush();

		void clear();

		[[nodiscard]]
		int64 size() const noexcept
		{
			return Max(m_fileSize, getPos());
		}

		[[nodiscard]]
		int64 getPos() const noexcept
		{
			return (m_filePos + static_cast<int64>(m_buffered));
		}

		bool setPos(int64 pos);

		int64 write(NonNull<const void*> src, size_t size);

		[[nodiscard]]
		const FilePath& path() const noexcept
		{
			return m_fullPath;
		}

	private:

		static constexpr size_t BufferSize = 8192;

	# if SIV3D_PLATFORM(WINDOWS)
		HANDLE m_file = INVALID_HANDLE_VALUE;
	# else
		std::FILE* m_file = nullptr;
	# endif

		FilePath m_fullPath;

		// Native stream state excludes the pending bytes, which may overwrite existing data.
		int64 m_filePos = 0;

		int64 m_fileSize = 0;

		std::unique_ptr<Byte[]> m_buffer;

		size_t m_buffered = 0;

		bool m_hasError = false;

		bool flushBuffer();

		int64 writeThrough(const Byte* src, size_t size);

		bool openNative(FilePathView path, FileWriteMode writeMode);

		bool closeNative();

		bool seekNative(int64 pos);

		bool truncateNative();

		size_t writeNative(const Byte* src, size_t size);
	};
}

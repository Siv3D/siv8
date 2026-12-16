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
# include "Siv3DTest.hpp"
# include <string_view>

namespace s3d::Test
{
	class LimitedWriter final : public MemoryWriter
	{
	public:

		explicit LimitedWriter(const int64 limit) : m_limit{ limit } {}

		using MemoryWriter::write;

		int64 write(const void* src, const int64 bytes) override
		{
			const int64 accepted = Min(bytes, (m_limit - getPos()));
			shortWrites += (accepted < bytes);
			return MemoryWriter::write(src, accepted);
		}

		int32 shortWrites = 0;

	private:

		int64 m_limit;
	};

	// Preserve the advertised size even when the stream stops early.
	class ChunkedReader final : public MemoryViewReader
	{
	public:

		ChunkedReader(const Blob& blob, const int64 stop)
			: MemoryViewReader{ blob.data(), blob.size() }
			, m_stop{ stop } {}

		explicit ChunkedReader(const std::string_view bytes)
			: MemoryViewReader{ bytes.data(), bytes.size() }
			, m_stop{ static_cast<int64>(bytes.size()) } {}

		using MemoryViewReader::read;
		using MemoryViewReader::lookahead;

		int64 read(void* dst, const int64 bytes) override
		{
			return MemoryViewReader::read(dst, Min<int64>(3, bytes, (m_stop - getPos())));
		}

		int64 read(void* dst, const int64 pos, const int64 bytes) override
		{
			return MemoryViewReader::read(dst, pos, Min<int64>(3, bytes, (m_stop - pos)));
		}

		int64 lookahead(void* dst, const int64 bytes) const override
		{
			return lookahead(dst, getPos(), bytes);
		}

		int64 lookahead(void* dst, const int64 pos, const int64 bytes) const override
		{
			return MemoryViewReader::lookahead(dst, pos, Min<int64>(3, bytes, (m_stop - pos)));
		}

	private:

		int64 m_stop;
	};
}

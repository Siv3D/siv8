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
# include <Siv3D/IReader.hpp>
# include <utility>

namespace s3d::detail
{
	// 音声の先頭を 0 とする。情報取得時は先読みだけで進み、デコード時は Reader も進める。
	class AudioReaderCursor
	{
	public:

		explicit AudioReaderCursor(const IReader& reader)
			: m_reader{ reader }
			, m_base{ reader.getPos() }
		{
			const int64 end = reader.size();
			m_size = (((0 <= m_base) && (m_base <= end)) ? (end - m_base) : 0);
		}

		explicit AudioReaderCursor(IReader& reader)
			: AudioReaderCursor{ std::as_const(reader) }
		{
			m_source = std::addressof(reader);
		}

		[[nodiscard]]
		int64 size() const noexcept
		{
			return m_size;
		}

		[[nodiscard]]
		int64 pos() const noexcept
		{
			return m_pos;
		}

		[[nodiscard]]
		bool setPos(const int64 pos)
		{
			if ((pos < 0) || (m_size < pos))
			{
				return false;
			}

			if (m_source && (m_pos != pos) && (m_source->setPos(m_base + pos) != (m_base + pos)))
			{
				return false;
			}

			m_pos = pos;
			return true;
		}

		[[nodiscard]]
		bool readFully(void* dst, const int64 bytes)
		{
			if ((m_size - m_pos) < bytes)
			{
				return false;
			}

			const bool read = (m_source ? m_source->readFully(dst, bytes) : m_reader.lookaheadFully(dst, (m_base + m_pos), bytes));
			if (read)
			{
				m_pos += bytes;
			}

			return read;
		}

	private:

		const IReader& m_reader;
		IReader* m_source = nullptr;
		int64 m_base;
		int64 m_size;
		int64 m_pos = 0;
	};
}

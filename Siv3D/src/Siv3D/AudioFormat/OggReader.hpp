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
# include "AudioReaderCursor.hpp"
# include <Siv3D/Utility.hpp>
# include <ogg/ogg.h>
# include <climits>
# include <cstring>

namespace s3d::detail
{
	// 単一の論理ストリームを先頭から読み、欠落や破損があれば再同期せずに失敗する。
	class OggReader
	{
	public:

		explicit OggReader(AudioReaderCursor& cursor)
			: m_cursor{ cursor }
		{
			ogg_sync_init(&m_sync);
		}

		~OggReader()
		{
			ogg_stream_clear(&m_stream);
			ogg_sync_clear(&m_sync);
		}

		OggReader(const OggReader&) = delete;
		OggReader& operator =(const OggReader&) = delete;

		// 先頭ページに識別パケットが 1 セグメントだけ入る形式を扱う。
		static constexpr size_t IdentificationOffset = (27 + 1);

		// パケットの先頭を含むページ。ページ冒頭の継続部分は skip に含めない。
		struct PacketPosition
		{
			int64 offset;
			long page;
			int32 skip;
			bool continued;
		};

		[[nodiscard]]
		static bool IsIdentificationPage(const uint8* bytes, const uint8 packetSize) noexcept
		{
			return ((std::memcmp(bytes, "OggS", 4) == 0) && (bytes[4] == 0) && (bytes[5] == 2)
				&& (bytes[26] == 1) && (bytes[27] == packetSize));
		}

		[[nodiscard]]
		bool readIdentification(ogg_packet& packet, const uint8 packetSize)
		{
			const long size = static_cast<long>(IdentificationOffset + packetSize);
			ogg_page page{};
			if ((not fill(size)) || (ogg_sync_pageout(&m_sync, &page) != 1)
				|| (page.header_len != static_cast<long>(IdentificationOffset)) || (page.body_len != packetSize)
				|| (not IsIdentificationPage(page.header, packetSize)) || (ogg_page_granulepos(&page) != 0)
				|| (ogg_stream_init(&m_stream, ogg_page_serialno(&page)) != 0))
			{
				return false;
			}

			m_pageEnd = size;
			return ((ogg_stream_pagein(&m_stream, &page) == 0) && (ogg_stream_packetout(&m_stream, &packet) == 1));
		}

		[[nodiscard]]
		bool readPacket(ogg_packet& packet, const long maxBytes = LONG_MAX)
		{
			int32 result;
			while ((result = ogg_stream_packetout(&m_stream, &packet)) == 0)
			{
				// パケットが複数ページにまたがる場合も、組み立て中のサイズを制限する。
				if (ogg_stream_eos(&m_stream) || (maxBytes < (m_stream.body_fill - m_stream.body_returned)) || (not readPage()))
				{
					return false;
				}
			}

			++m_page.skip;
			return ((result == 1) && (packet.bytes <= maxBytes));
		}

		[[nodiscard]]
		bool atPageEnd() const noexcept
		{
			return (m_stream.lacing_returned == m_stream.lacing_fill);
		}

		[[nodiscard]]
		PacketPosition nextPacket() const noexcept
		{
			return (atPageEnd() ? PacketPosition{ m_pageEnd, m_stream.pageno, 0, false } : m_page);
		}

		// 検証済みの位置へ戻る。組み立て途中のパケットや先読み済みのバイト列は再利用しない。
		[[nodiscard]]
		bool seekPacket(const PacketPosition& pos)
		{
			if ((not m_cursor.setPos(pos.offset)) || (ogg_sync_reset(&m_sync) != 0)
				|| (ogg_stream_reset(&m_stream) != 0))
			{
				return false;
			}

			m_pageEnd = pos.offset;
			m_stream.pageno = pos.page;
			m_continued = pos.continued;
			if (not readPage())
			{
				return false;
			}

			// リセット後は前ページからの継続部分を libogg が読み飛ばす。
			for (int32 i = 0; i < pos.skip; ++i)
			{
				if (ogg_stream_packetout(&m_stream, nullptr) != 1)
				{
					return false;
				}
			}
			m_page.skip = pos.skip;
			return true;
		}

	private:

		AudioReaderCursor& m_cursor;
		ogg_sync_state m_sync{};
		ogg_stream_state m_stream{};
		PacketPosition m_page{};
		int64 m_pageEnd = 0;
		bool m_continued = false;

		[[nodiscard]]
		bool fill(const long bytes)
		{
			char* const buffer = ogg_sync_buffer(&m_sync, bytes);
			return (buffer && m_cursor.readFully(buffer, bytes) && (ogg_sync_wrote(&m_sync, bytes) == 0));
		}

		[[nodiscard]]
		bool readPage()
		{
			ogg_page page{};
			int32 result;
			while ((result = ogg_sync_pageout(&m_sync, &page)) == 0)
			{
				const auto bytes = static_cast<long>(Min<int64>(16 * 1024, (m_cursor.size() - m_cursor.pos())));
				if ((bytes == 0) || (not fill(bytes)))
				{
					return false;
				}
			}

			if ((result < 0) || ogg_page_bos(&page) || (static_cast<bool>(ogg_page_continued(&page)) != m_continued))
			{
				return false;
			}

			// 最後の区切り値が 255 のパケットは次のページに続く。EOS 後の連結ストリームも受け付けない。
			m_page = { m_pageEnd, ogg_page_pageno(&page), (m_continued ? -1 : 0), m_continued };
			m_continued = (page.header[page.header_len - 1] == 255);
			m_pageEnd += (page.header_len + page.body_len);
			const auto granule = ogg_page_granulepos(&page);
			if ((granule < 0) && ((granule != -1) || (ogg_page_packets(&page) != 0)))
			{
				return false;
			}

			if (ogg_page_eos(&page) && (m_continued || (granule < 0) || (m_pageEnd != m_cursor.size())))
			{
				return false;
			}

			return (ogg_stream_pagein(&m_stream, &page) == 0);
		}
	};
}

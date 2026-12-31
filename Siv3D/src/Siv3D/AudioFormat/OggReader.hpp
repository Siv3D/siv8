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
# include <Siv3D/Optional.hpp>
# include <Siv3D/Utility.hpp>
# include <ogg/ogg.h>
# include <climits>
# include <cstring>
# include <memory>
# include <string_view>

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

		// ヘッダーの直後から、最初にパケットが完結するページまで先読みする。
		[[nodiscard]]
		bool peekFirstPackets(auto inspect, const long maxBytes = LONG_MAX)
		{
			const auto first = nextPacket();
			int32 result;
			while ((result = ogg_stream_packetpeek(&m_stream, nullptr)) == 0)
			{
				if (ogg_stream_eos(&m_stream) || (maxBytes < (m_stream.body_fill - m_stream.body_returned)) || (not readPage()))
				{
					return false;
				}
			}
			if (result < 0)
			{
				return false;
			}

			// packetout は読み出し位置だけを進める。バッファを借りたコピーでは pagein / clear しない。
			auto packets = m_stream;
			ogg_packet packet{};
			while (ogg_stream_packetout(&packets, &packet) == 1)
			{
				if ((maxBytes < packet.bytes) || (not inspect(packet)))
				{
					return false;
				}
				if (0 <= packet.granulepos)
				{
					// 最初のパケットがページをまたぐ場合も、復元用の位置はその先頭ページを指す。
					return ((0 <= m_page.skip) || seekPacket(first));
				}
			}
			return false;
		}

		// 最初の音声ページより後の EOS を探す。先読み中のページと Reader の位置は維持する。
		[[nodiscard]]
		Optional<int64> endGranule()
		{
			constexpr int64 MaxPageSize = (27 + 255 + 255 * 255);
			const int64 size = Min(MaxPageSize, (m_cursor.size() - m_pageEnd));
			const int64 pos = m_cursor.pos();
			if (pos == m_cursor.size())
			{
				return findEndGranule((m_sync.data + m_sync.fill - size), size);
			}

			// 通常は末尾の 8 KiB に収まる。大きなページの場合だけ手前を追加で読む。
			auto bytes = std::make_unique_for_overwrite<uint8[]>(static_cast<size_t>(size));
			const int64 prefix = (size - Min<int64>(size, 8 * 1024));
			const int64 start = (m_cursor.size() - size);
			if ((not m_cursor.setPos(start + prefix)) || (not m_cursor.readFully((bytes.get() + prefix), (size - prefix))))
			{
				return none;
			}
			auto granule = findEndGranule((bytes.get() + prefix), (size - prefix));
			if ((not granule) && prefix)
			{
				if ((not m_cursor.setPos(start)) || (not m_cursor.readFully(bytes.get(), prefix)))
				{
					return none;
				}
				granule = findEndGranule(bytes.get(), size);
			}
			return (m_cursor.setPos(pos) ? granule : none);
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
		Optional<int64> findEndGranule(uint8* data, const int64 size) const noexcept
		{
			// パケット内に OggS が現れても、末尾に一致し CRC が正しいページだけを採用する。
			const std::string_view bytes{ reinterpret_cast<const char*>(data), static_cast<size_t>(size) };
			for (size_t pos = bytes.rfind("OggS"); pos != std::string_view::npos; pos = bytes.substr(0, pos).rfind("OggS"))
			{
				const int32 length = static_cast<int32>(bytes.size() - pos);
				ogg_sync_state sync{ .data = (data + pos), .storage = length, .fill = length };
				ogg_page page{};
				if ((ogg_sync_pageseek(&sync, &page) == length) && (ogg_page_version(&page) == 0)
					&& ogg_page_eos(&page) && (not ogg_page_bos(&page)) && (ogg_page_serialno(&page) == m_stream.serialno)
					&& (0 < ogg_page_packets(&page)) && (page.header[page.header_len - 1] != 255))
				{
					return ogg_page_granulepos(&page);
				}
			}
			return none;
		}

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

			// 前ページから続くパケットは通常の読み出しでは 1 件に数えるが、seekPacket() では libogg が読み飛ばす。
			// 最初の ++m_page.skip で 0 に戻し、復帰時に次のパケットまで飛ばさないようにする。
			m_page = { m_pageEnd, ogg_page_pageno(&page), (m_continued ? -1 : 0), m_continued };
			// 最後の区切り値が 255 のパケットは次のページに続く。
			m_continued = (page.header[page.header_len - 1] == 255);
			m_pageEnd += (page.header_len + page.body_len);
			const auto granule = ogg_page_granulepos(&page);
			if ((granule < 0) && ((granule != -1) || (ogg_page_packets(&page) != 0)))
			{
				return false;
			}

			// EOS 後の連結ストリームも受け付けない。
			if (ogg_page_eos(&page) && (m_continued || (granule < 0) || (m_pageEnd != m_cursor.size())))
			{
				return false;
			}

			return (ogg_stream_pagein(&m_stream, &page) == 0);
		}
	};
}

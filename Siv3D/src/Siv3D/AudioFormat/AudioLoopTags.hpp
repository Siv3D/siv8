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
# include <Siv3D/AudioLoopInfo.hpp>
# include <Siv3D/Char.hpp>
# include <Siv3D/Optional.hpp>
# include <algorithm>
# include <charconv>
# include <span>
# include <string_view>

namespace s3d::detail
{
	// Ogg のコメントパケットを組み立てる上限は OpusTags の読み取りと共通にする。
	inline constexpr long MaxOggCommentBytes = (120 * 1024 * 1024);

	// Vorbis コメントの区間を原音の [begin, end) に揃える。順序は問わず、重複は採用しない。
	class AudioLoopTags
	{
	public:

		[[nodiscard]]
		bool add(const std::string_view comment) noexcept
		{
			const auto separator = comment.find('=');
			const auto key = comment.substr(0, separator);
			const auto matches = [key](const std::string_view name)
			{
				return std::ranges::equal(key, name, CaseInsensitiveEquals);
			};

			Optional<uint64>* field = nullptr;
			if (matches("LOOPSTART"))
			{
				field = &m_start;
			}
			else if (matches("LOOPLENGTH"))
			{
				field = &m_length;
			}
			else if (matches("LOOPEND"))
			{
				field = &m_end;
			}
			else
			{
				return true;
			}

			if (*field || (separator == std::string_view::npos))
			{
				return false;
			}
			uint64 value;
			const char* const last = (comment.data() + comment.size());
			const auto result = std::from_chars((comment.data() + separator + 1), last, value);
			if ((result.ec != std::errc{}) || (result.ptr != last))
			{
				return false;
			}

			*field = value;
			return true;
		}

		[[nodiscard]]
		Optional<AudioLoopInfo> loop() const noexcept
		{
			if ((not m_start) || ((not m_end) && (not m_length)))
			{
				return none;
			}

			uint64 end = m_end.value_or(0);
			if (m_length)
			{
				if ((UINT64_MAX - *m_start) < *m_length)
				{
					return none;
				}
				end = (*m_start + *m_length);
				if (m_end && (*m_end != end))
				{
					return none;
				}
			}
			if (end <= *m_start)
			{
				return none;
			}
			return AudioLoopInfo{ *m_start, end };
		}

	private:

		Optional<uint64> m_start;
		Optional<uint64> m_length;
		Optional<uint64> m_end;
	};

	// ベンダー名と各コメントは長さ付きのバイト列。残りの扱いはコンテナごとに異なる。
	// 通常の Opus 復号では長さのみを検査し、ループタグを解釈しない。
	[[nodiscard]]
	inline bool ReadVorbisComments(std::span<const uint8>& bytes, AudioLoopTags* const tags)
	{
		const auto readSize = [&](uint32& size)
		{
			if (bytes.size() < 4)
			{
				return false;
			}
			size = (uint32{ bytes[0] } | (uint32{ bytes[1] } << 8) | (uint32{ bytes[2] } << 16) | (uint32{ bytes[3] } << 24));
			bytes = bytes.subspan(4);
			return true;
		};

		uint32 length, count;
		if ((not readSize(length)) || (bytes.size() < length))
		{
			return false;
		}
		bytes = bytes.subspan(length);
		if ((not readSize(count)) || ((bytes.size() / 4) < count))
		{
			return false;
		}
		for (uint32 i = 0; i < count; ++i)
		{
			if ((not readSize(length)) || (bytes.size() < length))
			{
				return false;
			}
			if (tags && (not tags->add({ reinterpret_cast<const char*>(bytes.data()), length })))
			{
				return false;
			}
			bytes = bytes.subspan(length);
		}
		return true;
	}
}

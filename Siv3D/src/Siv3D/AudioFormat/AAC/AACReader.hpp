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
# include <Siv3D/AudioInfo.hpp>
# include "../AudioReaderCursor.hpp"

namespace s3d
{
	class Wave;

	namespace detail
	{
		// 初期確保は最大 8M フレーム。終端を確認する最後の読み込み 1 回分も含める。
		inline constexpr uint32 AACReadBlock = 4096;

		[[nodiscard]]
		inline constexpr size_t AACReserveSize(const uint64 frames) noexcept
		{
			constexpr size_t MaxFrames = (8 * 1024 * 1024);
			return (static_cast<size_t>((frames < MaxFrames) ? frames : MaxFrames) + AACReadBlock);
		}

		// bytes は先頭の 7 バイト (ADTS) または 8 バイト (ftyp)。available は入力の残りバイト数。
		[[nodiscard]]
		bool IsADTS(const uint8* bytes, int64 available) noexcept;

		[[nodiscard]]
		bool IsM4ACandidate(const uint8* bytes, int64 available) noexcept;

		// OS のデコーダには ID3 タグを除いた先頭を位置 0 として公開する。
		class AACInput
		{
		public:

			AACInput(AudioReaderCursor& cursor, const int64 offset, const bool adts) noexcept
				: m_cursor{ cursor }
				, m_offset{ offset }
				, m_adts{ adts } {}

			[[nodiscard]]
			int64 size() const noexcept
			{
				return (m_cursor.size() - m_offset);
			}

			[[nodiscard]]
			bool isADTS() const noexcept
			{
				return m_adts;
			}

			[[nodiscard]]
			bool readAt(int64 pos, void* dst, int64 bytes) noexcept;

			[[nodiscard]]
			bool failed() const noexcept
			{
				return m_failed;
			}

		private:

			AudioReaderCursor& m_cursor;
			int64 m_offset;
			bool m_adts;
			bool m_failed = false;
		};

		// dst が nullptr の場合は音声情報だけを取得する。
		[[nodiscard]]
		Optional<AudioInfo> ReadNativeAAC(AACInput& input, Wave* dst);
	}
}

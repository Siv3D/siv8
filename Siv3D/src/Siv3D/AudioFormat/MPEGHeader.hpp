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
# include <Siv3D/Optional.hpp>
# include <Siv3D/Types.hpp>

namespace s3d::detail
{
	// 先頭 10 バイトから、ヘッダ・フッタを含むタグの長さを求める。タグがなければ 0、不正なら none。
	[[nodiscard]]
	inline constexpr Optional<int64> ID3v2Size(const uint8* bytes) noexcept
	{
		if ((bytes[0] != 'I') || (bytes[1] != 'D') || (bytes[2] != '3'))
		{
			return 0;
		}

		// ID3v2.2 / v2.3 / v2.4 の未使用フラグと、タグサイズ各バイトの最上位ビットを検査する。
		const uint8 version = bytes[3];
		const uint8 flags = bytes[5];
		const uint8 reserved = ((version == 2) ? 0x3F : ((version == 3) ? 0x1F : 0x0F));
		if ((version < 2) || (4 < version) || (bytes[4] == 0xFF) || (flags & reserved)
			|| ((bytes[6] | bytes[7] | bytes[8] | bytes[9]) & 0x80))
		{
			return none;
		}

		const int64 size = ((bytes[6] << 21) | (bytes[7] << 14) | (bytes[8] << 7) | bytes[9]);
		const bool hasFooter = ((version == 4) && (flags & 0x10));
		return (10 + size + (hasFooter ? 10 : 0));
	}

	// MPEG-1 / 2 / 2.5 Layer III。予約済みの値と自由形式のビットレートは除く。
	[[nodiscard]]
	inline constexpr bool IsMP3Frame(const uint8* p) noexcept
	{
		const uint8 version = ((p[1] >> 3) & 0x03);
		const uint8 layer = ((p[1] >> 1) & 0x03);
		const uint8 bitrate = (p[2] >> 4);
		const uint8 rate = ((p[2] >> 2) & 0x03);
		const uint8 emphasis = (p[3] & 0x03);
		return ((p[0] == 0xFF) && ((p[1] & 0xE0) == 0xE0)
			&& (version != 1) && (layer == 1) && (bitrate != 0) && (bitrate != 15)
			&& (rate != 3) && (emphasis != 2));
	}
}

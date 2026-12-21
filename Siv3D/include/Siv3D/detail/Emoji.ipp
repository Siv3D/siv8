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

namespace s3d
{
	namespace detail
	{
		[[nodiscard]]
		constexpr bool IsEmojiKeycapBase(const char32 ch) noexcept
		{
			return ((ch == U'#') || (ch == U'*') || InRange(ch, U'0', U'9'));
		}

		[[nodiscard]]
		constexpr bool IsEmojiLiteralBase(const char32 ch) noexcept
		{
			// 単体の絵文字は記号の範囲を広めに許可し、フォントの収録表を持たない。
			return (InRange<char32>(ch, 0x1F000, 0x1FAFF)
				|| InRange<char32>(ch, 0x2122, 0x27BF)
				|| InRange<char32>(ch, 0x2934, 0x2935)
				|| InRange<char32>(ch, 0x2B00, 0x2BFF)
				|| (ch == 0x3030) || (ch == 0x303D) || (ch == 0x3297) || (ch == 0x3299)
				|| (ch == 0x203C) || (ch == 0x2049) || (ch == 0x20E3)
				|| (ch == 0x00A9) || (ch == 0x00AE) || IsEmojiKeycapBase(ch)
				// Noto Emoji の旧来の国旗とキーキャップの私用領域
				|| InRange<char32>(ch, 0xFE4E5, 0xFE4EE)
				|| InRange<char32>(ch, 0xFE82C, 0xFE837));
		}

		[[nodiscard]]
		constexpr bool IsValidEmojiLiteral(const StringView s) noexcept
		{
			const size_t length = s.size();

			// 国旗は 2 個の地域指示記号で表す。
			if ((length == 2) && InRange<char32>(s[0], 0x1F1E6, 0x1F1FF)
				&& InRange<char32>(s[1], 0x1F1E6, 0x1F1FF))
			{
				return true;
			}

			// 地域の旗は黒旗にタグ列と終端タグが続く。
			if ((3 <= length) && (s[0] == 0x1F3F4) && (s.back() == 0xE007F))
			{
				for (size_t i = 1; i < (length - 1); ++i)
				{
					if (not InRange<char32>(s[i], 0xE0020, 0xE007E))
					{
						return false;
					}
				}

				return true;
			}

			// 各要素に VS16 と肌色またはキーキャップが続き、要素同士は ZWJ でつながる。
			size_t i = 0;
			while (i < length)
			{
				const char32 base = s[i++];
				if (not IsEmojiLiteralBase(base))
				{
					return false;
				}

				if ((i < length) && (s[i] == 0xFE0F))
				{
					++i;
				}

				if ((i < length) && (InRange<char32>(s[i], 0x1F3FB, 0x1F3FF)
					|| ((s[i] == 0x20E3) && IsEmojiKeycapBase(base))))
				{
					++i;
				}

				if (i == length)
				{
					return true;
				}

				if (s[i++] != 0x200D)
				{
					return false;
				}
			}

			return false;
		}
	}

	inline namespace Literals
	{
		inline namespace EmojiLiterals
		{
			////////////////////////////////////////////////////////////////
			//
			//	_emoji
			//
			////////////////////////////////////////////////////////////////

			template <detail::EmojiLiteral S>
			Emoji operator ""_emoji()
			{
				constexpr StringView emoji = S.view();
				static_assert(detail::IsValidEmojiLiteral(emoji),
					"_emoji requires a single emoji without surrounding whitespace");

				return Emoji{ emoji };
			}
		}
	}
}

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
	// 原音のフレームで [begin, end) を指定する。初回は先頭から、最後は末尾まで再生する。
	struct AudioLoop
	{
		uint64 begin = 0;
		Optional<uint64> end = none; // 省略時は音源の末尾
		Optional<uint64> repeats = none; // 初回の後に戻る回数。省略時は無限

		[[nodiscard]]
		bool isValid(const Optional<uint64> length) const noexcept
		{
			if (end)
			{
				return ((begin < *end) && ((not length) || (*end <= *length)));
			}

			// 空音源の全体ループは巻き戻さず終了する。
			return ((begin == 0) || (not length) || (begin < *length));
		}
	};
}

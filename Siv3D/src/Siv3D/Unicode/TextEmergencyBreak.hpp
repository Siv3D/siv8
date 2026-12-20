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
# include <Siv3D/TextBoundary.hpp>

namespace s3d::Unicode
{
	// 長い単語が 1 行に収まらないときだけ、単語内の折り返しを許可する。
	// pos は 0 < pos < text.size() を満たす書記素境界で、通常の判定が Prohibited の位置。
	[[nodiscard]]
	bool CanBreakWord(StringView text, size_t pos, LineBreakMode mode) noexcept;
}

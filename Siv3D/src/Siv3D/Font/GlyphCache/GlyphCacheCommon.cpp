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

# include "GlyphCacheCommon.hpp"
# include <cmath>

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	GetTabAdvance
	//
	////////////////////////////////////////////////////////////////

	double GetTabAdvance(const double tabWidth, const double offset)
	{
		if (tabWidth == 0.0)
		{
			return 0.0;
		}

		// 空白の累積や直前のタブ位置を割り戻したときの丸め誤差を、タブ間隔を単位に吸収する。
		// 例えば 3 区間進んだ位置が 2.9999999999999996 になっても 4 区間目まで進める。
		const double nextIndex = (std::floor((offset / tabWidth) + 1e-10) + 1.0);
		const double nextStop = (nextIndex * tabWidth);
		return (nextStop - offset);
	}
}

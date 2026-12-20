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

# include "../FontData.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	GetTabAdvance
	//
	////////////////////////////////////////////////////////////////

	double GetTabAdvance(const double spaceWidth, const double scale, const double xBegin, const double currentX, const int32 tabSize)
	{
		// タブの基本幅（ピクセル）
		const double baseTabWidth = (spaceWidth * tabSize * scale);
		if (baseTabWidth == 0.0)
		{
			return 0.0;
		}

		// 現在何番目のタブ位置か
		const int32 currentIndentLevel = static_cast<int32>((currentX - xBegin) / baseTabWidth);

		// 次のタブ位置は何番目か
		const int32 nextIndentLevel = (currentIndentLevel + 1);

		// 次のタブ位置の X 座標
		const double nextX = (xBegin + (nextIndentLevel * baseTabWidth));

		// 次のタブ位置までの距離を返す
		return (nextX - currentX);
	}

	////////////////////////////////////////////////////////////////
	//
	//	ConsumeControlCharacterHorizontal
	//
	////////////////////////////////////////////////////////////////

	void ConsumeControlCharacterHorizontal(const char32 ch, Vec2& penPos, double& advance, int32& lineCount, const Vec2& basePos, const double scale, const double lineHeightScale, const FontFaceInfo& info)
	{
		if (ch == U'\t')
		{
			if (info.tabSize == 0)
			{
				return;
			}

			// 字形画像の右端ではなく、次のグリフの起点からタブ位置を求める
			penPos.x += advance;
			penPos.x += GetTabAdvance(info.spaceXAdvance, scale, basePos.x, penPos.x, info.tabSize);
		}
		else if (ch == U'\n')
		{
			penPos.x = basePos.x;
			penPos.y += (info.height() * scale * lineHeightScale);
			++lineCount;
		}

		advance = 0.0;
	}

	////////////////////////////////////////////////////////////////
	//
	//	ConsumeControlCharacterVertical
	//
	////////////////////////////////////////////////////////////////

	void ConsumeControlCharacterVertical(const char32 ch, Vec2& penPos, double& advance, int32& lineCount, const Vec2& basePos, const double scale, const double lineHeightScale, const FontFaceInfo& info)
	{
		if (ch == U'\t')
		{
			if (info.tabSize == 0)
			{
				return;
			}

			penPos.y += advance;
			penPos.y += GetTabAdvance(info.spaceYAdvance, scale, basePos.y, penPos.y, info.tabSize);
		}
		else if (ch == U'\n')
		{
			penPos.y = basePos.y;
			penPos.x -= (info.height() * scale * lineHeightScale);
			++lineCount;
		}

		advance = 0.0;
	}
}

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
# include <Siv3D/Common.hpp>
# include <Siv3D/PointsAndVectors.hpp>
# include <Siv3D/GlyphIndex.hpp>
# include <Siv3D/ReadingDirection.hpp>

namespace s3d
{
	struct FontFaceInfo;

	[[nodiscard]]
	double GetTabAdvance(double spaceWidth, double scale, double xBegin, double currentX, int32 tabSize);

	void ConsumeControlCharacterHorizontal(char32 ch, Vec2& penPos, double& advance, int32& lineCount, const Vec2& basePos, double scale, double lineHeightScale, const FontFaceInfo& info);

	void ConsumeControlCharacterVertical(char32 ch, Vec2& penPos, double& advance, int32& lineCount, const Vec2& basePos, double scale, double lineHeightScale, const FontFaceInfo& info);
}

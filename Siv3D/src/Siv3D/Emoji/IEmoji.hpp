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
# include <Siv3D/Image.hpp>
# include <Siv3D/GlyphIndex.hpp>

namespace s3d
{
	class SIV3D_NOVTABLE ISiv3DEmoji
	{
	public:

		[[nodiscard]]
		static ISiv3DEmoji* Create();

		virtual ~ISiv3DEmoji() = default;

		virtual void init() = 0;

		virtual bool hasGlyph(StringView emoji) const = 0;

		virtual GlyphIndex getGlyphIndex(StringView emoji) const = 0;

		virtual Image render(GlyphIndex glyphIndex, int32 size) = 0;

		virtual Image renderSilhouette(GlyphIndex glyphIndex, int32 size) = 0;

		virtual Array<Image> renderBatch(std::span<const StringView> emojis, int32 size, bool silhouette) = 0;
	};
}

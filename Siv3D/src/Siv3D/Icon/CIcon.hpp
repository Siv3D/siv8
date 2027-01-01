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
# include "IIcon.hpp"
# include <Siv3D/Optional.hpp>
# include <Siv3D/ReadOnlyMemoryMappedFile.hpp>
# include <Siv3D/Font/FontUtility.hpp>

namespace s3d
{
	class CIcon final : public ISiv3DIcon
	{
	public:

		~CIcon() override;

		void init() override;

		[[nodiscard]]
		bool hasGlyph(char32 icon) const override;

		[[nodiscard]]
		GlyphIndex getGlyphIndex(char32 icon) const override;

		[[nodiscard]]
		Image render(GlyphIndex glyphIndex, int32 size) override;

		[[nodiscard]]
		Image renderMSDF(GlyphIndex glyphIndex, int32 size, int32 bufferSize) override;

	private:

		ReadOnlyMemoryMappedFile m_file;

		FT_Face m_face = nullptr;

		Optional<int32> m_pixelSize;

		FontFaceInfo m_faceInfo{};

		[[nodiscard]]
		bool setPixelSize(int32 size);
	};
}

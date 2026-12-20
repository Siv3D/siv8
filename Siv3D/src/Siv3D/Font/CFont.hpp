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
# include <mutex>
# include "IFont.hpp"
# include <Siv3D/HashMap.hpp>
# include <Siv3D/Font.hpp>
# include <Siv3D/AssetHandleManager/AssetHandleManager.hpp>
# include "FontData.hpp"
# include "FontShader.hpp"

namespace s3d
{
	class GlyphCacheManager;

	class CFont final : public ISiv3DFont
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		CFont();

		////////////////////////////////////////////////////////////////
		//
		//	(destructor)
		//
		////////////////////////////////////////////////////////////////

		~CFont();

		////////////////////////////////////////////////////////////////
		//
		//	init
		//
		////////////////////////////////////////////////////////////////

		void init() override;

		////////////////////////////////////////////////////////////////
		//
		//	getFontFaces
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		Array<FontFaceProperties> getFontFaces(FilePathView path) override;

		////////////////////////////////////////////////////////////////
		//
		//	create
		//
		////////////////////////////////////////////////////////////////
		
		[[nodiscard]]
		Font::IDType create(FontMethod fontMethod, int32 baseSize, Typeface typeface, const FontOptions& options) override;

		[[nodiscard]]
		Font::IDType create(FontMethod fontMethod, int32 baseSize, FilePathView path, const FontOptions& options) override;

		[[nodiscard]]
		Font::IDType create(FontMethod fontMethod, int32 baseSize, std::unique_ptr<IReader> reader, const FontOptions& options) override;

		////////////////////////////////////////////////////////////////
		//
		//	release
		//
		////////////////////////////////////////////////////////////////

		void release(Font::IDType handleID) override;

		////////////////////////////////////////////////////////////////
		//
		//	addFallback
		//
		////////////////////////////////////////////////////////////////

		void addFallback(Font::IDType handleID, const Font& font) override;

		[[nodiscard]]
		const Font& getFallbackFont(Font::IDType handleID, uint32 fontIndex) override;

		////////////////////////////////////////////////////////////////
		//
		//	getInfo
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		const FontFaceInfo& getInfo(Font::IDType handleID) override;

		////////////////////////////////////////////////////////////////
		//
		//	setTabSize
		//
		////////////////////////////////////////////////////////////////

		void setTabSize(Font::IDType handleID, int32 tabSize) override;

		////////////////////////////////////////////////////////////////
		//
		//	setBufferThickness
		//
		////////////////////////////////////////////////////////////////

		void setBufferThickness(Font::IDType handleID, int32 thickness) override;

		////////////////////////////////////////////////////////////////
		//
		//	getBufferThickness
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		int32 getBufferThickness(Font::IDType handleID) override;

		////////////////////////////////////////////////////////////////
		//
		//	getGlyphIndex
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		GlyphIndex getGlyphIndex(Font::IDType handleID, char32 codePoint, ReadingDirection readingDirection) override;

		////////////////////////////////////////////////////////////////
		//
		//	getGlyphIndex
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		GlyphIndex getGlyphIndex(Font::IDType handleID, StringView ch, ReadingDirection readingDirection) override;

		////////////////////////////////////////////////////////////////
		//
		//	getGlyphNameByGlyphIndex
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		String getGlyphNameByGlyphIndex(Font::IDType handleID, GlyphIndex glyphIndex) override;

		////////////////////////////////////////////////////////////////
		//
		//	getXAdvanceByGlyphIndex
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		double getXAdvanceByGlyphIndex(Font::IDType handleID, GlyphIndex glyphIndex) override;

		////////////////////////////////////////////////////////////////
		//
		//	getYAdvanceByGlyphIndex
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		double getYAdvanceByGlyphIndex(Font::IDType handleID, GlyphIndex glyphIndex) override;

		////////////////////////////////////////////////////////////////
		//
		//	getYAdvance
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		double getYAdvance(Font::IDType handleID, StringView ch) override;

		////////////////////////////////////////////////////////////////
		//
		//	getResolvedGlyphs
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		Array<ResolvedGlyph> getResolvedGlyphs(Font::IDType handleID, StringView s, ReadingDirection readingDirection, EnableFontFallback enableFontFallback, EnableLigatures enableLigatures) override;

		[[nodiscard]]
		bool layoutTextLine(TextLine& line, const Font& font, std::span<const TextSpan> spans, const TextLineOptions& options, bool multiline) override;

		[[nodiscard]]
		bool getLigatureCarets(Font::IDType handleID, GlyphIndex glyphIndex, double size, std::span<double> positions) override;

		bool drawTextLines(std::span<const TextLineRun> runs, std::span<const TextLineGlyph> glyphs,
			std::span<const TextLayoutLine> lines, Vec2 pos, const ColorF& color) override;

		////////////////////////////////////////////////////////////////
		//
		//	generateOutlineGlyphByGlyphIndex
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		OutlineGlyph generateOutlineGlyphByGlyphIndex(Font::IDType handleID, GlyphIndex glyphIndex, CloseRing closeRing, ReadingDirection readingDirection) override;

		////////////////////////////////////////////////////////////////
		//
		//	generateOutlineGlyphs
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		Array<OutlineGlyph> generateOutlineGlyphs(Font::IDType handleID, StringView s, CloseRing closeRing, EnableLigatures enableLigatures, ReadingDirection readingDirection) override;

		////////////////////////////////////////////////////////////////
		//
		//	generatePolygonGlyphByGlyphIndex
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		PolygonGlyph generatePolygonGlyphByGlyphIndex(Font::IDType handleID, GlyphIndex glyphIndex, ReadingDirection readingDirection) override;

		////////////////////////////////////////////////////////////////
		//
		//	generatePolygonGlyphs
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		Array<PolygonGlyph> generatePolygonGlyphs(Font::IDType handleID, StringView s, EnableLigatures enableLigatures, ReadingDirection readingDirection) override;

		////////////////////////////////////////////////////////////////
		//
		//	generateBitmapGlyphByGlyphIndex
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		BitmapGlyph generateBitmapGlyphByGlyphIndex(Font::IDType handleID, GlyphIndex glyphIndex, ReadingDirection readingDirection) override;

		////////////////////////////////////////////////////////////////
		//
		//	generateMSDFGlyphByGlyphIndex
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		MSDFGlyph generateMSDFGlyphByGlyphIndex(Font::IDType handleID, GlyphIndex glyphIndex, ReadingDirection readingDirection) override;

		////////////////////////////////////////////////////////////////
		//
		//	preload
		//
		////////////////////////////////////////////////////////////////

		bool preload(Font::IDType handleID, const Array<ResolvedGlyph>& resolvedGlyphs, ReadingDirection readingDirection) override;

		////////////////////////////////////////////////////////////////
		//
		//	getTexture
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		const Texture& getTexture(Font::IDType handleID) override;

		////////////////////////////////////////////////////////////////
		//
		//	getGlyphByGlyphIndex
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		Glyph getGlyphByGlyphIndex(Font::IDType handleID, GlyphIndex glyphIndex, ReadingDirection readingDirection) override;

		////////////////////////////////////////////////////////////////
		//
		//	getGlyphs
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		Array<Glyph> getGlyphs(Font::IDType handleID, StringView s, const Array<ResolvedGlyph>& resolvedGlyphs, ReadingDirection readingDirection) override;

		////////////////////////////////////////////////////////////////
		//
		//	getXAdvances
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		Array<double> getXAdvances(Font::IDType handleID, StringView s, const Array<ResolvedGlyph>& resolvedGlyphs, double fontSize) override;

		////////////////////////////////////////////////////////////////
		//
		//	xAdvanceFallback
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		double xAdvanceFallback(Font::IDType handleID, const ResolvedGlyph& resolvedGlyph, double fontSize) override;

		////////////////////////////////////////////////////////////////
		//
		//	region
		//
		////////////////////////////////////////////////////////////////

		RectF region(Font::IDType handleID, StringView s, const Array<ResolvedGlyph>& resolvedGlyphs, const Vec2& pos, double fontSize, const TextStyle& textStyle, ReadingDirection readingDirection) override;

		////////////////////////////////////////////////////////////////
		//
		//	draw
		//
		////////////////////////////////////////////////////////////////

		RectF draw(Font::IDType handleID, StringView s, const Array<ResolvedGlyph>& resolvedGlyphs, const Vec2& pos, double fontSize, const TextStyle& textStyle, const ITextEffect& textEffect, ReadingDirection readingDirection) override;

		////////////////////////////////////////////////////////////////
		//
		//	region
		//
		////////////////////////////////////////////////////////////////

		RectF regionBase(Font::IDType handleID, StringView s, const Array<ResolvedGlyph>& resolvedGlyphs, const Vec2& pos, double fontSize, const TextStyle& textStyle, ReadingDirection readingDirection) override;

		////////////////////////////////////////////////////////////////
		//
		//	drawBase
		//
		////////////////////////////////////////////////////////////////

		RectF drawBase(Font::IDType handleID, StringView s, const Array<ResolvedGlyph>& resolvedGlyphs, const Vec2& pos, double fontSize, const TextStyle& textStyle, const ITextEffect& textEffect, ReadingDirection readingDirection) override;

		////////////////////////////////////////////////////////////////
		//
		//	regionBaseFallback
		//
		////////////////////////////////////////////////////////////////

		std::pair<double, double> regionBaseFallback(Font::IDType handleID, const ResolvedGlyph& resolvedGlyph, const Vec2& pos, double fontSize, const TextStyle& textStyle, ReadingDirection readingDirection) override;

		////////////////////////////////////////////////////////////////
		//
		//	drawBaseFallback
		//
		////////////////////////////////////////////////////////////////

		std::pair<double, double> drawBaseFallback(Font::IDType handleID, const ResolvedGlyph& resolvedGlyph, const Vec2& pos, double fontSize, const TextStyle& textStyle, const ITextEffect& textEffect, int32 index, int32 totalGlyphCount, ReadingDirection readingDirection, int32 mainMSDFBaseSize) override;

		////////////////////////////////////////////////////////////////
		//
		//	fitsRect
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		TextLayoutResult fitsRect(Font::IDType handleID, StringView s, const Array<ResolvedGlyph>& resolvedGlyphs, const RectF& rect, double fontSize, const TextStyle& textStyle, ReadingDirection readingDirection) override;

		////////////////////////////////////////////////////////////////
		//
		//	drawRect
		//
		////////////////////////////////////////////////////////////////

		TextLayoutResult drawRect(Font::IDType handleID, StringView s, const Array<ResolvedGlyph>& resolvedGlyphs, const RectF& rect, double fontSize, const TextStyle& textStyle, const ITextEffect& textEffect, ReadingDirection readingDirection) override;

		////////////////////////////////////////////////////////////////
		//
		//	getFontShader
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		const PixelShader& getFontShader(FontMethod method, TextStyle::Type type) const override;

		////////////////////////////////////////////////////////////////
		//
		//	newFace
		//
		////////////////////////////////////////////////////////////////

		bool newFace(FilePathView path, uint32 faceIndex, FT_Face& face) override;

		bool newFace(const void* data, size_t size_bytes, uint32 faceIndex, FT_Face& face) override;

		////////////////////////////////////////////////////////////////
		//
		//	done_MM_Var
		//
		////////////////////////////////////////////////////////////////

		void done_MM_Var(FT_MM_Var_* amaster) override;

	private:

		////////////////////////////////////////////////////////////////
		//
		std::mutex m_freeTypeMutex;

		FT_Library m_freeType = nullptr;
		//
		////////////////////////////////////////////////////////////////

		AssetHandleManager<Font::IDType, FontData> m_fonts{ "Font" };

		HashMap<Font::IDType, Array<Font>> m_fallbackFonts;

		std::unique_ptr<FontShader> m_shader;

		struct RunFont
		{
			const FontFaceInfo* info;
			GlyphCacheManager* atlas;
		};

		// 1 行の描画中だけ有効な参照。色や書体の切り替えが多い行でも作業領域を再利用する。
		Array<RunFont> m_runFonts;
	};
}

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
# include <Siv3D/Font.hpp>
# include <Siv3D/AssetHandleManager/AssetHandleManager.hpp>
# include "FontData.hpp"
# include "FontShader.hpp"

namespace s3d
{
	class GlyphCacheManager;

	// 装飾のある区間だけを行・列の進行方向に並べる。文字の前後で同じ位置を使う。
	struct TextDecorationLine
	{
		double begin, end, center, half;
		Float4 fill;
		bool joined;
		bool rounded = false;
		double inner = 0, outer = 0;
		Float4 outline{ 0, 0, 0, 0 };
		Float4 shadow{ 0, 0, 0, 0 };
		Vec2 offset{ 0, 0 };
		double blur = 0;
	};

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

		[[nodiscard]]
		bool addFallback(Font::IDType handleID, const Font& font) override;

		[[nodiscard]]
		const Font& getFallbackFont(Font::IDType handleID, uint32 fontIndex) override;

		[[nodiscard]]
		Font getGlyphFont(Font::IDType handleID, uint32 fontIndex) override;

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
		Array<ResolvedGlyph> getResolvedGlyphs(const Font& font, StringView s, GlyphOptions options, EnableFontFallback enableFontFallback) override;

		[[nodiscard]]
		bool layoutTextLine(TextLine& line, const Font& font, std::span<const TextSpan> spans, const TextLineOptions& options,
			bool multiline, Array<Vec2>* runExtents = nullptr) override;

		[[nodiscard]]
		bool getLigatureCarets(Font::IDType handleID, GlyphIndex glyphIndex, double size, ReadingDirection direction,
			std::span<double> positions) override;

		[[nodiscard]]
		bool prepareTextRuns(std::span<const TextLineRun> runs, std::span<const TextLineGlyph> glyphs) override;

		bool drawTextLines(std::span<const TextLineRun> runs, std::span<const TextLineGlyph> glyphs,
			std::span<const TextLayoutLine> lines, Vec2 pos, const ColorF& color, const TextLineDrawOptions& options) override;

		[[nodiscard]]
		bool drawStyledText(const TextLayout& layout, Vec2 pos, const TextStyle& style, const ITextEffect& effect) override;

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
		Array<OutlineGlyph> generateOutlineGlyphs(const Font& font, StringView s, CloseRing closeRing, GlyphOptions options) override;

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
		Array<PolygonGlyph> generatePolygonGlyphs(const Font& font, StringView s, GlyphOptions options) override;

		////////////////////////////////////////////////////////////////
		//
		//	generateMeshGlyphs
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		Array<MeshGlyph> generateMeshGlyphs(const Font& font, StringView s, double depth, GlyphOptions options) override;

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

		bool preload(const Font& font, StringView text, GlyphOptions options) override;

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
		Glyph getGlyphByGlyphIndex(Font::IDType handleID, GlyphIndex glyphIndex, ReadingDirection readingDirection, char32 codePoint) override;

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
		//	DrawableText
		//
		////////////////////////////////////////////////////////////////

		void resolveDrawableText(const DrawableText& label, EnableLigatures ligatures) override;

		[[nodiscard]]
		RectF processDrawableText(const DrawableText& label, Vec2 pos, double size, const TextStyle& style,
			const ITextEffect* effect, bool useBasePos) override;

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

		std::unique_ptr<FontShader> m_shader;

		struct RunFont
		{
			const FontFaceInfo* info;
			GlyphCacheManager* atlas;
		};

		// 1 行の描画中だけ有効な参照。色や書体の切り替えが多い行でも作業領域を再利用する。
		Array<RunFont> m_runFonts;

		Array<TextDecorationLine> m_decorationLines;

		struct DecorationLayers
		{
			bool background = false;
			bool underline = false;
			bool strikethrough = false;
		};

		[[nodiscard]]
		bool prepareTextRuns(std::span<const TextLineRun> runs, std::span<const TextLineGlyph> glyphs, DecorationLayers& layers);

		void drawDecorationEffects(std::span<const TextLineRun> runs, std::span<const TextLayoutLine> lines, Vec2 pos,
			const ColorF& color, bool vertical, double visibleEnd, const TextStyle& baseStyle, const DecorationLayers& layers);
	};
}

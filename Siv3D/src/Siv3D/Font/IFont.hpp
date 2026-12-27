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
# include <span>
# include <Siv3D/Common.hpp>
# include <Siv3D/Array.hpp>
# include <Siv3D/Font.hpp>
# include <Siv3D/FontFaceProperties.hpp>
# include <Siv3D/TextStyle.hpp>

typedef struct FT_FaceRec_* FT_Face;
struct FT_MM_Var_;

namespace s3d
{
	struct DrawableText;
	struct FontOptions;
	struct FontFaceInfo;
	struct ITextEffect;
	struct RectF;
	struct TextSpan;
	struct TextLineOptions;
	struct TextLayoutLine;
	struct TextLineRun;
	struct TextLineGlyph;
	class TextLine;
	class TextLayout;
	class PixelShader;

	struct TextLineDrawOptions
	{
		const TextStyle* style = nullptr;
		const PixelShader* msdfShader = nullptr; // Print 用
		ReadingDirection direction = ReadingDirection::LeftToRight;
		size_t visibleGlyphCount = std::dynamic_extent;
	};

	class SIV3D_NOVTABLE ISiv3DFont
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	Create
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		static ISiv3DFont* Create();

		////////////////////////////////////////////////////////////////
		//
		//	(destructor)
		//
		////////////////////////////////////////////////////////////////

		virtual ~ISiv3DFont() = default;

		////////////////////////////////////////////////////////////////
		//
		//	init
		//
		////////////////////////////////////////////////////////////////

		virtual void init() = 0;

		////////////////////////////////////////////////////////////////
		//
		//	getFontFaces
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		virtual Array<FontFaceProperties> getFontFaces(FilePathView path) = 0;

		////////////////////////////////////////////////////////////////
		//
		//	create
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		virtual Font::IDType create(FontMethod fontMethod, int32 baseSize, Typeface typeface, const FontOptions& options) = 0;

		[[nodiscard]]
		virtual Font::IDType create(FontMethod fontMethod, int32 baseSize, FilePathView path, const FontOptions& options) = 0;

		[[nodiscard]]
		virtual Font::IDType create(FontMethod fontMethod, int32 baseSize, std::unique_ptr<IReader> reader, const FontOptions& options) = 0;

		////////////////////////////////////////////////////////////////
		//
		//	release
		//
		////////////////////////////////////////////////////////////////

		virtual void release(Font::IDType handleID) = 0;

		////////////////////////////////////////////////////////////////
		//
		//	addFallback
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		virtual bool addFallback(Font::IDType handleID, const Font& font) = 0;

		[[nodiscard]]
		virtual const Font& getFallbackFont(Font::IDType handleID, uint32 fontIndex) = 0;

		[[nodiscard]]
		virtual Font getGlyphFont(Font::IDType handleID, uint32 fontIndex) = 0;

		////////////////////////////////////////////////////////////////
		//
		//	getInfo
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		virtual const FontFaceInfo& getInfo(Font::IDType handleID) = 0;

		////////////////////////////////////////////////////////////////
		//
		//	setTabSize
		//
		////////////////////////////////////////////////////////////////

		virtual void setTabSize(Font::IDType handleID, int32 tabSize) = 0;

		////////////////////////////////////////////////////////////////
		//
		//	setBufferThickness
		//
		////////////////////////////////////////////////////////////////

		virtual void setBufferThickness(Font::IDType handleID, int32 thickness) = 0;

		////////////////////////////////////////////////////////////////
		//
		//	getBufferThickness
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		virtual int32 getBufferThickness(Font::IDType handleID) = 0;

		////////////////////////////////////////////////////////////////
		//
		//	getGlyphIndex
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		virtual GlyphIndex getGlyphIndex(Font::IDType handleID, char32 codePoint, ReadingDirection readingDirection) = 0;

		[[nodiscard]]
		virtual GlyphIndex getGlyphIndex(Font::IDType handleID, StringView ch, ReadingDirection readingDirection) = 0;

		////////////////////////////////////////////////////////////////
		//
		//	getGlyphNameByGlyphIndex
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		virtual String getGlyphNameByGlyphIndex(Font::IDType handleID, GlyphIndex glyphIndex) = 0;

		////////////////////////////////////////////////////////////////
		//
		//	getXAdvanceByGlyphIndex
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		virtual double getXAdvanceByGlyphIndex(Font::IDType handleID, GlyphIndex glyphIndex) = 0;

		////////////////////////////////////////////////////////////////
		//
		//	getYAdvanceByGlyphIndex
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		virtual double getYAdvanceByGlyphIndex(Font::IDType handleID, GlyphIndex glyphIndex) = 0;

		////////////////////////////////////////////////////////////////
		//
		//	getYAdvance
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		virtual double getYAdvance(Font::IDType handleID, StringView ch) = 0;

		////////////////////////////////////////////////////////////////
		//
		//	getResolvedGlyphs
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		virtual Array<ResolvedGlyph> getResolvedGlyphs(const Font& font, StringView s, GlyphOptions options, EnableFontFallback enableFontFallback) = 0;

		[[nodiscard]]
		virtual bool layoutTextLine(TextLine& line, const Font& font, std::span<const TextSpan> spans, const TextLineOptions& options,
			bool multiline, Array<Vec2>* runExtents = nullptr) = 0;

		[[nodiscard]]
		virtual bool prepareTextRuns(std::span<const TextLineRun> runs, std::span<const TextLineGlyph> glyphs) = 0;

		virtual bool drawTextLines(std::span<const TextLineRun> runs, std::span<const TextLineGlyph> glyphs,
			std::span<const TextLayoutLine> lines, Vec2 pos, const ColorF& color, const TextLineDrawOptions& options = {}) = 0;

		[[nodiscard]]
		virtual bool drawStyledText(const TextLayout& layout, Vec2 pos, const TextStyle& style, const ITextEffect& effect) = 0;

		////////////////////////////////////////////////////////////////
		//
		//	generateOutlineGlyphByGlyphIndex
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		virtual OutlineGlyph generateOutlineGlyphByGlyphIndex(Font::IDType handleID, GlyphIndex glyphIndex, CloseRing closeRing, ReadingDirection readingDirection) = 0;

		////////////////////////////////////////////////////////////////
		//
		//	generateOutlineGlyphs
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		virtual Array<OutlineGlyph> generateOutlineGlyphs(const Font& font, StringView s, CloseRing closeRing, GlyphOptions options) = 0;

		////////////////////////////////////////////////////////////////
		//
		//	generatePolygonGlyphByGlyphIndex
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		virtual PolygonGlyph generatePolygonGlyphByGlyphIndex(Font::IDType handleID, GlyphIndex glyphIndex, ReadingDirection readingDirection) = 0;

		////////////////////////////////////////////////////////////////
		//
		//	generatePolygonGlyphs
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		virtual Array<PolygonGlyph> generatePolygonGlyphs(const Font& font, StringView s, GlyphOptions options) = 0;

		////////////////////////////////////////////////////////////////
		//
		//	generateMeshGlyphs
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		virtual Array<MeshGlyph> generateMeshGlyphs(const Font& font, StringView s, double depth, GlyphOptions options) = 0;

		////////////////////////////////////////////////////////////////
		//
		//	generateBitmapGlyphByGlyphIndex
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		virtual BitmapGlyph generateBitmapGlyphByGlyphIndex(Font::IDType handleID, GlyphIndex glyphIndex, ReadingDirection readingDirection) = 0;

		////////////////////////////////////////////////////////////////
		//
		//	generateMSDFGlyphByGlyphIndex
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		virtual MSDFGlyph generateMSDFGlyphByGlyphIndex(Font::IDType handleID, GlyphIndex glyphIndex, ReadingDirection readingDirection) = 0;

		////////////////////////////////////////////////////////////////
		//
		//	preload
		//
		////////////////////////////////////////////////////////////////

		virtual bool preload(const Font& font, StringView text, GlyphOptions options) = 0;

		////////////////////////////////////////////////////////////////
		//
		//	getTexture
		//
		////////////////////////////////////////////////////////////////

		virtual const Texture& getTexture(Font::IDType handleID) = 0;

		////////////////////////////////////////////////////////////////
		//
		//	getGlyphByGlyphIndex
		//
		////////////////////////////////////////////////////////////////

		virtual Glyph getGlyphByGlyphIndex(Font::IDType handleID, GlyphIndex glyphIndex, ReadingDirection readingDirection, char32 codePoint = U'\0') = 0;

		////////////////////////////////////////////////////////////////
		//
		//	getGlyphs
		//
		////////////////////////////////////////////////////////////////

		virtual Array<Glyph> getGlyphs(Font::IDType handleID, StringView s, const Array<ResolvedGlyph>& resolvedGlyphs, ReadingDirection readingDirection) = 0;

		////////////////////////////////////////////////////////////////
		//
		//	getXAdvances
		//
		////////////////////////////////////////////////////////////////

		virtual Array<double> getXAdvances(Font::IDType handleID, StringView s, const Array<ResolvedGlyph>& resolvedGlyphs, double fontSize) = 0;

		////////////////////////////////////////////////////////////////
		//
		//	DrawableText
		//
		////////////////////////////////////////////////////////////////

		virtual void resolveDrawableText(const DrawableText& label, EnableLigatures ligatures) = 0;

		[[nodiscard]]
		virtual RectF processDrawableText(const DrawableText& label, Vec2 pos, double size, const TextStyle& style,
			const ITextEffect* effect, bool useBasePos) = 0;

		////////////////////////////////////////////////////////////////
		//
		//	getFontShader
		//
		////////////////////////////////////////////////////////////////

		virtual const PixelShader& getFontShader(FontMethod method, TextStyle::Type type) const = 0;

		////////////////////////////////////////////////////////////////
		//
		//	newFace
		//
		////////////////////////////////////////////////////////////////

		virtual bool newFace(FilePathView path, uint32 faceIndex, FT_Face& face) = 0;
		
		virtual bool newFace(const void* data, size_t size_bytes, uint32 faceIndex, FT_Face& face) = 0;

		////////////////////////////////////////////////////////////////
		//
		//	done_MM_Var
		//
		////////////////////////////////////////////////////////////////

		virtual void done_MM_Var(FT_MM_Var_* amaster) = 0;

		// 合字を形成した書体から、字形原点を基準とする進行方向のキャレット位置を表示サイズで取得する。
		[[nodiscard]]
		virtual bool getLigatureCarets(Font::IDType handleID, GlyphIndex glyphIndex, double size, ReadingDirection direction,
			std::span<double> positions) = 0;
	};
}

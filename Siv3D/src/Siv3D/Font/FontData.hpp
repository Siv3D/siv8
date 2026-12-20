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
# include <variant>
# include <Siv3D/Blob.hpp>
# include <Siv3D/FontMethod.hpp>
# include <Siv3D/ReadOnlyMemoryMappedFile.hpp>
# include <Siv3D/TextBoundary.hpp>
# include "IFont.hpp"
# include "FontFace.hpp"

namespace s3d
{
	class IGlyphCache;

	// source は原文上のクラスタ範囲。送りと位置補正は表示サイズでのピクセル単位（下向きが正）。
	struct ShapedGlyph
	{
		TextRange source;
		uint32 fontIndex;
		GlyphIndex glyphIndex;
		Vec2 advance;
		Vec2 offset;
		bool unsafeToBreak;
	};

	class FontData
	{
	public:

		struct Null {};

		// CFont が登録中のハンドルを保持する。FontData 本体はハンドル表の再配置で移動しない。
		struct FallbackFont
		{
			Font::IDType id;
			FontData* data;
		};

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		FontData() = default;

		explicit FontData(Null);

		FontData(FontMethod fontMethod, int32 baseSize, FilePathView path, const FontOptions& options);

		FontData(FontMethod fontMethod, int32 baseSize, std::unique_ptr<IReader> reader, const FontOptions& options);

		////////////////////////////////////////////////////////////////
		//
		//	(destructor)
		//
		////////////////////////////////////////////////////////////////

		~FontData();

		////////////////////////////////////////////////////////////////
		//
		//	isInitialized
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		bool isInitialized() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	toString
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		String toString() const;

		////////////////////////////////////////////////////////////////
		//
		//	addFallbackFont
		//
		////////////////////////////////////////////////////////////////

		void addFallbackFont(Font::IDType handleID, FontData& font);

		////////////////////////////////////////////////////////////////
		//
		//	getFallbackFonts
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		const Array<FallbackFont>& getFallbackFonts() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	getFallbackFontID
		//
		////////////////////////////////////////////////////////////////

		Font::IDType getFallbackFontID(size_t index) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	getFace
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		::FT_Face getFace() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	getInfo
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		const FontFaceInfo& getInfo() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setTabSize
		//
		////////////////////////////////////////////////////////////////

		void setTabSize(int32 tabSize) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	getGlyphIndex
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		GlyphIndex getGlyphIndex(char32 codePoint);

		[[nodiscard]]
		GlyphIndex getGlyphIndex(StringView ch, ReadingDirection readingDirection);

		////////////////////////////////////////////////////////////////
		//
		//	getGlyphNameByGlyphIndex
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		String getGlyphNameByGlyphIndex(GlyphIndex glyphIndex);

		////////////////////////////////////////////////////////////////
		//
		//	getXAdvanceByGlyphIndex
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		double getXAdvanceByGlyphIndex(GlyphIndex glyphIndex);

		////////////////////////////////////////////////////////////////
		//
		//	getYAdvanceByGlyphIndex
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		double getYAdvanceByGlyphIndex(GlyphIndex glyphIndex);

		////////////////////////////////////////////////////////////////
		//
		//	getYAdvance
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		double getYAdvance(StringView ch);

		////////////////////////////////////////////////////////////////
		//
		//	getResolvedGlyphs
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		Array<ResolvedGlyph> getResolvedGlyphs(StringView s, ReadingDirection readingDirection, EnableFontFallback enableFontFallback, EnableLigatures enableLigatures);

		// 原文の前後の文脈を保って字形を表示順に追加する。欠字は残し、処理失敗時は dst を元に戻す。
		[[nodiscard]]
		bool shapeRun(StringView text, TextRange range, hb_script_t script, hb_language_t language,
			ReadingDirection direction, EnableLigatures ligatures, double size, Array<ShapedGlyph>& dst,
			EnableFontFallback enableFontFallback = EnableFontFallback::Yes);

		[[nodiscard]]
		const ShapedGlyph* getPeriod();

		[[nodiscard]]
		bool getLigatureCarets(GlyphIndex glyphIndex, double size, std::span<double> positions) const;

		////////////////////////////////////////////////////////////////
		//
		//	getGlyphCache
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		IGlyphCache& getGlyphCache() const;

		////////////////////////////////////////////////////////////////
		//
		//	generateBitmapGlyphByGlyphIndex
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		BitmapGlyph generateBitmapGlyphByGlyphIndex(GlyphIndex glyphIndex, ReadingDirection readingDirection);

		////////////////////////////////////////////////////////////////
		//
		//	renderMSDFGlyphByGlyphIndex
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		MSDFGlyph generateMSDFGlyphByGlyphIndex(GlyphIndex glyphIndex, int32 bufferThickness, ReadingDirection readingDirection);

	private:

		// FreeType と Skia がデータを参照するため、m_face の破棄後まで保持する。
		std::variant<Blob, ReadOnlyMemoryMappedFile> m_source;

		std::unique_ptr<FontFace> m_face;

		Array<FallbackFont> m_fallbackFonts;

		Optional<ShapedGlyph> m_period;

		FontMethod m_renderingMethod = FontMethod::Bitmap;

		std::unique_ptr<IGlyphCache> m_glyphCache;

		bool m_initialized = false;

		void init(std::span<const Byte> memory, FontMethod fontMethod, int32 baseSize, const FontOptions& options);
	};
}

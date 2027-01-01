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
# include <boost/container/small_vector.hpp>
# include <Siv3D/GlyphIndex.hpp>
# include <Siv3D/Optional.hpp>
# include <Siv3D/ReadingDirection.hpp>
# include <Siv3D/ScopedCustomShader2D.hpp>
# include <Siv3D/TextureRegion.hpp>

namespace s3d
{
	class FontData;
	class GlyphCacheManager;
	struct FontFaceInfo;
	struct ITextEffect;
	struct ResolvedGlyph;
	struct TextStyle;
	struct TextLineGlyph;
	struct TextRange;

	struct GlyphShader
	{
		const PixelShader* ps = nullptr;
		int32 msdfBaseSize = 0;
	};

	// 通常文と書式付きの描画で、書体の切り替えと入れ子の効果からの復帰を共有する。
	class TextShaderState
	{
	public:

		~TextShaderState();

		[[nodiscard]]
		static GlyphShader Select(const FontFaceInfo& info, const TextStyle& style);

		void bind(GlyphShader shader, const TextStyle& style);

		void reset();

	private:

		Optional<ScopedCustomShader2D> m_shader;
		const PixelShader* m_activeShader = nullptr;
		const TextStyle* m_msdfStyle = nullptr;
		const TextShaderState* m_previousMSDF = nullptr;
		int32 m_msdfBaseSize = 0;
	};

	// 描画 1 回分の状態。表示する字形を cache し、upload に成功してから順に draw する。
	class DrawableTextDrawing
	{
	public:

		DrawableTextDrawing(FontData& primary, const TextStyle& style, double size, const ITextEffect& effect,
			ReadingDirection direction, int32 totalGlyphCount);

		[[nodiscard]]
		bool cache(const ResolvedGlyph& glyph);

		[[nodiscard]]
		bool upload();

		void draw(const ResolvedGlyph& glyph, int32 index, Vec2 origin, double baselineY);

		// 段落の区間は描画前に全書体を準備済み。区間の書体を直接使う。
		void drawRun(std::span<const TextLineGlyph> glyphs, size_t first, Vec2 baseline);

		void drawVertical(const ResolvedGlyph& glyph, int32 index, Vec2 origin, double top, double bottom);

	private:

		struct Face
		{
			FontData* data = nullptr;
			GlyphCacheManager* atlas = nullptr;
			GlyphShader shader;
			Optional<TextureRegion> region;
			Vec2 invSize{};
			double scale = 1.0;
			double height = 0.0;
			double ascender = 0.0;
			bool snap = false;
			bool color = false;
			bool verticalCOLRv1 = false;
		};

		void prepareFace(Face& face);

		void drawGlyph(Face& face, GlyphIndex glyphIndex, int32 index, TextRange source, Vec2 origin, double top, double bottom);

		Face m_primary;
		boost::container::small_vector<Face, 2> m_fallbacks;
		const TextStyle& m_style;
		const ITextEffect& m_effect;
		double m_size;
		ReadingDirection m_direction;
		int32 m_totalGlyphCount;
		TextShaderState m_shaders;
	};
}

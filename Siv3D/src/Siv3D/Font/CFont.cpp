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

# include <array>
# include "CFont.hpp"
# include <Siv3D/TextStyle.hpp>
# include "DrawableTextLayout.hpp"
# include <Siv3D/ScopeExit.hpp>
# include <Siv3D/ReadOnlyMemoryMappedFile.hpp>
# include <Siv3D/Error/InternalEngineError.hpp>
# include <Siv3D/EngineShader/IEngineShader.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include "FontUtility.hpp"
# include "TypefaceUtility.hpp"
# include "GlyphRenderer/OutlineGlyphRenderer.hpp"
# include "GlyphRenderer/PolygonGlyphRenderer.hpp"

namespace s3d
{
	namespace
	{
		template <class GlyphType, class Render>
		[[nodiscard]]
		static Array<GlyphType> GenerateGlyphs(FontData& primary, const StringView text,
			const Array<ResolvedGlyph>& resolved, const Render& render)
		{
			const auto& fallbacks = primary.getFallbackFonts();
			Array<GlyphType> result(Arg::reserve = resolved.size());

			// 同じ書体・字形が再登場したら、今回の出力から複製する。番号は 1 から数え、0 は未登録。
			std::array<size_t, 64> recent{};
			for (const auto& glyph : resolved)
			{
				if (IsControl(text[glyph.pos]))
				{
					result.emplace_back();
					continue;
				}

				auto& slot = recent[glyph.glyphIndex % recent.size()];
				if (slot)
				{
					const auto& previous = resolved[slot - 1];
					if ((previous.glyphIndex == glyph.glyphIndex) && (previous.fontIndex == glyph.fontIndex))
					{
						result.push_back(result[slot - 1]);
						continue;
					}
				}

				auto& source = (glyph.fontIndex ? *fallbacks[glyph.fontIndex - 1].data : primary);
				result.emplace_back(render(source, glyph.glyphIndex));
				slot = result.size();
			}
			return result;
		}

		[[nodiscard]]
		static Array<FontFaceProperties> GetFontFaces(const ::FT_Face face)
		{
			Array<FontFaceProperties> faces;

			::FT_MM_Var* mmVar = nullptr;

			if (::FT_Get_MM_Var(face, &mmVar) == 0)
			{
				const ScopeExit cleanup{ [mmVar] { SIV3D_ENGINE(Font)->done_MM_Var(mmVar); } };

				for (::FT_UInt styleIndex = 0; styleIndex < mmVar->num_namedstyles; ++styleIndex)
				{
					const ::FT_UInt instanceIndex = (1 + styleIndex);
					if (::FT_Set_Named_Instance(face, instanceIndex) == 0)
					{
						faces << GetFontFaceProperties(face, mmVar, instanceIndex);
					}
				}
			}
			else
			{
				faces << GetFontFaceProperties(face, nullptr);
			}

			return faces;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	CFont::CFont() = default;

	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	CFont::~CFont()
	{
		LOG_SCOPED_DEBUG("CFont::~CFont()");

		m_fonts.destroy();

		if (m_freeType)
		{
			::FT_Done_FreeType(m_freeType);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	init
	//
	////////////////////////////////////////////////////////////////

	void CFont::init()
	{
		LOG_SCOPED_DEBUG("CFont::init()");

		if (::FT_Init_FreeType(&m_freeType))
		{
			throw InternalEngineError{ "FT_Init_FreeType() failed" };
		}

		// null Font を管理に登録
		{
			// null Font を作成
			auto nullFont = std::make_unique<FontData>(FontData::Null{});

			if (not nullFont->isInitialized()) // もし作成に失敗していたら
			{
				throw InternalEngineError{ "Failed to create a null font" };
			}

			// 管理に登録
			m_fonts.setNullData(std::move(nullFont));
		}

		// フォント用シェーダ
		{
			const auto* shaders = SIV3D_ENGINE(EngineShader);
			m_shader = std::make_unique<FontShader>();
			m_shader->bitmapFont				= shaders->getPS(EnginePS::Texture2D);
			m_shader->msdfFont					= shaders->getPS(EnginePS::FontMSDF);
			m_shader->msdfFontOutline			= shaders->getPS(EnginePS::FontMSDF_Outline);
			m_shader->msdfFontShadow			= shaders->getPS(EnginePS::FontMSDF_Shadow);
			m_shader->msdfFontOutlineShadow		= shaders->getPS(EnginePS::FontMSDF_OutlineShadow);
			m_shader->msdfGlow					= shaders->getPS(EnginePS::FontMSDF_Glow);
			m_shader->msdfRoundOutline			= shaders->getPS(EnginePS::FontMSDF_RoundOutline);
			m_shader->msdfRoundOutlineShadow	= shaders->getPS(EnginePS::FontMSDF_RoundOutlineShadow);
			m_shader->msdfSoftShadow			= shaders->getPS(EnginePS::FontMSDF_SoftShadow);
			m_shader->msdfOuterGlow				= shaders->getPS(EnginePS::FontMSDF_OuterGlow);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	getFontFaces
	//
	////////////////////////////////////////////////////////////////

	Array<FontFaceProperties> CFont::getFontFaces(const FilePathView path)
	{
		ReadOnlyMemoryMappedFile file{ path };

		const MappedMemoryView view = file.mapAll();

		if (not view)
		{
			return{};
		}

		Array<FontFaceProperties> faces;
		{
			::FT_Face face0 = nullptr;

			if (not newFace(view.data, view.size, 0, face0))
			{
				return{};
			}

			const ::FT_Long numFaces = face0->num_faces;

			faces.append(GetFontFaces(face0));

			for (int32 index = 1; index < numFaces; ++index)
			{
				::FT_Face face = nullptr;

				if (not newFace(view.data, view.size, index, face))
				{
					faces.emplace_back();
					continue;
				}

				faces.append(GetFontFaces(face));

				::FT_Done_Face(face);
			}

			::FT_Done_Face(face0);
		}

		return faces;
	}

	////////////////////////////////////////////////////////////////
	//
	//	create
	//
	////////////////////////////////////////////////////////////////

	Font::IDType CFont::create(const FontMethod fontMethod, const int32 baseSize, const Typeface typeface, const FontOptions& options)
	{
		const TypefaceInfo typefaceInfo = GetTypefaceInfo(typeface, fontMethod);

		if (not typefaceInfo.path)
		{
			return Font::IDType::Null();
		}

		if ((options.faceIndex == 0) && (typefaceInfo.faceIndex != 0))
		{
			FontOptions selected = options;
			selected.faceIndex = typefaceInfo.faceIndex;
			return create(fontMethod, baseSize, typefaceInfo.path, selected);
		}

		return create(fontMethod, baseSize, typefaceInfo.path, options);
	}

	Font::IDType CFont::create(const FontMethod fontMethod, const int32 baseSize, const FilePathView path, const FontOptions& options)
	{
		if (not path)
		{
			return Font::IDType::Null();
		}

		std::unique_ptr<FontData> font = std::make_unique<FontData>(fontMethod, baseSize, path, options);

		if (not font->isInitialized())
		{
			return Font::IDType::Null();
		}

		const String info = font->toString();
		return m_fonts.add(std::move(font), info);
	}

	Font::IDType CFont::create(const FontMethod fontMethod, const int32 baseSize, std::unique_ptr<IReader> reader, const FontOptions& options)
	{
		if (not reader)
		{
			return Font::IDType::Null();
		}

		std::unique_ptr<FontData> font = std::make_unique<FontData>(fontMethod, baseSize, std::move(reader), options);

		if (not font->isInitialized())
		{
			return Font::IDType::Null();
		}

		const String info = font->toString();
		return m_fonts.add(std::move(font), info);
	}

	////////////////////////////////////////////////////////////////
	//
	//	release
	//
	////////////////////////////////////////////////////////////////

	void CFont::release(const Font::IDType handleID)
	{
		m_fonts.erase(handleID);
	}

	////////////////////////////////////////////////////////////////
	//
	//	addFallback
	//
	////////////////////////////////////////////////////////////////

	bool CFont::addFallback(const Font::IDType handleID, const Font& font)
	{
		return m_fonts[handleID]->addFallbackFont(font, *m_fonts[font.id()]);
	}

	const Font& CFont::getFallbackFont(const Font::IDType handleID, const uint32 fontIndex)
	{
		return m_fonts[handleID]->getFallbackFonts()[fontIndex - 1].font;
	}

	Font CFont::getGlyphFont(const Font::IDType handleID, const uint32 fontIndex)
	{
		const auto& fallbacks = m_fonts[handleID]->getFallbackFonts();
		const size_t index = (fontIndex - 1);
		return ((index < fallbacks.size()) ? fallbacks[index].font : Font{});
	}

	////////////////////////////////////////////////////////////////
	//
	//	getInfo
	//
	////////////////////////////////////////////////////////////////

	const FontFaceInfo& CFont::getInfo(const Font::IDType handleID)
	{
		return m_fonts[handleID]->getInfo();
	}

	////////////////////////////////////////////////////////////////
	//
	//	setTabSize
	//
	////////////////////////////////////////////////////////////////

	void CFont::setTabSize(const Font::IDType handleID, const int32 tabSize)
	{
		m_fonts[handleID]->setTabSize(tabSize);
	}

	////////////////////////////////////////////////////////////////
	//
	//	setBufferThickness
	//
	////////////////////////////////////////////////////////////////

	void CFont::setBufferThickness(const Font::IDType handleID, const int32 thickness)
	{
		m_fonts[handleID]->getGlyphCache().setBufferThickness(thickness);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getBufferThickness
	//
	////////////////////////////////////////////////////////////////

	int32 CFont::getBufferThickness(const Font::IDType handleID)
	{
		return m_fonts[handleID]->getGlyphCache().getBufferThickness();
	}

	////////////////////////////////////////////////////////////////
	//
	//	getGlyphIndex
	//
	////////////////////////////////////////////////////////////////

	GlyphIndex CFont::getGlyphIndex(const Font::IDType handleID, const char32 codePoint, const ReadingDirection readingDirection)
	{
		if (readingDirection == ReadingDirection::LeftToRight)
		{
			return m_fonts[handleID]->getGlyphIndex(codePoint);
		}
		else
		{
			return m_fonts[handleID]->getGlyphIndex(StringView{ &codePoint, 1 }, readingDirection);
		}
	}

	GlyphIndex CFont::getGlyphIndex(const Font::IDType handleID, const StringView ch, const ReadingDirection readingDirection)
	{
		return m_fonts[handleID]->getGlyphIndex(ch, readingDirection);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getGlyphNameByGlyphIndex
	//
	////////////////////////////////////////////////////////////////

	String CFont::getGlyphNameByGlyphIndex(const Font::IDType handleID, const GlyphIndex glyphIndex)
	{
		return m_fonts[handleID]->getGlyphNameByGlyphIndex(glyphIndex);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getXAdvanceByGlyphIndex
	//
	////////////////////////////////////////////////////////////////

	double CFont::getXAdvanceByGlyphIndex(const Font::IDType handleID, const GlyphIndex glyphIndex)
	{
		return m_fonts[handleID]->getXAdvanceByGlyphIndex(glyphIndex);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getYAdvanceByGlyphIndex
	//
	////////////////////////////////////////////////////////////////

	double CFont::getYAdvanceByGlyphIndex(const Font::IDType handleID, const GlyphIndex glyphIndex)
	{
		return m_fonts[handleID]->getYAdvanceByGlyphIndex(glyphIndex);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getYAdvance
	//
	////////////////////////////////////////////////////////////////

	double CFont::getYAdvance(const Font::IDType handleID, const StringView ch)
	{
		return m_fonts[handleID]->getYAdvance(ch);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getLigatureCarets
	//
	////////////////////////////////////////////////////////////////

	bool CFont::getLigatureCarets(const Font::IDType handleID, const GlyphIndex glyphIndex, const double size,
		const ReadingDirection direction, const std::span<double> positions)
	{
		return m_fonts[handleID]->getLigatureCarets(glyphIndex, size, direction, positions);
	}

	////////////////////////////////////////////////////////////////
	//
	//	generateOutlineGlyphByGlyphIndex
	//
	////////////////////////////////////////////////////////////////

	OutlineGlyph CFont::generateOutlineGlyphByGlyphIndex(const Font::IDType handleID, const GlyphIndex glyphIndex, const CloseRing closeRing, const ReadingDirection readingDirection)
	{
		const auto& font = m_fonts[handleID];
		if (font->getInfo().properties.numGlyphs <= glyphIndex)
		{
			return{};
		}
		return RenderOutlineGlyph(font->getFace(), glyphIndex, closeRing, font->getInfo(), readingDirection);
	}

	////////////////////////////////////////////////////////////////
	//
	//	generateOutlineGlyphs
	//
	////////////////////////////////////////////////////////////////

	Array<OutlineGlyph> CFont::generateOutlineGlyphs(const Font& primary, const StringView s, const CloseRing closeRing, const GlyphOptions options)
	{
		const auto resolved = getResolvedGlyphs(primary, s, options, EnableFontFallback::Yes);
		return GenerateGlyphs<OutlineGlyph>(*m_fonts[primary.id()], s, resolved, [&](FontData& source, const GlyphIndex index)
		{
			return RenderOutlineGlyph(source.getFace(), index, closeRing, source.getInfo(), options.direction);
		});
	}

	////////////////////////////////////////////////////////////////
	//
	//	generatePolygonGlyphByGlyphIndex
	//
	////////////////////////////////////////////////////////////////

	PolygonGlyph CFont::generatePolygonGlyphByGlyphIndex(const Font::IDType handleID, const GlyphIndex glyphIndex, const ReadingDirection readingDirection)
	{
		const auto& font = m_fonts[handleID];
		if (font->getInfo().properties.numGlyphs <= glyphIndex)
		{
			return{};
		}
		return RenderPolygonGlyph(font->getFace(), glyphIndex, font->getInfo(), readingDirection);
	}

	////////////////////////////////////////////////////////////////
	//
	//	generatePolygonGlyphs
	//
	////////////////////////////////////////////////////////////////

	Array<PolygonGlyph> CFont::generatePolygonGlyphs(const Font& primary, const StringView s, const GlyphOptions options)
	{
		const auto resolved = getResolvedGlyphs(primary, s, options, EnableFontFallback::Yes);
		return GenerateGlyphs<PolygonGlyph>(*m_fonts[primary.id()], s, resolved, [&](FontData& source, const GlyphIndex index)
		{
			return RenderPolygonGlyph(source.getFace(), index, source.getInfo(), options.direction);
		});
	}

	////////////////////////////////////////////////////////////////
	//
	//	generateMeshGlyphs
	//
	////////////////////////////////////////////////////////////////

	Array<MeshGlyph> CFont::generateMeshGlyphs(const Font& primary, const StringView s, const double depth, const GlyphOptions options)
	{
		const auto resolved = getResolvedGlyphs(primary, s, options, EnableFontFallback::Yes);
		return GenerateGlyphs<MeshGlyph>(*m_fonts[primary.id()], s, resolved, [&](FontData& source, const GlyphIndex index)
		{
			return RenderPolygonGlyph(source.getFace(), index, source.getInfo(), options.direction).toMeshGlyph(depth);
		});
	}

	////////////////////////////////////////////////////////////////
	//
	//	generateBitmapGlyphByGlyphIndex
	//
	////////////////////////////////////////////////////////////////

	BitmapGlyph CFont::generateBitmapGlyphByGlyphIndex(const Font::IDType handleID, const GlyphIndex glyphIndex, const ReadingDirection readingDirection)
	{
		const auto& font = m_fonts[handleID];
		if (font->getInfo().properties.numGlyphs <= glyphIndex)
		{
			return{};
		}
		if (auto glyph = font->generateBitmapGlyphByGlyphIndex(glyphIndex, readingDirection))
		{
			return std::move(*glyph);
		}
		return{};
	}

	////////////////////////////////////////////////////////////////
	//
	//	generateMSDFGlyphByGlyphIndex
	//
	////////////////////////////////////////////////////////////////

	MSDFGlyph CFont::generateMSDFGlyphByGlyphIndex(const Font::IDType handleID, const GlyphIndex glyphIndex, const ReadingDirection readingDirection)
	{
		const auto& font = m_fonts[handleID];
		if (font->getInfo().properties.numGlyphs <= glyphIndex)
		{
			return{};
		}
		if (auto glyph = font->generateMSDFGlyphByGlyphIndex(glyphIndex, font->getGlyphCache().getBufferThickness(), readingDirection))
		{
			return std::move(*glyph);
		}
		return{};
	}

	////////////////////////////////////////////////////////////////
	//
	//	getTexture
	//
	////////////////////////////////////////////////////////////////

	const Texture& CFont::getTexture(const Font::IDType handleID)
	{
		return m_fonts[handleID]->getGlyphCache().getTexture();
	}

	////////////////////////////////////////////////////////////////
	//
	//	getGlyphByGlyphIndex
	//
	////////////////////////////////////////////////////////////////

	Glyph CFont::getGlyphByGlyphIndex(const Font::IDType handleID, const GlyphIndex glyphIndex, const ReadingDirection readingDirection, const char32 codePoint)
	{
		const auto& font = m_fonts[handleID];
		if (font->getInfo().properties.numGlyphs <= glyphIndex)
		{
			return{};
		}

		auto& cache = font->getGlyphCache();
		const auto* glyph = cache.cache(*font, glyphIndex, readingDirection);
		if ((not glyph) || (not cache.updateTexture()))
		{
			return{};
		}

		return cache.getGlyph(*glyph, codePoint);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getGlyphs
	//
	////////////////////////////////////////////////////////////////

	Array<Glyph> CFont::getGlyphs(const Font::IDType handleID, const StringView s, const Array<ResolvedGlyph>& resolvedGlyphs, const ReadingDirection readingDirection)
	{
		const auto& font = m_fonts[handleID];
		auto& mainCache = font->getGlyphCache();
		const auto& fallbacks = font->getFallbackFonts();
		Array<GlyphCacheManager*> fallbackCaches;

		// 代替書体ごとの再走査を避け、すべてのアトラスの寸法を確定してから UV を返す。
		for (const auto& glyph : resolvedGlyphs)
		{
			if (IsControl(s[glyph.pos]))
			{
				continue;
			}

			auto* source = font;
			auto* cache = &mainCache;
			if (glyph.fontIndex)
			{
				if (fallbackCaches.isEmpty())
				{
					fallbackCaches.resize(fallbacks.size(), nullptr);
				}

				const size_t index = (glyph.fontIndex - 1);
				source = fallbacks[index].data;
				auto*& fallback = fallbackCaches[index];
				if (not fallback)
				{
					fallback = &source->getGlyphCache();
				}
				cache = fallback;
			}

			if (not cache->cache(*source, glyph.glyphIndex, readingDirection))
			{
				return{};
			}
		}

		if (not mainCache.updateTexture())
		{
			return{};
		}
		for (auto* cache : fallbackCaches)
		{
			if (cache && (not cache->updateTexture()))
			{
				return{};
			}
		}

		Array<Glyph> glyphs(Arg::reserve = resolvedGlyphs.size());
		for (const auto& glyph : resolvedGlyphs)
		{
			const char32 ch = s[glyph.pos];
			if (IsControl(ch))
			{
				glyphs.emplace_back().codePoint = ch;
				continue;
			}

			const auto& cache = (glyph.fontIndex ? *fallbackCaches[glyph.fontIndex - 1] : mainCache);
			glyphs.push_back(cache.getGlyph(cache.get(glyph.glyphIndex, readingDirection), ch));
		}

		return glyphs;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getXAdvances
	//
	////////////////////////////////////////////////////////////////

	Array<double> CFont::getXAdvances(const Font::IDType handleID, const StringView s, const Array<ResolvedGlyph>& resolvedGlyphs, const double fontSize)
	{
		// 縦書きラベルでも getXAdvances は解決済みの各字形の横送りを返す。
		auto& font = *m_fonts[handleID];
		const auto& info = font.getInfo();
		const double scale = (fontSize / info.baseSize);
		const auto& fallbacks = font.getFallbackFonts();
		Array<double> result(Arg::reserve = resolvedGlyphs.size());
		double x = 0;
		for (const auto& glyph : resolvedGlyphs)
		{
			const char32 ch = s[glyph.pos];
			double dx = 0;
			if (not IsControl(ch))
			{
				auto& face = (glyph.fontIndex ? *fallbacks[glyph.fontIndex - 1].data : font);
				dx = (face.getXAdvanceByGlyphIndex(glyph.glyphIndex) * (fontSize / face.getInfo().baseSize));
			}
			else if (ch == U'\t')
			{
				dx = GetTabAdvance((info.spaceXAdvance * info.tabSize * scale), x);
			}
			else if (ch == U'\n')
			{
				x = 0;
			}
			result.push_back(dx);
			x += dx;
		}
		return result;
	}

	////////////////////////////////////////////////////////////////
	//
	//	processDrawableText
	//
	////////////////////////////////////////////////////////////////

	RectF CFont::processDrawableText(const DrawableText& label, const Vec2 pos, const double size, const TextStyle& style,
		const ITextEffect* effect, const bool useBasePos)
	{
		if (not label.m_font)
		{
			return{};
		}

		auto& font = *m_fonts[label.m_font.id()];
		const auto& info = font.getInfo();
		return DrawableTextLayout{ label, info, size, style }.process(font, pos, size, style, effect, useBasePos);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getFontShader
	//
	////////////////////////////////////////////////////////////////

	const PixelShader& CFont::getFontShader(const FontMethod method, const TextStyle::Type type) const
	{
		return m_shader->getFontShader(method, type);
	}

	////////////////////////////////////////////////////////////////
	//
	//	newFace
	//
	////////////////////////////////////////////////////////////////

	bool CFont::newFace(const FilePathView path, const uint32 faceIndex, FT_Face& face)
	{
		const std::string pathUTF8 = Unicode::ToUTF8(path);

		std::lock_guard lock{ m_freeTypeMutex };

		if (const ::FT_Error error = ::FT_New_Face(m_freeType, pathUTF8.c_str(), static_cast<::FT_Long>(faceIndex), &face))
		{
			if (error == ::FT_Err_Unknown_File_Format)
			{
				LOG_FAIL("FT_New_Face(): FT_Err_Unknown_File_Format");
			}
			else
			{
				LOG_FAIL("FT_New_Face(): failed");
			}

			return false;
		}

		return true;
	}

	bool CFont::newFace(const void* data, const size_t size_bytes, const uint32 faceIndex, FT_Face& face)
	{
		std::lock_guard lock{ m_freeTypeMutex };

		if (const ::FT_Error error = ::FT_New_Memory_Face(m_freeType, static_cast<const ::FT_Byte*>(data), static_cast<::FT_Long>(size_bytes), static_cast<::FT_Long>(faceIndex), &face))
		{
			if (error == ::FT_Err_Unknown_File_Format)
			{
				LOG_FAIL("FT_New_Memory_Face(): FT_Err_Unknown_File_Format");
			}
			else
			{
				LOG_FAIL("FT_New_Memory_Face(): failed");
			}

			return false;
		}

		return true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	done_MM_Var
	//
	////////////////////////////////////////////////////////////////

	void CFont::done_MM_Var(FT_MM_Var_* amaster)
	{
		std::lock_guard lock{ m_freeTypeMutex };

		::FT_Done_MM_Var(m_freeType, amaster);
	}
}

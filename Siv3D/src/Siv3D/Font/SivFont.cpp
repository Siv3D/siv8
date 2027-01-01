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

# include <Siv3D/Font.hpp>
# include <Siv3D/Mesh3DBuilder.hpp>
# include <Siv3D/DrawableText.hpp>
# include <Siv3D/DrawableRichText.hpp>
# include <Siv3D/TextureRegion.hpp>
# include <Siv3D/Font/IFont.hpp>
# include <Siv3D/Font/FontFace.hpp>
# include <Siv3D/AssetMonitor/IAssetMonitor.hpp>
# include <Siv3D/Troubleshooting/Troubleshooting.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/FileSystem.hpp>
# include <Siv3D/EngineLog.hpp>
# include "TypefaceUtility.hpp"

namespace s3d
{
	namespace
	{
		static void CheckEngine(const StringView type = U"Font")
		{
			if (Siv3DEngine::isNull())
			{
				Troubleshooting::Show(Troubleshooting::Error::AssetInitializationBeforeEngineStartup, type);
				std::exit(EXIT_FAILURE);
			}
		}
	}

	template <>
	AssetIDWrapper<AssetHandle<Font>>::AssetIDWrapper()
	{
		CheckEngine();
	}

	template <>
	AssetIDWrapper<AssetHandle<Font>>::~AssetIDWrapper()
	{
		if (not Siv3DEngine::isAvailable())
		{
			return;
		}

		SIV3D_ENGINE(Font)->release(m_id);
	}

	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	Font::Font() {}

	Font::Font(const int32 baseSize, const Typeface typeface, const FontOptions& options)
		: Font{ FontMethod::Bitmap, baseSize, typeface, options } {}

	Font::Font(const FontMethod fontMethod, const int32 baseSize, const Typeface typeface, const FontOptions & options)
		: AssetHandle{ (CheckEngine(), std::make_shared<AssetIDWrapperType>(SIV3D_ENGINE(Font)->create(fontMethod, baseSize, typeface, options))) }
	{
		SIV3D_ENGINE(AssetMonitor)->reportAssetCreation();
	}

	Font::Font(const FontMethod fontMethod, const int32 baseSize, const int32 bufferThickness, const Typeface typeface, const FontOptions& options)
		: Font{ fontMethod, baseSize, typeface, options }
	{
		setBufferThickness(bufferThickness);
	}

	Font::Font(const int32 baseSize, const FilePathView path, const FontOptions& options)
		: Font{ FontMethod::Bitmap, baseSize, path, options } {
	}

	Font::Font(const FontMethod fontMethod, const int32 baseSize, const FilePathView path, const FontOptions& options)
		: AssetHandle{ (CheckEngine(), std::make_shared<AssetIDWrapperType>(SIV3D_ENGINE(Font)->create(fontMethod, baseSize, path, options))) }
	{
		SIV3D_ENGINE(AssetMonitor)->reportAssetCreation();
	}

	Font::Font(const FontMethod fontMethod, const int32 baseSize, const int32 bufferThickness, const FilePathView path, const FontOptions& options)
		: Font{ fontMethod, baseSize, path, options }
	{
		setBufferThickness(bufferThickness);
	}

	Font::Font(const int32 baseSize, std::unique_ptr<IReader> reader, const FontOptions& options)
		: Font{ FontMethod::Bitmap, baseSize, std::move(reader), options} {
	}

	Font::Font(const FontMethod fontMethod, const int32 baseSize, std::unique_ptr<IReader> reader, const FontOptions& options)
		: AssetHandle{ (CheckEngine(), std::make_shared<AssetIDWrapperType>(SIV3D_ENGINE(Font)->create(fontMethod, baseSize, std::move(reader), options))) }
	{
		SIV3D_ENGINE(AssetMonitor)->reportAssetCreation();
	}

	Font::Font(const FontMethod fontMethod, const int32 baseSize, const int32 bufferThickness, std::unique_ptr<IReader> reader, const FontOptions& options)
		: Font{ fontMethod, baseSize, std::move(reader), options }
	{
		setBufferThickness(bufferThickness);
	}

	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	Font::~Font() {}

	////////////////////////////////////////////////////////////////
	//
	//	addFallback
	//
	////////////////////////////////////////////////////////////////

	bool Font::addFallback(const Font& font) const
	{
		if (isEmpty() || (not font))
		{
			LOG_FAIL("Font::addFallback(): Empty font");
			return false;
		}

		if (not SIV3D_ENGINE(Font)->addFallback(id(), font))
		{
			LOG_FAIL("Font::addFallback(): Duplicate or cyclic fallback");
			return false;
		}

		return true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	baseSize
	//
	////////////////////////////////////////////////////////////////

	int32 Font::baseSize() const
	{
		return SIV3D_ENGINE(Font)->getInfo(m_handle->id()).baseSize;
	}

	////////////////////////////////////////////////////////////////
	//
	//	method
	//
	////////////////////////////////////////////////////////////////

	FontMethod Font::method() const
	{
		return SIV3D_ENGINE(Font)->getInfo(m_handle->id()).renderingMethod;
	}

	////////////////////////////////////////////////////////////////
	//
	//	options
	//
	////////////////////////////////////////////////////////////////

	const FontOptions& Font::options() const
	{
		return SIV3D_ENGINE(Font)->getInfo(m_handle->id()).options;
	}

	////////////////////////////////////////////////////////////////
	//
	//	properties
	//
	////////////////////////////////////////////////////////////////

	const FontFaceProperties& Font::properties() const
	{
		return SIV3D_ENGINE(Font)->getInfo(m_handle->id()).properties;
	}

	////////////////////////////////////////////////////////////////
	//
	//	familyName
	//
	////////////////////////////////////////////////////////////////

	const String& Font::familyName() const
	{
		return properties().familyName;
	}

	////////////////////////////////////////////////////////////////
	//
	//	styleName
	//
	////////////////////////////////////////////////////////////////

	const String& Font::styleName() const
	{
		return properties().styleName;
	}

	////////////////////////////////////////////////////////////////
	//
	//	postscriptName
	//
	////////////////////////////////////////////////////////////////

	const String& Font::postscriptName() const
	{
		return properties().postscriptName;
	}

	////////////////////////////////////////////////////////////////
	//
	//	version
	//
	////////////////////////////////////////////////////////////////

	const String& Font::version() const
	{
		return properties().version;
	}

	////////////////////////////////////////////////////////////////
	//
	//	hasColor
	//
	////////////////////////////////////////////////////////////////

	bool Font::hasColor() const
	{
		return properties().hasColor;
	}

	////////////////////////////////////////////////////////////////
	//
	//	hasGlyphNames
	//
	////////////////////////////////////////////////////////////////

	bool Font::hasGlyphNames() const
	{
		return properties().hasGlyphNames;
	}

	////////////////////////////////////////////////////////////////
	//
	//	ascender
	//
	////////////////////////////////////////////////////////////////

	double Font::ascender() const
	{
		return SIV3D_ENGINE(Font)->getInfo(m_handle->id()).ascender;
	}

	////////////////////////////////////////////////////////////////
	//
	//	descender
	//
	////////////////////////////////////////////////////////////////

	double Font::descender() const
	{
		return SIV3D_ENGINE(Font)->getInfo(m_handle->id()).descender;
	}

	////////////////////////////////////////////////////////////////
	//
	//	capHeight
	//
	////////////////////////////////////////////////////////////////

	double Font::capHeight() const
	{
		return SIV3D_ENGINE(Font)->getInfo(m_handle->id()).capHeight;
	}

	double Font::capHeight(const double size) const
	{
		const auto& info = SIV3D_ENGINE(Font)->getInfo(m_handle->id());
		return (info.capHeight * (size / info.baseSize));
	}

	////////////////////////////////////////////////////////////////
	//
	//	height
	//
	////////////////////////////////////////////////////////////////

	double Font::height() const
	{
		const auto& info = SIV3D_ENGINE(Font)->getInfo(m_handle->id());
		const double h = (info.ascender + info.descender);
		return h;
	}

	double Font::height(double size) const
	{
		const auto& info = SIV3D_ENGINE(Font)->getInfo(m_handle->id());
		const double h = (info.ascender + info.descender);
		const double scale = (size / info.baseSize);
		return (h * scale);
	}

	////////////////////////////////////////////////////////////////
	//
	//	spaceXAdvance
	//
	////////////////////////////////////////////////////////////////

	double Font::spaceXAdvance() const
	{
		return SIV3D_ENGINE(Font)->getInfo(m_handle->id()).spaceXAdvance;
	}

	////////////////////////////////////////////////////////////////
	//
	//	spaceYAdvance
	//
	////////////////////////////////////////////////////////////////

	double Font::spaceYAdvance() const
	{
		return SIV3D_ENGINE(Font)->getInfo(m_handle->id()).spaceYAdvance;
	}

	////////////////////////////////////////////////////////////////
	//
	//	tabSize
	//
	////////////////////////////////////////////////////////////////

	int32 Font::tabSize() const
	{
		return SIV3D_ENGINE(Font)->getInfo(m_handle->id()).tabSize;
	}

	////////////////////////////////////////////////////////////////
	//
	//	setTabSize
	//
	////////////////////////////////////////////////////////////////

	const Font& Font::setTabSize(const int32 tabSize) const
	{
		SIV3D_ENGINE(Font)->setTabSize(m_handle->id(), tabSize);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getBufferThickness
	//
	////////////////////////////////////////////////////////////////

	int32 Font::getBufferThickness() const
	{
		return SIV3D_ENGINE(Font)->getBufferThickness(m_handle->id());
	}

	////////////////////////////////////////////////////////////////
	//
	//	setBufferThickness
	//
	////////////////////////////////////////////////////////////////

	const Font& Font::setBufferThickness(const int32 thickness) const
	{
		SIV3D_ENGINE(Font)->setBufferThickness(m_handle->id(), thickness);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	glyphCount
	//
	////////////////////////////////////////////////////////////////

	uint32 Font::glyphCount() const
	{
		return properties().numGlyphs;
	}

	////////////////////////////////////////////////////////////////
	//
	//	hasGlyph
	//
	////////////////////////////////////////////////////////////////

	bool Font::hasGlyph(const char32 codePoint, const ReadingDirection readingDirection) const
	{
		return (SIV3D_ENGINE(Font)->getGlyphIndex(m_handle->id(), codePoint, readingDirection) != GlyphIndexNotdef);
	}

	bool Font::hasGlyph(const StringView ch, const ReadingDirection readingDirection) const
	{
		return (SIV3D_ENGINE(Font)->getGlyphIndex(m_handle->id(), ch, readingDirection) != GlyphIndexNotdef);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getGlyphIndex
	//
	////////////////////////////////////////////////////////////////

	GlyphIndex Font::getGlyphIndex(const char32 codePoint, const ReadingDirection readingDirection) const
	{
		return SIV3D_ENGINE(Font)->getGlyphIndex(m_handle->id(), codePoint, readingDirection);
	}

	GlyphIndex Font::getGlyphIndex(const StringView ch, const ReadingDirection readingDirection) const
	{
		return SIV3D_ENGINE(Font)->getGlyphIndex(m_handle->id(), ch, readingDirection);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getGlyphName
	//
	////////////////////////////////////////////////////////////////

	String Font::getGlyphName(const char32 codePoint, const ReadingDirection readingDirection) const
	{
		const GlyphIndex glyphIndex = SIV3D_ENGINE(Font)->getGlyphIndex(m_handle->id(), codePoint, readingDirection);
		return getGlyphNameByGlyphIndex(glyphIndex);
	}

	String Font::getGlyphName(const StringView ch, const ReadingDirection readingDirection) const
	{
		const GlyphIndex glyphIndex = SIV3D_ENGINE(Font)->getGlyphIndex(m_handle->id(), ch, readingDirection);
		return getGlyphNameByGlyphIndex(glyphIndex);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getGlyphNameByGlyphIndex
	//
	////////////////////////////////////////////////////////////////

	String Font::getGlyphNameByGlyphIndex(const GlyphIndex glyphIndex) const
	{
		return SIV3D_ENGINE(Font)->getGlyphNameByGlyphIndex(m_handle->id(), glyphIndex);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getXAdvance
	//
	////////////////////////////////////////////////////////////////

	double Font::getXAdvance(const char32 codePoint, const ReadingDirection readingDirection) const
	{
		const GlyphIndex glyphIndex = SIV3D_ENGINE(Font)->getGlyphIndex(m_handle->id(), codePoint, readingDirection);
		return getXAdvanceByGlyphIndex(glyphIndex);
	}

	double Font::getXAdvance(const StringView ch, const ReadingDirection readingDirection) const
	{
		if (ch.isEmpty())
		{
			return 0.0;
		}
		const GlyphIndex glyphIndex = SIV3D_ENGINE(Font)->getGlyphIndex(m_handle->id(), ch, readingDirection);
		return getXAdvanceByGlyphIndex(glyphIndex);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getXAdvanceByGlyphIndex
	//
	////////////////////////////////////////////////////////////////

	double Font::getXAdvanceByGlyphIndex(const GlyphIndex glyphIndex) const
	{
		return SIV3D_ENGINE(Font)->getXAdvanceByGlyphIndex(m_handle->id(), glyphIndex);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getYAdvance
	//
	////////////////////////////////////////////////////////////////

	double Font::getYAdvance(const char32 codePoint) const
	{
		return SIV3D_ENGINE(Font)->getYAdvance(m_handle->id(), StringView{ &codePoint, 1 });
	}

	double Font::getYAdvance(const StringView ch) const
	{
		return SIV3D_ENGINE(Font)->getYAdvance(m_handle->id(), ch);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getYAdvanceByGlyphIndex
	//
	////////////////////////////////////////////////////////////////

	double Font::getYAdvanceByGlyphIndex(const GlyphIndex glyphIndex) const
	{
		return SIV3D_ENGINE(Font)->getYAdvanceByGlyphIndex(m_handle->id(), glyphIndex);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getResolvedGlyphs
	//
	////////////////////////////////////////////////////////////////

	[[nodiscard]]
	Array<ResolvedGlyph> Font::getResolvedGlyphs(const StringView s, const GlyphOptions options, const EnableFontFallback enableFontFallback) const
	{
		return SIV3D_ENGINE(Font)->getResolvedGlyphs(*this, s, options, enableFontFallback);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getGlyphFont
	//
	////////////////////////////////////////////////////////////////

	Font Font::getGlyphFont(const ResolvedGlyph& glyph) const
	{
		return (glyph.fontIndex ? SIV3D_ENGINE(Font)->getGlyphFont(id(), glyph.fontIndex) : *this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	renderOutline
	//
	////////////////////////////////////////////////////////////////

	OutlineGlyph Font::generateOutlineGlyph(const char32 codePoint, const CloseRing closeRing, const ReadingDirection readingDirection) const
	{
		const GlyphIndex glyphIndex = SIV3D_ENGINE(Font)->getGlyphIndex(m_handle->id(), codePoint, readingDirection);
		return generateOutlineGlyphByGlyphIndex(glyphIndex, closeRing, readingDirection);
	}

	OutlineGlyph Font::generateOutlineGlyph(const StringView ch, const CloseRing closeRing, const ReadingDirection readingDirection) const
	{
		const GlyphIndex glyphIndex = SIV3D_ENGINE(Font)->getGlyphIndex(m_handle->id(), ch, readingDirection);
		return generateOutlineGlyphByGlyphIndex(glyphIndex, closeRing, readingDirection);
	}

	////////////////////////////////////////////////////////////////
	//
	//	generateOutlineGlyphByGlyphIndex
	//
	////////////////////////////////////////////////////////////////

	OutlineGlyph Font::generateOutlineGlyphByGlyphIndex(const GlyphIndex glyphIndex, const CloseRing closeRing, const ReadingDirection readingDirection) const
	{
		return SIV3D_ENGINE(Font)->generateOutlineGlyphByGlyphIndex(m_handle->id(), glyphIndex, closeRing, readingDirection);
	}

	////////////////////////////////////////////////////////////////
	//
	//	generateOutlineGlyphs
	//
	////////////////////////////////////////////////////////////////

	Array<OutlineGlyph> Font::generateOutlineGlyphs(const StringView s, const CloseRing closeRing, const GlyphOptions options) const
	{
		return SIV3D_ENGINE(Font)->generateOutlineGlyphs(*this, s, closeRing, options);
	}

	////////////////////////////////////////////////////////////////
	//
	//	generatePolygonGlyph
	//
	////////////////////////////////////////////////////////////////

	PolygonGlyph Font::generatePolygonGlyph(const char32 codePoint, const ReadingDirection readingDirection) const
	{
		const GlyphIndex glyphIndex = SIV3D_ENGINE(Font)->getGlyphIndex(m_handle->id(), codePoint, readingDirection);
		return generatePolygonGlyphByGlyphIndex(glyphIndex, readingDirection);
	}

	PolygonGlyph Font::generatePolygonGlyph(const StringView ch, const ReadingDirection readingDirection) const
	{
		const GlyphIndex glyphIndex = SIV3D_ENGINE(Font)->getGlyphIndex(m_handle->id(), ch, readingDirection);
		return generatePolygonGlyphByGlyphIndex(glyphIndex, readingDirection);
	}

	////////////////////////////////////////////////////////////////
	//
	//	generatePolygonGlyphByGlyphIndex
	//
	////////////////////////////////////////////////////////////////

	PolygonGlyph Font::generatePolygonGlyphByGlyphIndex(const GlyphIndex glyphIndex, const ReadingDirection readingDirection) const
	{
		return SIV3D_ENGINE(Font)->generatePolygonGlyphByGlyphIndex(m_handle->id(), glyphIndex, readingDirection);
	}

	////////////////////////////////////////////////////////////////
	//
	//	renderPolygons
	//
	////////////////////////////////////////////////////////////////

	Array<PolygonGlyph> Font::generatePolygonGlyphs(const StringView s, const GlyphOptions options) const
	{
		return SIV3D_ENGINE(Font)->generatePolygonGlyphs(*this, s, options);
	}

	////////////////////////////////////////////////////////////////
	//
	//	toMeshGlyph
	//
	////////////////////////////////////////////////////////////////

	MeshGlyph PolygonGlyph::toMeshGlyph(const double depth, const ExtrudeOptions& options) const
	{
		MeshGlyph glyph{ *this, {} };
		if (polygons.isEmpty() || (depth <= 0.0))
		{
			return glyph;
		}

		Mesh3DBuilder builder;
		for (const auto& polygon : polygons)
		{
			if (not builder.addExtrude(polygon, depth, options))
			{
				return glyph;
			}
		}

		glyph.mesh = builder.obtainMesh();
		const Float2 base = getBase();
		const RectF bounds = polygons.boundingRect();
		const bool multiple = (1 < polygons.size());
		for (auto& vertex : glyph.mesh.vertices)
		{
			// 離れた部品の端面でも字形全体で 1 枚のテクスチャを使う。
			if (multiple && (vertex.normal.y != 0.0f))
			{
				const float u = static_cast<float>((vertex.pos.x - bounds.x) / bounds.w);
				const float v = static_cast<float>((-vertex.pos.z - bounds.y) / bounds.h);
				vertex.tex = Float2{ u, ((0.0f < vertex.normal.y) ? v : (1.0f - v)) };
			}

			// 押し出しの上面 (+Y) を正面 (−Z) に向け、字形の原点をペン位置に合わせる。
			vertex.pos = Float3{ (vertex.pos.x + base.x), (vertex.pos.z - base.y), -vertex.pos.y };
			vertex.normal = Float3{ vertex.normal.x, vertex.normal.z, -vertex.normal.y };
			vertex.tangent = Float4{ vertex.tangent.x, vertex.tangent.z, -vertex.tangent.y, vertex.tangent.w };
		}

		return glyph;
	}

	////////////////////////////////////////////////////////////////
	//
	//	generateMeshGlyph
	//
	////////////////////////////////////////////////////////////////

	MeshGlyph Font::generateMeshGlyph(const char32 codePoint, const double depth, const ReadingDirection readingDirection) const
	{
		return generatePolygonGlyph(codePoint, readingDirection).toMeshGlyph(depth);
	}

	MeshGlyph Font::generateMeshGlyph(const StringView ch, const double depth, const ReadingDirection readingDirection) const
	{
		return generatePolygonGlyph(ch, readingDirection).toMeshGlyph(depth);
	}

	////////////////////////////////////////////////////////////////
	//
	//	generateMeshGlyphByGlyphIndex
	//
	////////////////////////////////////////////////////////////////

	MeshGlyph Font::generateMeshGlyphByGlyphIndex(const GlyphIndex glyphIndex, const double depth, const ReadingDirection readingDirection) const
	{
		return generatePolygonGlyphByGlyphIndex(glyphIndex, readingDirection).toMeshGlyph(depth);
	}

	////////////////////////////////////////////////////////////////
	//
	//	generateMeshGlyphs
	//
	////////////////////////////////////////////////////////////////

	Array<MeshGlyph> Font::generateMeshGlyphs(const StringView s, const double depth, const GlyphOptions options) const
	{
		return SIV3D_ENGINE(Font)->generateMeshGlyphs(*this, s, depth, options);
	}

	////////////////////////////////////////////////////////////////
	//
	//	generateBitmapGlyph
	//
	////////////////////////////////////////////////////////////////

	BitmapGlyph Font::generateBitmapGlyph(const char32 codePoint, const ReadingDirection readingDirection) const
	{
		const GlyphIndex glyphIndex = SIV3D_ENGINE(Font)->getGlyphIndex(m_handle->id(), codePoint, readingDirection);
		return generateBitmapGlyphByGlyphIndex(glyphIndex, readingDirection);
	}

	BitmapGlyph Font::generateBitmapGlyph(const StringView ch, const ReadingDirection readingDirection) const
	{
		const GlyphIndex glyphIndex = SIV3D_ENGINE(Font)->getGlyphIndex(m_handle->id(), ch, readingDirection);
		return generateBitmapGlyphByGlyphIndex(glyphIndex, readingDirection);
	}

	////////////////////////////////////////////////////////////////
	//
	//	generateBitmapGlyphByGlyphIndex
	//
	////////////////////////////////////////////////////////////////

	BitmapGlyph Font::generateBitmapGlyphByGlyphIndex(const GlyphIndex glyphIndex, const ReadingDirection readingDirection) const
	{
		return SIV3D_ENGINE(Font)->generateBitmapGlyphByGlyphIndex(m_handle->id(), glyphIndex, readingDirection);
	}

	////////////////////////////////////////////////////////////////
	//
	//	generateMSDFGlyph
	//
	////////////////////////////////////////////////////////////////

	MSDFGlyph Font::generateMSDFGlyph(const char32 codePoint, const ReadingDirection readingDirection) const
	{
		const GlyphIndex glyphIndex = SIV3D_ENGINE(Font)->getGlyphIndex(m_handle->id(), codePoint, readingDirection);
		return generateMSDFGlyphByGlyphIndex(glyphIndex, readingDirection);
	}

	MSDFGlyph Font::generateMSDFGlyph(const StringView ch, const ReadingDirection readingDirection) const
	{
		const GlyphIndex glyphIndex = SIV3D_ENGINE(Font)->getGlyphIndex(m_handle->id(), ch, readingDirection);
		return generateMSDFGlyphByGlyphIndex(glyphIndex, readingDirection);
	}

	////////////////////////////////////////////////////////////////
	//
	//	generateMSDFGlyphByGlyphIndex
	//
	////////////////////////////////////////////////////////////////

	MSDFGlyph Font::generateMSDFGlyphByGlyphIndex(const GlyphIndex glyphIndex, const ReadingDirection readingDirection) const
	{
		return SIV3D_ENGINE(Font)->generateMSDFGlyphByGlyphIndex(m_handle->id(), glyphIndex, readingDirection);
	}

	////////////////////////////////////////////////////////////////
	//
	//	preload
	//
	////////////////////////////////////////////////////////////////

	bool Font::preload(const StringView chars, const GlyphOptions options) const
	{
		return SIV3D_ENGINE(Font)->preload(*this, chars, options);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getTexture
	//
	////////////////////////////////////////////////////////////////

	const Texture& Font::getTexture() const
	{
		return SIV3D_ENGINE(Font)->getTexture(m_handle->id());
	}

	////////////////////////////////////////////////////////////////
	//
	//	getGlyph
	//
	////////////////////////////////////////////////////////////////

	Glyph Font::getGlyph(const char32 codePoint, const ReadingDirection readingDirection) const
	{
		const auto handleID = m_handle->id();
		const GlyphIndex glyphIndex = SIV3D_ENGINE(Font)->getGlyphIndex(handleID, codePoint, readingDirection);
		return SIV3D_ENGINE(Font)->getGlyphByGlyphIndex(handleID, glyphIndex, readingDirection, codePoint);
	}

	Glyph Font::getGlyph(const StringView ch, const ReadingDirection readingDirection) const
	{
		const auto handleID = m_handle->id();
		const GlyphIndex glyphIndex = SIV3D_ENGINE(Font)->getGlyphIndex(handleID, ch, readingDirection);
		return SIV3D_ENGINE(Font)->getGlyphByGlyphIndex(handleID, glyphIndex, readingDirection, (ch.isEmpty() ? U'\0' : ch.front()));
	}

	////////////////////////////////////////////////////////////////
	//
	//	getGlyphByGlyphIndex
	//
	////////////////////////////////////////////////////////////////

	Glyph Font::getGlyphByGlyphIndex(const GlyphIndex glyphIndex, const ReadingDirection readingDirection) const
	{
		return SIV3D_ENGINE(Font)->getGlyphByGlyphIndex(m_handle->id(), glyphIndex, readingDirection);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getGlyphs
	//
	////////////////////////////////////////////////////////////////

	Array<Glyph> Font::getGlyphs(const StringView s, const GlyphOptions options) const
	{
		return SIV3D_ENGINE(Font)->getGlyphs(m_handle->id(), s, getResolvedGlyphs(s, options), options.direction);
	}

	////////////////////////////////////////////////////////////////
	//
	//	swap
	//
	////////////////////////////////////////////////////////////////

	void Font::swap(Font& other) noexcept
	{
		m_handle.swap(other.m_handle);
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator ()
	//
	////////////////////////////////////////////////////////////////

	DrawableText Font::operator ()(const String& text) const
	{
		return{ *this, text, ReadingDirection::LeftToRight };
	}

	DrawableText Font::operator ()(String&& text) const
	{
		return{ *this, std::move(text), ReadingDirection::LeftToRight };
	}

	DrawableText Font::operator ()(const ReadingDirection readingDirection, const String& text) const
	{
		return{ *this, text, readingDirection };
	}

	DrawableText Font::operator ()(const ReadingDirection readingDirection, String&& text) const
	{
		return{ *this, std::move(text), readingDirection };
	}

	DrawableRichText Font::operator ()(const RichText& text) const
	{
		return{ *this, text };
	}

	DrawableRichText Font::operator ()(RichText&& text) const
	{
		return{ *this, std::move(text) };
	}

	////////////////////////////////////////////////////////////////
	//
	//	GetFaces
	//
	////////////////////////////////////////////////////////////////

	Array<FontFaceProperties> Font::GetFaces(const FilePathView path)
	{
		return SIV3D_ENGINE(Font)->getFontFaces(path);
	}

	////////////////////////////////////////////////////////////////
	//
	//	IsAvailable
	//
	////////////////////////////////////////////////////////////////

	bool Font::IsAvailable(const Typeface typeface)
	{
		const FilePath fontFilePath = GetTypefaceInfo(typeface, FontMethod::Bitmap).path;
		return FileSystem::Exists(fontFilePath);
	}

	////////////////////////////////////////////////////////////////
	//
	//	GetPixelShader
	//
	////////////////////////////////////////////////////////////////

	const PixelShader& Font::GetPixelShader(const FontMethod method, const TextStyle::Type type)
	{
		return SIV3D_ENGINE(Font)->getFontShader(method, type);
	}
}


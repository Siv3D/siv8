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

# include <Siv3D/Texture.hpp>
# include <Siv3D/EngineLog.hpp>
# include <Siv3D/ImageProcessing.hpp>
# include <Siv3D/Shape2D.hpp>
# include <Siv3D/TextureRegion.hpp>
# include <Siv3D/TexturedQuad.hpp>
# include <Siv3D/TexturedRoundRect.hpp>
# include <Siv3D/FloatRect.hpp>
# include <Siv3D/FloatQuad.hpp>
# include <Siv3D/BinaryFileReader.hpp>
# include <Siv3D/Texture/ITexture.hpp>
# include <Siv3D/Renderer2D/IRenderer2D.hpp>
# include <Siv3D/AssetMonitor/IAssetMonitor.hpp>
# include <Siv3D/Troubleshooting/Troubleshooting.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include "TextureUtility.hpp"
# include "TextureClipping.hpp"
# include "TextureCover.hpp"

# if SIV3D_PLATFORM(WINDOWS)
#	include <Siv3D/Texture/D3D11/CTexture_D3D11.hpp>
# endif

namespace s3d
{
	namespace
	{
		static void CheckEngine(const StringView type = U"Texture")
		{
			if (Siv3DEngine::isNull())
			{
				Troubleshooting::Show(Troubleshooting::Error::AssetInitializationBeforeEngineStartup, type);
				std::exit(EXIT_FAILURE);
			}
		}

		static Image MakeShapeImage(const Shape2D& shape, const Size size, const Optional<double> thickness, const bool sRGB)
		{
			CheckEngine();
			Image image{ size, Color{ 0, 0 } };
			const Vec2 origin = (size * 0.5);

			// 透明黒に白を上書きすると、縁の被覆率が RGBA のすべてに入り、乗算済みの白になる。
			if (thickness)
			{
				shape.overwriteFrame(image, origin, *thickness, Palette::White);
			}
			else
			{
				shape.overwrite(image, origin, Palette::White);
			}

			if (sRGB)
			{
				// サンプリング時の sRGB デコード後に RGB が被覆率に戻るようにする。
				for (auto& pixel : image)
				{
					if ((0 < pixel.a) && (pixel.a < 255))
					{
						pixel = pixel.linearToSRGB().toColor();
					}
				}
			}
			return image;
		}

		static std::span<const Image> GetValidMipmaps(const Image& image, const std::span<const Image> mipmaps, const TextureDesc desc)
		{
			if ((not desc.hasMipmap) || (not image))
			{
				return{};
			}

			for (uint32 i = 0; i < mipmaps.size(); ++i)
			{
				const uint32 level = (i + 1);
				const Size expected = ImageProcessing::CalculateMipmapSize(image.size(), level);
				if (expected.isZero())
				{
					LOG_WARN(fmt::format("Texture mip level {} follows the 1x1 level. Keeping {} level(s).", level, level));
					return mipmaps.first(i);
				}

				const Size actual = mipmaps[i].size();
				if (actual != expected)
				{
					LOG_WARN(fmt::format("Texture mip level {} expected {}x{}, got {}x{}. Keeping {} level(s).",
						level, expected.x, expected.y, actual.x, actual.y, level));
					return mipmaps.first(i);
				}
			}
			return mipmaps;
		}
	}

	template <>
	AssetIDWrapper<AssetHandle<Texture>>::AssetIDWrapper()
	{
		CheckEngine();
	}

	template <>
	AssetIDWrapper<AssetHandle<Texture>>::~AssetIDWrapper()
	{
		if (not Siv3DEngine::isAvailable())
		{
			return;
		}

		SIV3D_ENGINE(Texture)->release(m_id);
	}

	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	Texture::Texture() {}

	Texture::Texture(const Image& image, const TextureDesc desc)
		: AssetHandle{ (CheckEngine(), std::make_shared<AssetIDWrapperType>(SIV3D_ENGINE(Texture)->create(image.size(), std::as_bytes(std::span{ image }), (desc.sRGB ? TextureFormat::R8G8B8A8_Unorm_SRGB : TextureFormat::R8G8B8A8_Unorm), desc))) }
	{
		SIV3D_ENGINE(AssetMonitor)->reportAssetCreation();
	}

	Texture::Texture(const Image& image, const Array<Image>& mipmaps, const TextureDesc desc)
		: AssetHandle{ (CheckEngine(), std::make_shared<AssetIDWrapperType>(SIV3D_ENGINE(Texture)->create(image, GetValidMipmaps(image, mipmaps, desc), desc))) }
	{
		SIV3D_ENGINE(AssetMonitor)->reportAssetCreation();
	}

	Texture::Texture(const FilePathView path, const TextureDesc desc)
		: AssetHandle{ (CheckEngine(), std::make_shared<AssetIDWrapperType>(SIV3D_ENGINE(Texture)->create(std::make_unique<BinaryFileReader>(path), path, desc))) }
	{
		SIV3D_ENGINE(AssetMonitor)->reportAssetCreation();
	}

	Texture::Texture(std::unique_ptr<IReader> reader, const TextureDesc desc)
		: AssetHandle{ (CheckEngine(), std::make_shared<AssetIDWrapperType>(SIV3D_ENGINE(Texture)->create(std::move(reader), {}, desc))) }
	{
		SIV3D_ENGINE(AssetMonitor)->reportAssetCreation();
	}

	Texture::Texture(const FilePathView rgb, const FilePathView alpha, const TextureDesc desc)
		: Texture{ (CheckEngine(), Image{ rgb, alpha }), desc } {}

	Texture::Texture(const Color& rgb, const FilePathView alpha, const TextureDesc desc)
		: Texture{ (CheckEngine(), Image{ rgb, alpha }), desc } {}

	Texture::Texture(const Emoji& emoji, const TextureDesc desc)
		: Texture{ (CheckEngine(), Image{ emoji }), desc } {}

	Texture::Texture(const Emoji& emoji, const int32 size, const TextureDesc desc)
		: Texture{ (CheckEngine(), Image{ emoji, size }), desc } {}

	Texture::Texture(const Icon& icon, const int32 size, const TextureDesc desc)
		: Texture{ (CheckEngine(), Image{ icon, size }), desc } {}

	Texture::Texture(const Shape2D& shape, const int32 size, const TextureDesc desc)
		: Texture{ shape, Size{ size, size }, desc } {}

	Texture::Texture(const Shape2D& shape, const Size& size, const TextureDesc desc)
		: Texture{ MakeShapeImage(shape, size, none, desc.sRGB), desc } {}

	Texture::Texture(const Shape2D& shape, const int32 size, const Arg::thickness_<double> thickness, const TextureDesc desc)
		: Texture{ shape, Size{ size, size }, thickness, desc } {}

	Texture::Texture(const Shape2D& shape, const Size& size, const Arg::thickness_<double> thickness, const TextureDesc desc)
		: Texture{ MakeShapeImage(shape, size, *thickness, desc.sRGB), desc } {}

	Texture::Texture(const Grid<uint8>& image, const TextureDesc desc)
		: Texture{ CreateR8_Unorm(image, desc) } {}

	Texture::Texture(const Grid<HalfFloat>& image, const TextureDesc desc)
		: Texture{ CreateR16_Float(image, desc) } {}

	Texture::Texture(const Grid<Color>& image, const TextureDesc desc)
		: Texture{ CreateR8G8B8A8_Unorm(image, desc) } {}

	Texture::Texture(const Grid<float>& image, const TextureDesc desc)
		: Texture{ CreateR32_Float(image, desc) } {}

	Texture::Texture(const Grid<Float2>& image, const TextureDesc desc)
		: Texture{ CreateR32G32_Float(image, desc) } {}

	Texture::Texture(const Grid<Float4>& image, const TextureDesc desc)
		: Texture{ CreateR32G32B32A32_Float(image, desc) } {}

	Texture::Texture(const BCnData& bcnData)
		: AssetHandle{ (CheckEngine(), std::make_shared<AssetIDWrapperType>(SIV3D_ENGINE(Texture)->create(bcnData))) }
	{
		SIV3D_ENGINE(AssetMonitor)->reportAssetCreation();
	}

	Texture::Texture(const Size& size, const std::span<const Byte> data, const TextureFormat& format, const TextureDesc desc)
		: AssetHandle{ (CheckEngine(), std::make_shared<AssetIDWrapperType>(SIV3D_ENGINE(Texture)->create(size, data, format, desc))) }
	{
		SIV3D_ENGINE(AssetMonitor)->reportAssetCreation();
	}

	Texture::Texture(Render, const Size& size, const std::span<const Byte> data, const TextureFormat& format, const TextureDesc desc)
		: AssetHandle{ (CheckEngine(U"RenderTexture"), std::make_shared<AssetIDWrapperType>(SIV3D_ENGINE(Texture)->createRender(size, data, format, desc, ColorF{ 0.0, 0.0 }))) }
	{
		SIV3D_ENGINE(AssetMonitor)->reportAssetCreation();
	}

	Texture::Texture(Render, const Size& size, const ColorF& color, const TextureFormat& format, const TextureDesc desc)
		: AssetHandle{ (CheckEngine(U"RenderTexture"), std::make_shared<AssetIDWrapperType>(SIV3D_ENGINE(Texture)->createRender(size, {}, format, desc, color))) }
	{
		SIV3D_ENGINE(AssetMonitor)->reportAssetCreation();
	}

	Texture::Texture(MSRender, const Size& size, const ColorF& color, const TextureFormat& format, const TextureDesc desc, const uint32 sampleCount)
		: AssetHandle{ (CheckEngine(U"MSRenderTexture"), std::make_shared<AssetIDWrapperType>(SIV3D_ENGINE(Texture)->createMSRender(size, format, desc, color, sampleCount))) }
	{
		SIV3D_ENGINE(AssetMonitor)->reportAssetCreation();
	}

	Texture::Texture(Dynamic, const Size& size, const std::span<const Byte> data, const TextureFormat& format, const TextureDesc desc)
		: AssetHandle{ (CheckEngine(U"DynamicTexture"), std::make_shared<AssetIDWrapperType>(SIV3D_ENGINE(Texture)->createDynamic(size, data, format, desc))) }
	{
		SIV3D_ENGINE(AssetMonitor)->reportAssetCreation();
	}

	Texture::Texture(Dynamic, const Size& size, const ColorF& color, const TextureFormat& format, const TextureDesc desc)
		: AssetHandle{ (CheckEngine(U"DynamicTexture"), std::make_shared<AssetIDWrapperType>(SIV3D_ENGINE(Texture)->createDynamic(size, std::as_bytes(std::span<const Byte>{ GenerateInitialColorBuffer(size, color, format) }), format, desc))) }
	{
		SIV3D_ENGINE(AssetMonitor)->reportAssetCreation();
	}

	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	Texture::~Texture() {}

	////////////////////////////////////////////////////////////////
	//
	//	width, height
	//
	////////////////////////////////////////////////////////////////

	int32 Texture::width() const
	{
		return SIV3D_ENGINE(Texture)->getSize(m_handle->id()).x;
	}

	int32 Texture::height() const
	{
		return SIV3D_ENGINE(Texture)->getSize(m_handle->id()).y;
	}

	////////////////////////////////////////////////////////////////
	//
	//	size
	//
	////////////////////////////////////////////////////////////////

	Size Texture::size() const
	{
		return SIV3D_ENGINE(Texture)->getSize(m_handle->id());
	}

	////////////////////////////////////////////////////////////////
	//
	//	getDesc
	//
	////////////////////////////////////////////////////////////////

	TextureDesc Texture::getDesc() const
	{
		return SIV3D_ENGINE(Texture)->getDesc(m_handle->id());
	}

	////////////////////////////////////////////////////////////////
	//
	//	getDesc
	//
	////////////////////////////////////////////////////////////////

	bool Texture::hasMipmaps() const
	{
		return (1 < SIV3D_ENGINE(Texture)->getMipLevels(m_handle->id()));
	}

	////////////////////////////////////////////////////////////////
	//
	//	isSRGB
	//
	////////////////////////////////////////////////////////////////

	bool Texture::isSRGB() const
	{
		return SIV3D_ENGINE(Texture)->getDesc(m_handle->id()).sRGB;
	}

	////////////////////////////////////////////////////////////////
	//
	//	isSDF
	//
	////////////////////////////////////////////////////////////////

	bool Texture::isSDF() const
	{
		return SIV3D_ENGINE(Texture)->getDesc(m_handle->id()).isSDF;
	}

	////////////////////////////////////////////////////////////////
	//
	//	mipLevels
	//
	////////////////////////////////////////////////////////////////

	uint32 Texture::mipLevels() const
	{
		return SIV3D_ENGINE(Texture)->getMipLevels(m_handle->id());
	}

	////////////////////////////////////////////////////////////////
	//
	//	mipSize
	//
	////////////////////////////////////////////////////////////////

	Size Texture::mipSize(const uint32 level) const
	{
		if (isEmpty() || (mipLevels() <= level))
		{
			return{ 0, 0 };
		}
		return ImageProcessing::CalculateMipmapSize(size(), level);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getFormat
	//
	////////////////////////////////////////////////////////////////

	TextureFormat Texture::format() const
	{
		return SIV3D_ENGINE(Texture)->getFormat(m_handle->id());
	}

	////////////////////////////////////////////////////////////////
	//
	//	hasDepth
	//
	////////////////////////////////////////////////////////////////

	bool Texture::hasDepth() const
	{
		return SIV3D_ENGINE(Texture)->hasDepth(m_handle->id());
	}

	////////////////////////////////////////////////////////////////
	//
	//	swap
	//
	////////////////////////////////////////////////////////////////

	void Texture::swap(Texture& other) noexcept
	{
		m_handle.swap(other.m_handle);
	}

	////////////////////////////////////////////////////////////////
	//
	//	region
	//
	////////////////////////////////////////////////////////////////

	Rect Texture::region(const int32 x, const int32 y) const
	{
		return{ x, y, size() };
	}

	Rect Texture::region(const Point pos) const
	{
		return region(pos.x, pos.y);
	}

	RectF Texture::region(const double x, const double y) const
	{
		return{ x, y, size() };
	}

	RectF Texture::region(const Vec2 pos) const
	{
		return region(pos.x, pos.y);
	}

	////////////////////////////////////////////////////////////////
	//
	//	regionAt
	//
	////////////////////////////////////////////////////////////////

	RectF Texture::regionAt(const double x, const double y) const
	{
		return{ Arg::center(x, y), size() };
	}

	RectF Texture::regionAt(const Vec2 pos) const
	{
		return regionAt(pos.x, pos.y);
	}

	////////////////////////////////////////////////////////////////
	//
	//	draw
	//
	////////////////////////////////////////////////////////////////

	RectF Texture::draw(const ColorF& diffuse) const
	{
		return draw(0.0, 0.0, diffuse);
	}

	RectF Texture::draw(const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const
	{
		return draw(0.0, 0.0, topLeftColor, topRightColor, bottomRightColor, bottomLeftColor);
	}

	RectF Texture::draw(const Arg::top_<ColorF> topColor, const Arg::bottom_<ColorF> bottomColor) const
	{
		return draw(0.0, 0.0, *topColor, *topColor, *bottomColor, *bottomColor);
	}

	RectF Texture::draw(const Arg::left_<ColorF> leftColor, const Arg::right_<ColorF> rightColor) const
	{
		return draw(0.0, 0.0, *leftColor, *rightColor, *rightColor, *leftColor);
	}

	RectF Texture::draw(const double x, const double y, const ColorF& diffuse) const
	{
		const Size size = SIV3D_ENGINE(Texture)->getSize(m_handle->id());

		SIV3D_ENGINE(Renderer2D)->addTexturedQuad(
			*this,
			FloatQuad::FromRect(x, y, size.x, size.y),
			FloatRect{ 0.0f, 0.0f, 1.0f, 1.0f },
			diffuse.toFloat4()
		);

		return{ x, y, size };
	}

	RectF Texture::draw(const double x, const double y, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const
	{
		const Size size = SIV3D_ENGINE(Texture)->getSize(m_handle->id());
		const Float4 colors[4] = { topLeftColor.toFloat4(), topRightColor.toFloat4(), bottomRightColor.toFloat4(), bottomLeftColor.toFloat4() };

		SIV3D_ENGINE(Renderer2D)->addTexturedQuad(
			*this,
			FloatQuad::FromRect(x, y, size.x, size.y),
			FloatRect{ 0.0f, 0.0f, 1.0f, 1.0f },
			colors
		);

		return{ x, y, size };
	}

	RectF Texture::draw(const double x, const double y, const Arg::top_<ColorF> topColor, const Arg::bottom_<ColorF> bottomColor) const
	{
		return draw(x, y, *topColor, *topColor, *bottomColor, *bottomColor);
	}

	RectF Texture::draw(const double x, const double y, const Arg::left_<ColorF> leftColor, const Arg::right_<ColorF> rightColor) const
	{
		return draw(x, y, *leftColor, *rightColor, *rightColor, *leftColor);
	}

	RectF Texture::draw(const Vec2& pos, const ColorF& diffuse) const
	{
		return draw(pos.x, pos.y, diffuse);
	}

	RectF Texture::draw(const Vec2& pos, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const
	{
		return draw(pos.x, pos.y, topLeftColor, topRightColor, bottomRightColor, bottomLeftColor);
	}

	RectF Texture::draw(const Vec2& pos, const Arg::top_<ColorF> topColor, const Arg::bottom_<ColorF> bottomColor) const
	{
		return draw(pos.x, pos.y, *topColor, *topColor, *bottomColor, *bottomColor);
	}

	RectF Texture::draw(const Vec2& pos, const Arg::left_<ColorF> leftColor, const Arg::right_<ColorF> rightColor) const
	{
		return draw(pos.x, pos.y, *leftColor, *rightColor, *rightColor, *leftColor);
	}

	RectF Texture::draw(const Anchor anchor, const double x, const double y, const ColorF& diffuse) const
	{
		return draw(anchor, Vec2{ x, y }, diffuse);
	}

	RectF Texture::draw(const Anchor anchor, const Vec2& pos, const ColorF& diffuse) const
	{
		if (anchor == Anchor::TopLeft)
		{
			return draw(pos, diffuse);
		}

		const Size size = SIV3D_ENGINE(Texture)->getSize(m_handle->id());
		const Vec2 topLeft = RectF{ anchor, pos, size }.pos;
		return draw(topLeft, diffuse);
	}

	RectF Texture::draw(const Anchor anchor, const double x, const double y, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const
	{
		return draw(anchor, Vec2{ x, y }, topLeftColor, topRightColor, bottomRightColor, bottomLeftColor);
	}

	RectF Texture::draw(const Anchor anchor, const Vec2& pos, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const
	{
		if (anchor == Anchor::TopLeft)
		{
			return draw(pos, topLeftColor, topRightColor, bottomRightColor, bottomLeftColor);
		}

		const Size size = SIV3D_ENGINE(Texture)->getSize(m_handle->id());
		const Vec2 topLeft = RectF{ anchor, pos, size }.pos;
		return draw(topLeft, topLeftColor, topRightColor, bottomRightColor, bottomLeftColor);
	}

	RectF Texture::draw(const Anchor anchor, const double x, const double y, const Arg::top_<ColorF> topColor, const Arg::bottom_<ColorF> bottomColor) const
	{
		return draw(anchor, Vec2{ x, y }, topColor, bottomColor);
	}

	RectF Texture::draw(const Anchor anchor, const Vec2& pos, const Arg::top_<ColorF> topColor, const Arg::bottom_<ColorF> bottomColor) const
	{
		if (anchor == Anchor::TopLeft)
		{
			return draw(pos, topColor, bottomColor);
		}

		const Size size = SIV3D_ENGINE(Texture)->getSize(m_handle->id());
		const Vec2 topLeft = RectF{ anchor, pos, size }.pos;
		return draw(topLeft, topColor, bottomColor);
	}

	RectF Texture::draw(const Anchor anchor, const double x, const double y, const Arg::left_<ColorF> leftColor, const Arg::right_<ColorF> rightColor) const
	{
		return draw(anchor, Vec2{ x, y }, leftColor, rightColor);
	}

	RectF Texture::draw(const Anchor anchor, const Vec2& pos, const Arg::left_<ColorF> leftColor, const Arg::right_<ColorF> rightColor) const
	{
		if (anchor == Anchor::TopLeft)
		{
			return draw(pos, leftColor, rightColor);
		}

		const Size size = SIV3D_ENGINE(Texture)->getSize(m_handle->id());
		const Vec2 topLeft = RectF{ anchor, pos, size }.pos;
		return draw(topLeft, leftColor, rightColor);
	}

	RectF Texture::drawAt(const double x, const double y, const ColorF& diffuse) const
	{
		const Vec2 topLeft = Vec2{ x, y }.movedBy(size() * -0.5);
		return draw(topLeft.x, topLeft.y, diffuse);
	}

	RectF Texture::drawAt(const double x, const double y, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const
	{
		const Vec2 topLeft = Vec2{ x, y }.movedBy(size() * -0.5);
		return draw(topLeft.x, topLeft.y, topLeftColor, topRightColor, bottomRightColor, bottomLeftColor);
	}

	RectF Texture::drawAt(const double x, const double y, const Arg::top_<ColorF> topColor, const Arg::bottom_<ColorF> bottomColor) const
	{
		const Vec2 topLeft = Vec2{ x, y }.movedBy(size() * -0.5);
		return draw(topLeft.x, topLeft.y, *topColor, *topColor, *bottomColor, *bottomColor);
	}

	RectF Texture::drawAt(const double x, const double y, const Arg::left_<ColorF> leftColor, const Arg::right_<ColorF> rightColor) const
	{
		const Vec2 topLeft = Vec2{ x, y }.movedBy(size() * -0.5);
		return draw(topLeft.x, topLeft.y, *leftColor, *rightColor, *rightColor, *leftColor);
	}

	RectF Texture::drawAt(const Vec2& pos, const ColorF& diffuse) const
	{
		const Vec2 topLeft = pos.movedBy(size() * -0.5);
		return draw(topLeft.x, topLeft.y, diffuse);
	}

	RectF Texture::drawAt(const Vec2& pos, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const
	{
		const Vec2 topLeft = pos.movedBy(size() * -0.5);
		return draw(topLeft.x, topLeft.y, topLeftColor, topRightColor, bottomRightColor, bottomLeftColor);
	}

	RectF Texture::drawAt(const Vec2& pos, const Arg::top_<ColorF> topColor, const Arg::bottom_<ColorF> bottomColor) const
	{
		const Vec2 topLeft = pos.movedBy(size() * -0.5);
		return draw(topLeft.x, topLeft.y, *topColor, *topColor, *bottomColor, *bottomColor);
	}

	RectF Texture::drawAt(const Vec2& pos, const Arg::left_<ColorF> leftColor, const Arg::right_<ColorF> rightColor) const
	{
		const Vec2 topLeft = pos.movedBy(size() * -0.5);
		return draw(topLeft.x, topLeft.y, *leftColor, *rightColor, *rightColor, *leftColor);
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawCover
	//
	////////////////////////////////////////////////////////////////

	RectF Texture::drawCover(const RectF& rect, const ColorF& diffuse) const
	{
		return drawCover(rect, Anchor::Center, diffuse);
	}

	RectF Texture::drawCover(const RectF& rect, const Anchor anchor, const ColorF& diffuse) const
	{
		const Size baseSize = size();
		return detail::DrawTextureCover(*this, baseSize.x, baseSize.y, FloatRect{ 0, 0, 1, 1 }, rect, anchor, diffuse);
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawClipped
	//
	////////////////////////////////////////////////////////////////

	RectF Texture::drawClipped(const double x, const double y, const RectF& clipRect, const ColorF& diffuse) const
	{
		const Size size = SIV3D_ENGINE(Texture)->getSize(m_handle->id());
		return detail::DrawTextureClipped(*this, x, y, size.x, size.y, FloatRect{ 0, 0, 1, 1 }, clipRect, diffuse);
	}

	RectF Texture::drawClipped(const Vec2& pos, const RectF& clipRect, const ColorF& diffuse) const
	{
		return drawClipped(pos.x, pos.y, clipRect, diffuse);
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawAtClipped
	//
	////////////////////////////////////////////////////////////////

	RectF Texture::drawAtClipped(const double x, const double y, const RectF& clipRect, const ColorF& diffuse) const
	{
		const Size size = SIV3D_ENGINE(Texture)->getSize(m_handle->id());
		return detail::DrawTextureClipped(*this, (x - size.x * 0.5), (y - size.y * 0.5),
			size.x, size.y, FloatRect{ 0, 0, 1, 1 }, clipRect, diffuse);
	}

	RectF Texture::drawAtClipped(const Vec2& pos, const RectF& clipRect, const ColorF& diffuse) const
	{
		return drawAtClipped(pos.x, pos.y, clipRect, diffuse);
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator ()
	//
	////////////////////////////////////////////////////////////////

	TextureRegion Texture::operator ()(const double x, const double y, const double size) const
	{
		return operator()(x, y, size, size);
	}

	TextureRegion Texture::operator ()(const double x, const double y, const double w, const double h) const
	{
		const Size size = SIV3D_ENGINE(Texture)->getSize(m_handle->id());
		const double invSizeX = (1.0 / size.x);
		const double invSizeY = (1.0 / size.y);
		return{
			*this,
			static_cast<float>(x * invSizeX),
			static_cast<float>(y * invSizeY),
			static_cast<float>((x + w) * invSizeX),
			static_cast<float>((y + h) * invSizeY),
			w,
			h
		};
	}

	TextureRegion Texture::operator ()(const Vec2& xy, const double w, const double h) const
	{
		return operator()(xy.x, xy.y, w, h);
	}

	TextureRegion Texture::operator ()(const double x, const double y, const SizeF& size) const
	{
		return operator()(x, y, size.x, size.y);
	}

	TextureRegion Texture::operator ()(const Vec2& xy, const double size) const
	{
		return operator()(xy.x, xy.y, size, size);
	}

	TextureRegion Texture::operator ()(const Vec2& xy, const SizeF& size) const
	{
		return operator()(xy.x, xy.y, size.x, size.y);
	}

	TextureRegion Texture::operator ()(const RectF& rect) const
	{
		return operator()(rect.pos.x, rect.pos.y, rect.size.x, rect.size.y);
	}

	////////////////////////////////////////////////////////////////
	//
	//	uv
	//
	////////////////////////////////////////////////////////////////

	TextureRegion Texture::uv(const double u, const double v, const double w, const double h) const
	{
		const Size size = SIV3D_ENGINE(Texture)->getSize(m_handle->id());

		return{
			*this,
			static_cast<float>(u),
			static_cast<float>(v),
			static_cast<float>(u + w),
			static_cast<float>(v + h),
			(size.x * w),
			(size.y * h)
		};
	}

	TextureRegion Texture::uv(const double u, const double v, const double uvSize) const
	{
		return uv(u, v, uvSize, uvSize);
	}

	TextureRegion Texture::uv(const RectF& rect) const
	{
		return uv(rect.x, rect.y, rect.w, rect.h);
	}

	////////////////////////////////////////////////////////////////
	//
	//	mirrored
	//
	////////////////////////////////////////////////////////////////

	TextureRegion Texture::mirrored() const
	{
		return{ *this, FloatRect{ 1.0f, 0.0f, 0.0f, 1.0f }, size() };
	}

	TextureRegion Texture::mirrored(const bool doMirror) const
	{
		if (doMirror)
		{
			return mirrored();
		}
		else
		{
			return{ *this };
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	flipped
	//
	////////////////////////////////////////////////////////////////

	TextureRegion Texture::flipped() const
	{
		return{ *this, FloatRect{ 0.0f, 1.0f, 1.0f, 0.0f }, size() };
	}

	TextureRegion Texture::flipped(const bool doFlip) const
	{
		if (doFlip)
		{
			return flipped();
		}
		else
		{
			return{ *this };
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	scaled
	//
	////////////////////////////////////////////////////////////////

	TextureRegion Texture::scaled(const double s) const
	{
		return scaled(s, s);
	}

	TextureRegion Texture::scaled(const double xs, const double ys) const
	{
		const Size size = SIV3D_ENGINE(Texture)->getSize(m_handle->id());

		return{ *this, (size.x * xs), (size.y * ys) };
	}

	TextureRegion Texture::scaled(const SizeF s) const
	{
		return scaled(s.x, s.y);
	}

	////////////////////////////////////////////////////////////////
	//
	//	resized
	//
	////////////////////////////////////////////////////////////////

	TextureRegion Texture::resized(const double size) const
	{
		const Size baseSize = SIV3D_ENGINE(Texture)->getSize(m_handle->id());
		const double scale = (size / Max(baseSize.x, baseSize.y));
		return{ *this, (baseSize.x * scale), (baseSize.y * scale) };
	}

	TextureRegion Texture::resized(const double width, const double height) const
	{
		return{ *this, width, height };
	}

	TextureRegion Texture::resized(const SizeF size) const
	{
		return resized(size.x, size.y);
	}

	////////////////////////////////////////////////////////////////
	//
	//	repeated
	//
	////////////////////////////////////////////////////////////////

	TextureRegion Texture::repeated(const double repeat) const
	{
		return repeated(repeat, repeat);
	}

	TextureRegion Texture::repeated(const double xRepeat, const double yRepeat) const
	{
		const Size baseSize = SIV3D_ENGINE(Texture)->getSize(m_handle->id());

		return{
			*this,
			0.0f,
			0.0f,
			static_cast<float>(xRepeat),
			static_cast<float>(yRepeat),
			(baseSize.x * xRepeat),
			(baseSize.y * yRepeat)
		};
	}

	TextureRegion Texture::repeated(const SizeF repeat) const
	{
		return repeated(repeat.x, repeat.y);
	}

	////////////////////////////////////////////////////////////////
	//
	//	mapped
	//
	////////////////////////////////////////////////////////////////

	TextureRegion Texture::mapped(const double size) const
	{
		return mapped(size, size);
	}

	TextureRegion Texture::mapped(const double width, const double height) const
	{
		const Size baseSize = SIV3D_ENGINE(Texture)->getSize(m_handle->id());

		return{
			*this,
			0.0f,
			0.0f,
			static_cast<float>(width / baseSize.x),
			static_cast<float>(height / baseSize.y),
			width,
			height
		};
	}

	TextureRegion Texture::mapped(const SizeF size) const
	{
		return mapped(size.x, size.y);
	}

	////////////////////////////////////////////////////////////////
	//
	//	fitted
	//
	////////////////////////////////////////////////////////////////

	TextureRegion Texture::fitted(const double size, const AllowUpscaling allowUpscaling) const
	{
		return fitted(size, size, allowUpscaling);
	}

	TextureRegion Texture::fitted(double width, double height, const AllowUpscaling allowUpscaling) const
	{
		const Size baseSize = SIV3D_ENGINE(Texture)->getSize(m_handle->id());

		if (not allowUpscaling)
		{
			width	= Min<double>(width, baseSize.x);
			height	= Min<double>(height, baseSize.y);
		}

		// どれだけの倍率で拡大縮小するか
		double ws = (width / baseSize.x);
		double hs = (height / baseSize.y);
		double targetWidth, targetHeight;

		if (ws < hs)
		{
			targetWidth		= width;
			targetHeight	= (baseSize.y * ws);
		}
		else
		{
			targetWidth		= (baseSize.x * hs);
			targetHeight	= height;
		}

		return{ *this, targetWidth, targetHeight };
	}

	TextureRegion Texture::fitted(const SizeF& size, const AllowUpscaling allowUpscaling) const
	{
		return fitted(size.x, size.y, allowUpscaling);
	}

	////////////////////////////////////////////////////////////////
	//
	//	rotated
	//
	////////////////////////////////////////////////////////////////

	TexturedQuad Texture::rotated(const double angle) const
	{
		const Size size = SIV3D_ENGINE(Texture)->getSize(m_handle->id());

		return{
			*this,
			0.0f, 0.0f, 1.0f, 1.0f,
			Rect{ size }.rotated(angle),
			Float2{ (size.x * 0.5f), (size.y * 0.5f) }
		};
	}

	////////////////////////////////////////////////////////////////
	//
	//	rotatedAt
	//
	////////////////////////////////////////////////////////////////

	TexturedQuad Texture::rotatedAt(const double x, const double y, const double angle) const
	{
		const Size baseSize = SIV3D_ENGINE(Texture)->getSize(m_handle->id());

		return{
			*this,
			0.0f, 0.0f, 1.0f, 1.0f,
			Rect{ baseSize }.rotatedAt(x, y, angle),
			Float2{ x, y }
		};
	}

	TexturedQuad Texture::rotatedAt(const Vec2& pos, const double angle) const
	{
		return rotatedAt(pos.x, pos.y, angle);
	}

	////////////////////////////////////////////////////////////////
	//
	//	rounded
	//
	////////////////////////////////////////////////////////////////

	TexturedRoundRect Texture::rounded(const double r) const
	{
		const Size baseSize = SIV3D_ENGINE(Texture)->getSize(m_handle->id());
		const double round = Min(Abs(r), (Min(baseSize.x, baseSize.y) * 0.5));

		return{
			*this,
			0.0f, 0.0f, 1.0f, 1.0f,
			RoundRect{ 0, 0, baseSize, round }
		};
	}

	TexturedRoundRect Texture::rounded(const double x, const double y, const double w, const double h, const double r) const
	{
		const Size baseSize = SIV3D_ENGINE(Texture)->getSize(m_handle->id());
		const double round = Min(Abs(r), (Min(Abs(w), Abs(h)) * 0.5));

		return{
			*this,
			static_cast<float>(x / baseSize.x), static_cast<float>(y / baseSize.y),
			static_cast<float>((x + w) / baseSize.x), static_cast<float>((y + h) / baseSize.y),
			RoundRect{ 0, 0, w, h, round }
		};
	}

	////////////////////////////////////////////////////////////////
	//
	//	getD3D11Texture2D
	//
	////////////////////////////////////////////////////////////////

# if SIV3D_PLATFORM(WINDOWS)

	ID3D11Texture2D* Texture::getD3D11Texture2D()
	{
		if (auto p = dynamic_cast<CTexture_D3D11*>(SIV3D_ENGINE(Texture)))
		{
			return p->getTexture(m_handle->id());
		}
		else
		{
			return nullptr;
		}
	}

# endif

	////////////////////////////////////////////////////////////////
	//
	//	CreateR8_Unorm
	//
	////////////////////////////////////////////////////////////////

	Texture Texture::CreateR8_Unorm(const Size& size, const ColorF& color, const TextureDesc desc)
	{
		const size_t width = ((size.x + 3) & ~3);
		const size_t height = size.y;
		const Grid<uint8> padded(width, height, color.toR8_Unorm());

		return Texture{ size, std::as_bytes(std::span{ padded }), TextureFormat::R8_Unorm, desc };
	}

	Texture Texture::CreateR8_Unorm(const Grid<uint8>& image, const TextureDesc desc)
	{
		if ((image.width()) % 4 == 0)
		{
			return Texture{ image.size(), std::as_bytes(std::span{ image }), TextureFormat::R8_Unorm, desc };
		}
		else
		{
			const size_t width = ((image.width() + 3) & ~3);
			const size_t height = image.height();
			Grid<uint8> padded(width, height);
			
			for (size_t y = 0; y < height; ++y)
			{
				std::memcpy(padded[y], image[y], image.width());
			}

			return Texture{ image.size(), std::as_bytes(std::span{ padded }), TextureFormat::R8_Unorm, desc };
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	CreateR8G8_Unorm
	//
	////////////////////////////////////////////////////////////////

	Texture Texture::CreateR8G8_Unorm(const Size& size, const ColorF& color, const TextureDesc desc)
	{
		const size_t width = ((size.x + 1) & ~1);
		const size_t height = size.y;
		const Grid<uint16> padded(width, height, color.toR8G8_Unorm());

		return Texture{ size, std::as_bytes(std::span{ padded }), TextureFormat::R8G8_Unorm, desc };
	}

	Texture Texture::CreateR8G8_Unorm(const Grid<uint16>& image, const TextureDesc desc)
	{
		if ((image.width()) % 2 == 0)
		{
			return Texture{ image.size(), std::as_bytes(std::span{ image }), TextureFormat::R8G8_Unorm, desc };
		}
		else
		{
			const size_t width = ((image.width() + 1) & ~1);
			const size_t height = image.height();
			Grid<uint16> padded(width, height);
			
			for (size_t y = 0; y < height; ++y)
			{
				std::memcpy(padded[y], image[y], image.width() * sizeof(uint16));
			}
			
			return Texture{ image.size(), std::as_bytes(std::span{ padded }), TextureFormat::R8G8_Unorm, desc };
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	CreateR16_Float
	//
	////////////////////////////////////////////////////////////////

	Texture Texture::CreateR16_Float(const Size& size, const ColorF& color, const TextureDesc desc)
	{
		const size_t width = ((size.x + 1) & ~1);
		const size_t height = size.y;
		const Grid<HalfFloat> padded(width, height, color.toR16_Float());
		
		return Texture{ size, std::as_bytes(std::span{ padded }), TextureFormat::R16_Float, desc };
	}

	Texture Texture::CreateR16_Float(const Grid<HalfFloat>& image, const TextureDesc desc)
	{
		if ((image.width()) % 2 == 0)
		{
			return Texture{ image.size(), std::as_bytes(std::span{ image }), TextureFormat::R16_Float, desc };
		}
		else
		{
			const size_t width = ((image.width() + 1) & ~1);
			const size_t height = image.height();
			Grid<HalfFloat> padded(width, height);

			for (size_t y = 0; y < height; ++y)
			{
				std::memcpy(padded[y], image[y], image.width() * sizeof(HalfFloat));
			}

			return Texture{ image.size(), std::as_bytes(std::span{ padded }), TextureFormat::R16_Float, desc };
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	CreateR8G8B8A8_Unorm
	//
	////////////////////////////////////////////////////////////////

	Texture Texture::CreateR8G8B8A8_Unorm(const Size& size, const ColorF& color, const TextureDesc desc)
	{
		const Grid<Color> image(size, color.toR8G8B8A8_Unorm());
		return Texture{ size, std::as_bytes(std::span{ image }), TextureFormat::R8G8B8A8_Unorm, desc };
	}

	Texture Texture::CreateR8G8B8A8_Unorm(const Grid<Color>& image, const TextureDesc desc)
	{
		return Texture{ image.size(), std::as_bytes(std::span{ image }), TextureFormat::R8G8B8A8_Unorm, desc };
	}

	////////////////////////////////////////////////////////////////
	//
	//	CreateR8G8B8A8_Unorm_SRGB
	//
	////////////////////////////////////////////////////////////////

	Texture Texture::CreateR8G8B8A8_Unorm_SRGB(const Size& size, const ColorF& color, const TextureDesc desc)
	{
		const Grid<Color> image(size, color.toR8G8B8A8_Unorm());
		return Texture{ size, std::as_bytes(std::span{ image }), TextureFormat::R8G8B8A8_Unorm_SRGB, desc };
	}

	Texture Texture::CreateR8G8B8A8_Unorm_SRGB(const Grid<Color>& image, const TextureDesc desc)
	{
		return Texture{ image.size(), std::as_bytes(std::span{ image }), TextureFormat::R8G8B8A8_Unorm_SRGB, desc };
	}

	////////////////////////////////////////////////////////////////
	//
	//	CreateR16G16_Unorm
	//
	////////////////////////////////////////////////////////////////

	Texture Texture::CreateR16G16_Unorm(const Size& size, const ColorF& color, const TextureDesc desc)
	{
		const Grid<uint32> image(size, color.toR16G16_Unorm());
		return Texture{ size, std::as_bytes(std::span{ image }), TextureFormat::R16G16_Unorm, desc };
	}

	Texture Texture::CreateR16G16_Unorm(const Grid<uint32>& image, const TextureDesc desc)
	{
		return Texture{ image.size(), std::as_bytes(std::span{ image }), TextureFormat::R16G16_Unorm, desc };
	}

	////////////////////////////////////////////////////////////////
	//
	//	CreateR16G16_Float
	//
	////////////////////////////////////////////////////////////////

	Texture Texture::CreateR16G16_Float(const Size& size, const ColorF& color, const TextureDesc desc)
	{
		const Grid<uint32> image(size, color.toR16G16_Float());
		return Texture{ size, std::as_bytes(std::span{ image }), TextureFormat::R16G16_Float, desc };
	}

	Texture Texture::CreateR16G16_Float(const Grid<uint32>& image, const TextureDesc desc)
	{
		return Texture{ image.size(), std::as_bytes(std::span{ image }), TextureFormat::R16G16_Float, desc };
	}

	////////////////////////////////////////////////////////////////
	//
	//	CreateR32_Float
	//
	////////////////////////////////////////////////////////////////

	Texture Texture::CreateR32_Float(const Size& size, const ColorF& color, const TextureDesc desc)
	{
		const Grid<float> image(size, color.toR32_Float());
		return Texture{ size, std::as_bytes(std::span{ image }), TextureFormat::R32_Float, desc };
	}

	Texture Texture::CreateR32_Float(const Grid<float>& image, const TextureDesc desc)
	{
		return Texture{ image.size(), std::as_bytes(std::span{ image }), TextureFormat::R32_Float, desc };
	}

	////////////////////////////////////////////////////////////////
	//
	//	CreateR10G10B10A2_Unorm
	//
	////////////////////////////////////////////////////////////////

	Texture Texture::CreateR10G10B10A2_Unorm(const Size& size, const ColorF& color, const TextureDesc desc)
	{
		const Grid<uint32> image(size, color.toR10G10B10A2_Unorm());
		return Texture{ size, std::as_bytes(std::span{ image }), TextureFormat::R10G10B10A2_Unorm, desc };
	}

	Texture Texture::CreateR10G10B10A2_Unorm(const Grid<uint32>& image, const TextureDesc desc)
	{
		return Texture{ image.size(), std::as_bytes(std::span{ image }), TextureFormat::R10G10B10A2_Unorm, desc };
	}

	////////////////////////////////////////////////////////////////
	//
	//	CreateR11G11B10_UFloat
	//
	////////////////////////////////////////////////////////////////

	Texture Texture::CreateR11G11B10_UFloat(const Size& size, const ColorF& color, const TextureDesc desc)
	{
		const Grid<uint32> image(size, color.toR11G11B10_UFloat());
		return Texture{ size,std::as_bytes(std::span{ image }), TextureFormat::R11G11B10_UFloat, desc };
	}

	Texture Texture::CreateR11G11B10_UFloat(const Grid<uint32>& image, const TextureDesc desc)
	{
		return Texture{ image.size(), std::as_bytes(std::span{ image }), TextureFormat::R11G11B10_UFloat, desc };
	}

	////////////////////////////////////////////////////////////////
	//
	//	CreateR16G16B16A16_Float
	//
	////////////////////////////////////////////////////////////////

	Texture Texture::CreateR16G16B16A16_Float(const Size& size, const ColorF& color, const TextureDesc desc)
	{
		const Grid<uint64> image(size, color.toR16G16B16A16_Float());
		return Texture{ size, std::as_bytes(std::span{ image }), TextureFormat::R16G16B16A16_Float, desc };
	}

	Texture Texture::CreateR16G16B16A16_Float(const Grid<uint64>& image, const TextureDesc desc)
	{
		return Texture{ image.size(), std::as_bytes(std::span{ image }), TextureFormat::R16G16B16A16_Float, desc };
	}

	////////////////////////////////////////////////////////////////
	//
	//	CreateR32G32_Float
	//
	////////////////////////////////////////////////////////////////

	Texture Texture::CreateR32G32_Float(const Size& size, const ColorF& color, const TextureDesc desc)
	{
		const Grid<Float2> image(size, color.toR32G32_Float());
		return Texture{ size, std::as_bytes(std::span{ image }), TextureFormat::R32G32_Float, desc };
	}

	Texture Texture::CreateR32G32_Float(const Grid<Float2>& image, const TextureDesc desc)
	{
		return Texture{ image.size(), std::as_bytes(std::span{ image }), TextureFormat::R32G32_Float, desc };
	}

	////////////////////////////////////////////////////////////////
	//
	//	CreateR32G32B32A32_Float
	//
	////////////////////////////////////////////////////////////////

	Texture Texture::CreateR32G32B32A32_Float(const Size& size, const ColorF& color, const TextureDesc desc)
	{
		const Grid<Float4> image(size, color.toR32G32B32A32_Float());
		return Texture{ size, std::as_bytes(std::span{ image }), TextureFormat::R32G32B32A32_Float, desc };
	}

	Texture Texture::CreateR32G32B32A32_Float(const Grid<Float4>& image, const TextureDesc desc)
	{
		return Texture{ image.size(), std::as_bytes(std::span{ image }), TextureFormat::R32G32B32A32_Float, desc };
	}
}

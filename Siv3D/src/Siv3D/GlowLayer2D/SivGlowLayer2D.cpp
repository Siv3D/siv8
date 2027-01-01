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

# include <Siv3D/GlowLayer2D.hpp>
# include <Siv3D/Error.hpp>
# include <Siv3D/RenderTextureOps.hpp>
# include <Siv3D/ScopedRenderTarget2D.hpp>
# include <Siv3D/ScopeExit.hpp>
# include <Siv3D/TextureRegion.hpp>
# include <Siv3D/Renderer2D/ScopedLayerState.hpp>
# include <Siv3D/RenderTextureOps/TextureProcessing.hpp>
# include <cmath>

namespace s3d
{
	namespace
	{
		constexpr TextureFormat GlowFormat = TextureFormat::R16G16B16A16_Float;
	}

	class GlowLayer2D::GlowLayer2DDetail
	{
	public:

		Size size{ 0, 0 };
		const GlowQuality quality;
		ColorRenderTarget source;
		RenderTexture blurred;
		RenderTextureOps::Workspace work;
		Mat3x2 transform;
		double cachedRadius = -1;
		double blurWeight = 1;
		bool rendering = false;
		bool ready = false;

		GlowLayer2DDetail(const Size logicalSize, const GlowQuality glowQuality)
			: quality{ glowQuality }
		{
			if (not ((0 < quality.resolutionScale) && (quality.resolutionScale <= 1)))
			{
				throw Error{ U"GlowLayer2D: resolutionScale must be in (0, 1]" };
			}
			resize(logicalSize);
		}

		void resize(const Size logicalSize)
		{
			if ((logicalSize.x <= 0) || (logicalSize.y <= 0))
			{
				throw Error{ U"GlowLayer2D: size must be positive" };
			}
			if (size == logicalSize)
			{
				return;
			}

			const double scale = quality.resolutionScale;
			const Size pixels{ static_cast<int32>(std::ceil(logicalSize.x * scale)),
				static_cast<int32>(std::ceil(logicalSize.y * scale)) };
			if ((not source) || (source.size() != pixels))
			{
				ColorRenderTarget next = (quality.samples == MSAASampleCount::NoMSAA)
					? ColorRenderTarget{ RenderTexture{ pixels, GlowFormat } }
					: ColorRenderTarget{ MSRenderTexture{ pixels, quality.samples, GlowFormat } };
				if (not next)
				{
					throw Error{ U"GlowLayer2D: failed to create the light source target" };
				}
				const Size blurSize = quality.halfResolutionGlow
					? Size{ (pixels.x + 1) / 2, (pixels.y + 1) / 2 } : pixels;
				RenderTexture output{ blurSize, GlowFormat };
				if (not output)
				{
					throw Error{ U"GlowLayer2D: failed to create the blur target" };
				}
				source = std::move(next);
				blurred = std::move(output);
			}
			size = logicalSize;
			transform = Mat3x2::Scale((static_cast<double>(pixels.x) / size.x), (static_cast<double>(pixels.y) / size.y));
			ready = false;
		}

		void render(const FunctionRef<void()> paint)
		{
			rendering = true;
			const ScopeExit finish{ [&]() noexcept { rendering = false; } };
			ready = false;
			cachedRadius = -1;
			{
				const ScopedRenderTarget2D target{ source };
				const detail::ScopedLayerCapture capture{ BlendState::Default2D, transform };
				source.clear(ColorF{ 0, 0 });
				paint();
			}
			// Exiting the private target flushes its draws before resolve.
			if (quality.samples != MSAASampleCount::NoMSAA)
			{
				source.resolve();
			}
			ready = true;
		}

		void draw(const double radius, const double intensity, const bool includeSource)
		{
			if (not ((0 <= radius) && (radius <= 256) && (0 <= intensity)))
			{
				throw Error{ U"GlowLayer2D: radius must be in [0, 256] and intensity must be non-negative" };
			}
			if ((not ready) || ((not includeSource) && (intensity == 0)))
			{
				return;
			}

			const Texture light = source.getTexture();
			const bool blur = ((0 < intensity) && (0 < radius));
			if (blur && (radius != cachedRadius))
			{
				cachedRadius = -1;
				const double scaledRadius = (radius * quality.resolutionScale);
				if (quality.halfResolutionGlow)
				{
					blurWeight = RenderTextureOps::Internal::DualKawaseBlurHalf(light, blurred, scaledRadius, work);
				}
				else
				{
					RenderTextureOps::DualKawaseBlur(light, blurred, scaledRadius, work);
				}
				cachedRadius = radius;
			}

			// RGB already contains coverage. The light target's alpha can remain zero.
			const detail::ScopedLayerState state{ BlendState::Additive };
			const double glow = blur ? (intensity * blurWeight) : 0.0;
			const double sharp = ((includeSource ? 1.0 : 0.0) + (intensity - glow));
			if (0 < sharp)
			{
				light.resized(size).draw(ColorF{ sharp });
			}
			if (0 < glow)
			{
				blurred.resized(size).draw(ColorF{ glow });
			}
		}
	};

	GlowLayer2D::GlowLayer2D(const Size size, const GlowQuality quality)
		: pImpl{ std::make_unique<GlowLayer2DDetail>(size, quality) } {}

	GlowLayer2D::GlowLayer2D(const Size size, const double resolutionScale, const MSAASampleCount samples)
		: GlowLayer2D{ size, GlowQuality{ resolutionScale, samples, false } } {}

	GlowLayer2D::GlowLayer2D(GlowLayer2D&& other) noexcept = default;

	GlowLayer2D& GlowLayer2D::operator =(GlowLayer2D&& other) noexcept = default;

	GlowLayer2D::~GlowLayer2D() = default;

	Size GlowLayer2D::size() const noexcept
	{
		return pImpl ? pImpl->size : Size{ 0, 0 };
	}

	GlowQuality GlowLayer2D::quality() const noexcept
	{
		return pImpl ? pImpl->quality : GlowQuality::Balanced;
	}

	void GlowLayer2D::resize(const Size size)
	{
		layer().resize(size);
	}

	GlowLayer2D& GlowLayer2D::render(const FunctionRef<void()> paint)
	{
		layer().render(paint);
		return *this;
	}

	const GlowLayer2D& GlowLayer2D::draw(const double radius, const double intensity) const
	{
		layer().draw(radius, intensity, true);
		return *this;
	}

	const GlowLayer2D& GlowLayer2D::drawGlow(const double radius, const double intensity) const
	{
		layer().draw(radius, intensity, false);
		return *this;
	}

	GlowLayer2D::GlowLayer2DDetail& GlowLayer2D::layer() const
	{
		if ((not pImpl) || pImpl->rendering)
		{
			throw Error{ U"GlowLayer2D: layer has been moved from or is already rendering" };
		}
		return *pImpl;
	}
}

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
# include <Siv3D/Graphics2D.hpp>
# include <Siv3D/RenderTextureOps.hpp>
# include <Siv3D/ScopedColorAdd2D.hpp>
# include <Siv3D/ScopedColorMul2D.hpp>
# include <Siv3D/ScopedQuadWarp2D.hpp>
# include <Siv3D/ScopedRenderStates2D.hpp>
# include <Siv3D/ScopedRenderTarget2D.hpp>
# include <Siv3D/ScopedScissorRect2D.hpp>
# include <Siv3D/ScopeExit.hpp>
# include <Siv3D/TextureRegion.hpp>
# include <Siv3D/Transformer2D.hpp>
# include <cmath>

namespace s3d
{
	namespace
	{
		constexpr TextureFormat GlowFormat = TextureFormat::R16G16B16A16_Float;

		// Keep slot 0 and the optional shaders on the stack, without constructing empty shader assets.
		struct ScopedGlowState
		{
			const ScopedColorAdd2D colorAdd{ 0.0, ScopedColorAdd2D::Target::Set };
			const ScopedRenderStates2D states;
			const SamplerState sampler = Graphics2D::GetPSSamplerState();
			const Optional<VertexShader> vs = Graphics2D::GetCustomVertexShader();
			const Optional<PixelShader> ps = Graphics2D::GetCustomPixelShader();

			explicit ScopedGlowState(const BlendState& blend)
				: states{ blend, RasterizerState::Default2D }
			{
				Graphics2D::Internal::SetPSSamplerState(0, SamplerState::ClampLinear);
				if (vs) { Graphics2D::Internal::SetCustomVertexShader(none); }
				if (ps) { Graphics2D::Internal::SetCustomPixelShader(none); }
			}

			~ScopedGlowState()
			{
				if (ps) { Graphics2D::Internal::SetCustomPixelShader(ps); }
				if (vs) { Graphics2D::Internal::SetCustomVertexShader(vs); }
				Graphics2D::Internal::SetPSSamplerState(0, sampler);
			}
		};
	}

	class GlowLayer2D::GlowLayer2DDetail
	{
	public:

		Size size{ 0, 0 };
		const double scale;
		const MSAASampleCount samples;
		ColorRenderTarget source;
		RenderTexture blurred;
		RenderTextureOps::Workspace work;
		Mat3x2 transform;
		double cachedRadius = -1;
		bool rendering = false;
		bool ready = false;

		GlowLayer2DDetail(const Size logicalSize, const double resolutionScale, const MSAASampleCount sampleCount)
			: scale{ resolutionScale }
			, samples{ sampleCount }
		{
			if (not ((0 < scale) && (scale <= 1)))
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

			const Size pixels{ static_cast<int32>(std::ceil(logicalSize.x * scale)),
				static_cast<int32>(std::ceil(logicalSize.y * scale)) };
			if ((not source) || (source.size() != pixels))
			{
				ColorRenderTarget next = (samples == MSAASampleCount::NoMSAA)
					? ColorRenderTarget{ RenderTexture{ pixels, GlowFormat } }
					: ColorRenderTarget{ MSRenderTexture{ pixels, samples, GlowFormat } };
				if (not next)
				{
					throw Error{ U"GlowLayer2D: failed to create the light source target" };
				}
				RenderTexture output{ pixels, GlowFormat };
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
				const ScopedGlowState state{ BlendState::Default2D };
				const Transformer2D local{ Mat3x2::Identity(), Transformer2D::Target::SetLocal };
				const Transformer2D camera{ transform, Transformer2D::Target::SetCamera };
				const ScopedQuadWarp2D warp{ Mat3x3::Identity(), ScopedQuadWarp2D::Target::Set };
				const ScopedColorMul2D mul{ 1.0, ScopedColorMul2D::Target::Set };
				const ScopedScissorRect2D scissor{ none };
				source.clear(ColorF{ 0, 0 });
				paint();
			}
			// Exiting the private target flushes its draws before resolve.
			if (samples != MSAASampleCount::NoMSAA)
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
				RenderTextureOps::DualKawaseBlur(light, blurred, (radius * scale), work);
				cachedRadius = radius;
			}

			// RGB already contains coverage. The light target's alpha can remain zero.
			const ScopedGlowState state{ BlendState::Additive };
			if (blur)
			{
				if (includeSource)
				{
					light.resized(size).draw();
				}
				blurred.resized(size).draw(ColorF{ intensity });
			}
			else
			{
				light.resized(size).draw(ColorF{ intensity + (includeSource ? 1.0 : 0.0) });
			}
		}
	};

	GlowLayer2D::GlowLayer2D(const Size size, const double resolutionScale, const MSAASampleCount samples)
		: pImpl{ std::make_unique<GlowLayer2DDetail>(size, resolutionScale, samples) } {}

	GlowLayer2D::GlowLayer2D(GlowLayer2D&& other) noexcept = default;

	GlowLayer2D& GlowLayer2D::operator =(GlowLayer2D&& other) noexcept = default;

	GlowLayer2D::~GlowLayer2D() = default;

	Size GlowLayer2D::size() const noexcept
	{
		return pImpl ? pImpl->size : Size{ 0, 0 };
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

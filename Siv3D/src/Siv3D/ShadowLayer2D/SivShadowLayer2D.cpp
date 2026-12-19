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

# include <Siv3D/ShadowLayer2D.hpp>
# include <Siv3D/Error.hpp>
# include <Siv3D/FormatData.hpp>
# include <Siv3D/Renderer2D/ScopedLayerState.hpp>
# include <Siv3D/RenderTextureOps.hpp>
# include <Siv3D/ScopedRenderTarget2D.hpp>
# include <Siv3D/ScopedViewport2D.hpp>
# include <Siv3D/ScopeExit.hpp>
# include <Siv3D/TextureRegion.hpp>
# include <algorithm>
# include <cmath>

namespace s3d
{
	namespace
	{
		// Set to false to use the four-draw filter throughout Fast's wide-blur range.
		constexpr bool UseFastEightTap = true;

		// Default2D preserves destination alpha. A mask instead needs source-over coverage.
		constexpr BlendState CaptureBlend = BlendState::Default2D
			.sourceAlpha(BlendFactor::One).destinationAlpha(BlendFactor::OneMinusSourceAlpha);
		constexpr BlendState SumBlend = BlendState::Additive
			.sourceAlpha(BlendFactor::One).destinationAlpha(BlendFactor::One);

		enum class Filter
		{
			Direct,
			Shift,
			Box4,
			Box8,
			Gaussian,
		};

		struct ShadowPlan
		{
			Filter filter;
			double pitch = 1.0; // Logical pixels per mask texel
			int32 reduction = 1; // Mask texels per output texel along each axis
			double parameter = 0.0; // Sample offset, outer weight or Gaussian sigma

			[[nodiscard]]
			Size outputSize(const Size size) const noexcept
			{
				const double step = (pitch * reduction);
				return{ static_cast<int32>(std::ceil(size.x / step)), static_cast<int32>(std::ceil(size.y / step)) };
			}
		};

		[[nodiscard]]
		ShadowPlan FastPlan(const double blur) noexcept
		{
			if (blur < 6)
			{
				// Two opposing fractional translations give a centered 3-tap kernel
				// with side weights t*(1-t) at integer placement.
				const double w = std::exp(-18.0 / (blur * blur));
				const double side = std::min(0.25, w / (1 + 2 * w));
				return{ Filter::Shift, 1, 1, (0.5 - std::sqrt(0.25 - side)) };
			}

			double pitch = 1;
			if constexpr (UseFastEightTap)
			{
				while ((16 * pitch) <= blur)
				{
					pitch *= 2;
				}
			}
			else
			{
				// Smaller pitch steps replace the 8-wide kernel without additional passes.
				for (const double step : { 1.5, 2.0, 3.0, 4.5, 6.0, 9.0, 12.0, 18.0, 24.0 })
				{
					if (blur < (6.25 * step))
					{
						break;
					}
					pitch = step;
				}
			}

			// u = 1 is the uniform 4x4 box, including reconstruction variance.
			const double u = (blur / (8 * pitch));
			if constexpr (UseFastEightTap)
			{
				if (1 < u)
				{
					// Broaden the same mask with an outer pair of bilinear taps.
					// Match the output pitch before the next change of input grid.
					const int32 reduction = (blur < (12.5 * pitch)) ? 2 : 4;
					const double variance = (23.0 / 12 * u * u);
					const double weight = ((variance - 1.25 - (reduction * reduction / 6.0)) / 16);
					return{ Filter::Box8, pitch, reduction, std::clamp(weight, 0.0, 0.25) };
				}
			}
			return{ Filter::Box4, pitch, 2, ((23 * u * u + 1) / 24) };
		}

		[[nodiscard]]
		ShadowPlan MakePlan(const ShadowQuality quality, const double blur)
		{
			if (not ((0 <= blur) && (blur <= 192)))
			{
				throw Error{ U"ShadowLayer2D: blur must be in [0, 192]" };
			}
			if (blur < 1.5) // The neighboring Gaussian weights round to zero in an 8-bit mask.
			{
				return{ Filter::Direct };
			}
			if (quality == ShadowQuality::Fast)
			{
				return FastPlan(blur);
			}
			if (blur < 16)
			{
				return{ Filter::Gaussian, 1, 1, (blur / 6) };
			}

			// Subtract the estimated variance of coverage, reduction and reconstruction.
			const bool high = (quality == ShadowQuality::High);
			const double variance = (blur * blur / 36 - (high ? (11.0 / 12) : 0.75));
			return{ Filter::Gaussian, (high ? 1.0 : 2.0), (high ? 2 : 1), (std::sqrt(variance) * 0.5) };
		}

		[[nodiscard]]
		Size Grow(const Size capacity, const Size required, const Size logical, const bool fast) noexcept
		{
			if (capacity.x == 0)
			{
				return required;
			}
			const auto axis = [fast](const int32 old, const int32 needed, const int32 limit)
			{
				if (needed <= old)
				{
					return old;
				}
				const int32 extra = (fast ? needed : (needed / 4));
				return std::min((needed + extra), std::max(needed, limit));
			};
			return{ axis(capacity.x, required.x, logical.x), axis(capacity.y, required.y, logical.y) };
		}

		void Average(const ShadowPlan& plan, const Texture& input, const Size capacity,
			const RenderTexture& output, const Size extent)
		{
			const ScopedRenderTarget2D target{ output };
			const ScopedViewport2D viewport{ extent };
			const detail::ScopedLayerCapture capture{ BlendState::Opaque, Mat3x2::Identity(), SamplerState::BorderLinear };

			const Size source = (extent * plan.reduction);
			const double invW = (1.0 / capacity.x), invH = (1.0 / capacity.y);
			const auto sample = [&](const double x, const double y, const double weight)
			{
				const TextureRegion tap{ input, static_cast<float>(x * invW), static_cast<float>(y * invH),
					static_cast<float>((x + source.x) * invW), static_cast<float>((y + source.y) * invH), extent };
				tap.draw(ColorF{ 0, weight });
			};

			// Overwrite on the first draw. The remaining draws add coverage in the same pass.
			const double s = plan.parameter;
			if (plan.filter == Filter::Shift)
			{
				sample(-s, -s, 1);
				return;
			}
			if constexpr (UseFastEightTap)
			{
				if (plan.filter == Filter::Box8)
				{
					constexpr double offsets[] = { -3, -1, 1, 3 };
					const double weights[] = { s, (0.5 - s), (0.5 - s), s };
					sample(offsets[0], offsets[0], (s * s));
					const ScopedRenderStates2D add{ SumBlend };
					for (int32 y = 0; y < 4; ++y)
					{
						for (int32 x = (y == 0); x < 4; ++x)
						{
							sample(offsets[x], offsets[y], (weights[x] * weights[y]));
						}
					}
					return;
				}
			}
			sample(s, s, 0.25);
			const ScopedRenderStates2D add{ SumBlend };
			sample(-s, s, 0.25);
			sample(s, -s, 0.25);
			sample(-s, -s, 0.25);
		}
	}

	class ShadowLayer2D::ShadowLayer2DDetail
	{
	public:

		const Size size;
		const ShadowQuality quality;
		bool rendering = false;

		ShadowLayer2DDetail(const Size logicalSize, const ShadowQuality shadowQuality)
			: size{ logicalSize }
			, quality{ shadowQuality }
		{
			if ((size.x <= 0) || (size.y <= 0) || (16384 < size.x) || (16384 < size.y))
			{
				throw Error{ U"ShadowLayer2D: each dimension must be in [1, 16384]" };
			}
			if (ShadowQuality::High < quality)
			{
				throw Error{ U"ShadowLayer2D: invalid shadow quality" };
			}
		}

		void render(const double blur, const FunctionRef<void()> paint)
		{
			const ShadowPlan plan = MakePlan(quality, blur);
			rendering = true;
			const ScopeExit finish{ [&]() noexcept { rendering = false; } };
			m_shadow.reset();

			// Round the working rectangles, not the transform. An odd size must not
			// change the sample grid relative to the caller's coordinates.
			const Size extent = plan.outputSize(size);
			const Size maskSize = (extent * plan.reduction);
			ensureMask(maskSize);
			{
				const ScopedRenderTarget2D target{ m_mask };
				const ScopedViewport2D viewport{ maskSize };
				const detail::ScopedLayerCapture capture{ CaptureBlend, Mat3x2::Scale(1.0 / plan.pitch) };
				m_mask.clear(ColorF{ 0, 0 });
				paint();
			}
			// Leaving the target submits paint's draws before the MSAA resolve.
			m_mask.resolve();
			const Texture input = m_mask.getTexture();
			if (plan.filter == Filter::Direct)
			{
				m_shadow = input(Rect{ size });
				return;
			}

			ensureOutput(extent);
			if (plan.filter == Filter::Gaussian)
			{
				const Rect region{ extent };
				if (plan.reduction == 2)
				{
					RenderTextureOps::Downsample(input, Rect{ maskSize }, m_output, region, m_work);
					RenderTextureOps::GaussianBlur(m_output, region, m_output, region, plan.parameter, m_work);
				}
				else
				{
					RenderTextureOps::GaussianBlur(input, region, m_output, region, plan.parameter, m_work);
				}
			}
			else
			{
				Average(plan, input, m_maskCapacity, m_output, extent);
			}

			const double offset = (plan.filter == Filter::Shift) ? plan.parameter : 0.0;
			const double step = (plan.pitch * plan.reduction);
			m_shadow = m_output(offset, offset, (size.x / step), (size.y / step)).resized(size);
		}

		void draw(const Vec2& offset, const ColorF& color) const
		{
			if ((not m_shadow) || (color.a == 0))
			{
				return;
			}

			// Zero the original RGB. The standard texture shader adds tint times
			// the resulting alpha, including the caller's opacity exactly once.
			const Float4 mul = Graphics2D::GetColorMul();
			const Float3 tint{ (color.r * mul.x), (color.g * mul.y), (color.b * mul.z) };
			const detail::ScopedLayerState state{ BlendState::Default2D, (Graphics2D::GetColorAdd() + tint), SamplerState::BorderLinear };
			m_shadow->draw(offset, ColorF{ 0, color.a });
		}

	private:

		ColorRenderTarget m_mask;
		Size m_maskCapacity{ 0, 0 };
		RenderTexture m_output;
		Size m_outputCapacity{ 0, 0 };
		Size m_lastExtent{ 0, 0 };
		RenderTextureOps::Workspace m_work;
		Optional<TextureRegion> m_shadow;

		void ensureMask(const Size maskSize)
		{
			const bool fast = (quality == ShadowQuality::Fast);
			const Size capacity = Grow(m_maskCapacity, maskSize, size, fast);
			if (capacity == m_maskCapacity)
			{
				return;
			}

			ColorRenderTarget next = fast ? ColorRenderTarget{ RenderTexture{ capacity } }
				: ColorRenderTarget{ MSRenderTexture{ capacity, MSAASampleCount::X4MSAA } };
			if (not next)
			{
				throw Error{ U"ShadowLayer2D: failed to create the mask" };
			}
			m_mask = std::move(next);
			m_maskCapacity = capacity;
		}

		void ensureOutput(const Size extent)
		{
			const Size capacity = Grow(m_outputCapacity, extent, size, (quality == ShadowQuality::Fast));
			if (capacity != m_outputCapacity)
			{
				RenderTexture next{ capacity };
				if (not next)
				{
					throw Error{ U"ShadowLayer2D: failed to create the filtered mask" };
				}
				m_output = std::move(next);
				m_outputCapacity = capacity;
			}
			// Unused texels must agree with the transparent border of an exact fit.
			if ((capacity != extent) && (m_lastExtent != extent))
			{
				m_output.clear(ColorF{ 0, 0 });
			}
			m_lastExtent = extent;
		}
	};

	ShadowLayer2D::ShadowLayer2D(const Size size, const ShadowQuality quality)
		: pImpl{ std::make_unique<ShadowLayer2DDetail>(size, quality) } {}

	ShadowLayer2D::ShadowLayer2D(ShadowLayer2D&& other) noexcept = default;

	ShadowLayer2D& ShadowLayer2D::operator =(ShadowLayer2D&& other) noexcept = default;

	ShadowLayer2D::~ShadowLayer2D() = default;

	Size ShadowLayer2D::size() const noexcept
	{
		return pImpl ? pImpl->size : Size{ 0, 0 };
	}

	ShadowQuality ShadowLayer2D::quality() const noexcept
	{
		return pImpl ? pImpl->quality : ShadowQuality::Balanced;
	}

	void ShadowLayer2D::resize(const Size size)
	{
		if (layer().size != size)
		{
			pImpl = std::make_unique<ShadowLayer2DDetail>(size, pImpl->quality);
		}
	}

	ShadowLayer2D& ShadowLayer2D::render(const double blur, const FunctionRef<void()> paint)
	{
		layer().render(blur, paint);
		return *this;
	}

	const ShadowLayer2D& ShadowLayer2D::drawShadow(const Vec2& offset, const ColorF& color) const
	{
		layer().draw(offset, color);
		return *this;
	}

	ShadowLayer2D::ShadowLayer2DDetail& ShadowLayer2D::layer() const
	{
		if ((not pImpl) || pImpl->rendering)
		{
			throw Error{ U"ShadowLayer2D: layer has been moved from or is already rendering" };
		}
		return *pImpl;
	}

	void Formatter(FormatData& formatData, const ShadowQuality value)
	{
		switch (value)
		{
		case ShadowQuality::Fast:
			formatData.string.append(U"Fast");
			break;
		case ShadowQuality::Balanced:
			formatData.string.append(U"Balanced");
			break;
		case ShadowQuality::High:
			formatData.string.append(U"High");
			break;
		}
	}
}

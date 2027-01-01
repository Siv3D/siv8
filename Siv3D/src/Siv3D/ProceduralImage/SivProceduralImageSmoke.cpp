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

# include <bitset>
# include "SmokeField.hpp"

namespace s3d::ProceduralImage::inline v1::detail::smoke
{
	using Frames = std::bitset<Steps>;
	using Sequence = std::array<std::vector<uint16>, Steps>;

	[[nodiscard]]
	static Frames Required(Field::Time time)
	{
		Frames result;
		result.set(time.index);
		if (time.fraction != 0)
		{
			result.set(time.at(-1)).set(time.at(1)).set(time.at(2));
		}
		return result;
	}

	struct Shape
	{
		uint64 seed;
		float roughness, softness;

		explicit Shape(const SmokeOptions& options)
			: seed{ options.seed }
			, roughness{ static_cast<float>(std::clamp(options.roughness, 0.0, 1.0)) }
			, softness{ static_cast<float>(std::clamp(options.softness, 0.0, 1.0)) } {}

		[[nodiscard]]
		float distortion() const noexcept
		{
			// Preserve the reference at 0.6 and keep the grain multiplier positive.
			return (roughness <= 0.6f) ? (roughness / 0.6f) : (1.0f + 1.25f * (roughness - 0.6f));
		}

		bool operator ==(const Shape&) const = default;
	};

	// Zero outside the image. Transpose between the horizontal and vertical passes.
	static void Blur(Plane& image, Plane& scratch, Size size, int32 radiusX, int32 radiusY)
	{
		scratch.resize(image.size());
		for (const int32 radius : { radiusX, radiusY })
		{
			for (int32 y = 0; y < size.y; ++y)
			{
				const float* row = (image.data() + y * size.x);
				double sum = 0;
				for (int32 x = -radius; x < size.x; ++x)
				{
					if (x + radius < size.x)
					{
						sum += row[x + radius];
					}
					if (x > radius)
					{
						sum -= row[x - radius - 1];
					}
					if (x >= 0)
					{
						scratch[x * size.y + y] = static_cast<float>(sum / (2 * radius + 1));
					}
				}
			}
			image.swap(scratch);
			std::swap(size.x, size.y);
		}
	}

	// Apply edge softness before quantization and independently of color and density.
	static void Pack(Plane& raw, Plane& smooth, Plane& scratch, float softness, std::vector<uint16>& dst)
	{
		if (softness < 0.55f)
		{
			const float hard = (1.0f - softness / 0.55f);
			for (auto& x : raw)
			{
				x = Mix(x, Ramp(0.045f, 0.28f, x), hard);
			}
		}
		else if (softness > 0.55f)
		{
			const float amount = ((softness - 0.55f) / 0.45f);
			const int32 radius = (Resolution / 24);
			smooth = raw;
			Blur(smooth, scratch, { Resolution, Resolution }, radius, radius);
			Blur(smooth, scratch, { Resolution, Resolution }, radius, radius);
			for (int32 i = 0; i < Area; ++i)
			{
				raw[i] = Mix(raw[i], smooth[i], amount);
			}
		}
		dst.resize(Area);
		for (int32 i = 0; i < Area; ++i)
		{
			dst[i] = static_cast<uint16>(std::clamp(raw[i], 0.0f, 1.0f) * 65535.0f + 0.5f);
		}
	}

	class Distribution
	{
	public:

		explicit Distribution(const Shape& shape) : key{ shape } {}

		Shape key;
		Sequence round, swirl;

		void prepare(Frames puffs, Frames vortices)
		{
			puffs &= ~m_roundReady;
			vortices &= ~m_swirlReady;
			if (puffs.none() && vortices.none())
			{
				return;
			}

			m_raw.resize(Area);
			if (puffs.any())
			{
				if (!m_puff)
				{
					m_puff = std::make_unique<Puff>(key.seed);
				}
				for (int32 t = 0; t < Steps; ++t)
				{
					if (puffs[t])
					{
						m_puff->render(t, key.distortion(), m_raw.data());
						Pack(m_raw, m_smooth, m_scratch, key.softness, round[t]);
					}
				}
				m_roundReady |= puffs;
			}
			if (vortices.any())
			{
				// Always start at the same instant three cycles before frame zero.
				// A single frame can stop early, but must see the same history.
				Vortex solver{ key.seed, key.distortion() };
				for (int32 t = -3 * Steps; t < Steps; ++t)
				{
					solver.step(t);
					if ((t >= 0) && vortices[t])
					{
						solver.render(m_raw.data());
						Pack(m_raw, m_smooth, m_scratch, key.softness, swirl[t]);
						m_swirlReady.set(t);
						vortices.reset(t);
						if (vortices.none())
						{
							break;
						}
					}
				}
			}
		}

	private:

		Frames m_roundReady, m_swirlReady;
		std::unique_ptr<Puff> m_puff;
		Plane m_raw, m_smooth, m_scratch;
	};

	class Painter
	{
	public:

		void write(MutableImageView dst, const SmokeOptions& options, const Distribution& source)
		{
			// Keep the working set bounded by the simulation grid, even for very large views.
			const Size size{ std::min(dst.width(), Resolution), std::min(dst.height(), Resolution) };
			m_resampler.resize(size);
			const double blend = std::clamp(options.advection, 0.0, 1.0);
			const Field::Time time{ options.phase };
			if ((blend == 0.0) || (blend == 1.0))
			{
				sample(m_a, ((blend == 0.0) ? source.round : source.swirl), time, size);
			}
			else
			{
				sample(m_a, source.round, time, size);
				sample(m_b, source.swirl, time, size);
				combine(size, static_cast<float>(blend));
			}
			shade(dst, options, size);
		}

	private:

		Field::Resampler m_resampler;
		Plane m_a, m_b, m_prev, m_next, m_last;

		void sample(Plane& dest, const Sequence& data, Field::Time time, Size size)
		{
			const int32 count = (size.x * size.y);
			dest.resize(count);
			m_resampler.smoke(data[time.index].data(), dest.data());
			const float u = time.fraction;
			if (u == 0)
			{
				return;
			}

			m_prev.resize(count);
			m_next.resize(count);
			m_last.resize(count);
			m_resampler.smoke(data[time.at(-1)].data(), m_prev.data());
			m_resampler.smoke(data[time.at(1)].data(), m_next.data());
			m_resampler.smoke(data[time.at(2)].data(), m_last.data());

			// Catmull-Rom in time, limited to the range of the two adjacent frames.
			const float a = (-0.5f * u * Sq(1.0f - u)), d = (-0.5f * Sq(u) * (1.0f - u));
			const float b = (1.0f + Sq(u) * (-2.5f + 1.5f * u)), c = (u * (0.5f + u * (2.0f - 1.5f * u)));
			for (int32 i = 0; i < count; ++i)
			{
				const float value = (a * m_prev[i] + b * dest[i] + c * m_next[i] + d * m_last[i]);
				dest[i] = std::clamp(value, std::min(dest[i], m_next[i]), std::max(dest[i], m_next[i]));
			}
		}

		void combine(Size size, float weight)
		{
			// Reuse the interpolation buffers for the two low-pass envelopes.
			const auto envelope = [&](Plane& field, Plane& low)
			{
				for (auto& x : field)
				{
					// Saturated samples represent the center of the last quantization bin.
					x = -std::log1p(-std::min(x, 1.0f - 0.5f / 65535.0f));
				}
				low = field;
				Blur(low, m_last, size, size.x / 16, size.y / 16);
				Blur(low, m_last, size, size.x / 16, size.y / 16);
			};
			envelope(m_a, m_prev);
			envelope(m_b, m_next);

			// Blend normalized detail in optical depth. Introduce the central
			// vortices faster than the outline to keep the puff easy to stack.
			for (int32 j = 0; j < size.y; ++j)
			{
				const float y = ((2.0f * j + 1) / size.y - 1);
				for (int32 i = 0; i < size.x; ++i)
				{
					const int32 p = (j * size.x + i);
					if ((m_a[p] == 0.0f) && (m_b[p] == 0.0f))
					{
						continue;
					}
					const float x = ((2.0f * i + 1) / size.x - 1);
					const float core = (1.0f - Ramp(0.18f, 0.60f, Sq(x) + Sq(y)));
					const float t = (weight + weight * (1.0f - weight) * (1.45f * core - 0.60f));
					const float level = Mix(m_prev[p], m_next[p], Sq(weight));
					const float depth = ((level + 0.08f) * ((1.0f - t) * m_a[p] / (m_prev[p] + 0.08f)
						+ t * m_b[p] / (m_next[p] + 0.08f)));
					m_a[p] = (1.0f - std::exp(-depth));
				}
			}
		}

		void shade(MutableImageView dst, const SmokeOptions& options, Size size) const
		{
			const double density = std::min(options.density, 1.0);
			const auto color = [&](float coverage)
			{
				const double alpha = (density * std::clamp(coverage, 0.0f, 1.0f));
				if (!options.gradient)
				{
					const auto a = static_cast<uint8>(255 * alpha + 0.5);
					return Color{ a, a };
				}
				ColorF value = (*options.gradient)(alpha);
				value.a *= alpha;
				return value.premultiplied().toColor();
			};
			if (dst.size() == size)
			{
				for (int32 y = 0; y < size.y; ++y)
				{
					Color* row = dst[y];
					for (int32 x = 0; x < size.x; ++x)
					{
						row[x] = color(m_a[y * size.x + x]);
					}
				}
				return;
			}

			const float sx = (static_cast<float>(size.x) / dst.width()), sy = (static_cast<float>(size.y) / dst.height());
			for (int32 y = 0; y < dst.height(); ++y)
			{
				const float v = std::max(0.0f, (y + 0.5f) * sy - 0.5f);
				const int32 j = static_cast<int32>(v);
				const float* top = (m_a.data() + j * size.x);
				const float* bottom = (m_a.data() + std::min(j + 1, size.y - 1) * size.x);
				Color* row = dst[y];
				for (int32 x = 0; x < dst.width(); ++x)
				{
					const float u = std::max(0.0f, (x + 0.5f) * sx - 0.5f);
					const int32 i = static_cast<int32>(u), next = std::min(i + 1, size.x - 1);
					row[x] = color(Mix(Mix(top[i], top[next], u - i), Mix(bottom[i], bottom[next], u - i), v - j));
				}
			}
		}
	};
}

namespace s3d::ProceduralImage::inline v1
{
	namespace
	{
		namespace smoke = detail::smoke;

		[[nodiscard]]
		bool ClearSmoke(const MutableImageView dst, const SmokeOptions& options)
		{
			if (options.density <= 0)
			{
				dst.fill(Color{ 0, 0 });
				return true;
			}
			return false;
		}

		void PrepareSmoke(smoke::Distribution& data, double advection, const smoke::Frames& frames, bool retain)
		{
			const auto puffs = ((advection < 1) ? frames : smoke::Frames{});
			const auto vortices = ((advection > 0) ? (retain ? smoke::Frames{}.set() : frames) : smoke::Frames{});
			data.prepare(puffs, vortices);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	Smoke
	//
	////////////////////////////////////////////////////////////////

	Image Smoke(const int32 size, const SmokeOptions& options)
	{
		Image result{ size };
		Smoke(result, options);
		return result;
	}

	bool Smoke(const MutableImageView dst, const SmokeOptions& options)
	{
		if (!dst)
		{
			return false;
		}
		if (!ClearSmoke(dst, options))
		{
			smoke::Distribution data{ smoke::Shape{ options } };
			PrepareSmoke(data, options.advection, smoke::Required(Field::Time{ options.phase }), false);
			smoke::Painter{}.write(dst, options, data);
		}
		return true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	SmokeSheet
	//
	////////////////////////////////////////////////////////////////

	Image SmokeSheet(const SpriteSheetLayout& layout, SmokeOptions options)
	{
		const Size size = layout.size();
		if ((size.x == 0) || (options.density <= 0))
		{
			return Image{ size, Color{ 0, 0 } };
		}

		const int32 count = (layout.columns * layout.rows);
		smoke::Frames frames;
		if (count >= Field::Steps)
		{
			frames.set();
		}
		else
		{
			const double start = (options.phase - std::floor(options.phase));
			for (int32 i = 0; i < count; ++i)
			{
				frames |= smoke::Required(Field::Time{ start + static_cast<double>(i) / count });
			}
		}
		smoke::Distribution data{ smoke::Shape{ options } };
		PrepareSmoke(data, options.advection, frames, false);
		smoke::Painter painter;
		return Field::MakeSheet(layout, options, [&](MutableImageView cell, const SmokeOptions& frame)
		{
			painter.write(cell, frame, data);
		});
	}

	////////////////////////////////////////////////////////////////
	//
	//	SmokeGenerator
	//
	////////////////////////////////////////////////////////////////

	class SmokeGenerator::Detail
	{
	public:

		explicit Detail(const smoke::Shape& shape) : data{ shape } {}

		smoke::Distribution data;
		smoke::Painter painter;
	};

	SmokeGenerator::SmokeGenerator() noexcept = default;

	SmokeGenerator::SmokeGenerator(SmokeGenerator&&) noexcept = default;

	SmokeGenerator::~SmokeGenerator() = default;

	SmokeGenerator& SmokeGenerator::operator =(SmokeGenerator&&) noexcept = default;

	void SmokeGenerator::precompute(const SmokeOptions& options)
	{
		const smoke::Shape shape{ options };
		if (!pImpl || (pImpl->data.key != shape))
		{
			pImpl = std::make_unique<Detail>(shape);
		}
		pImpl->data.prepare(smoke::Frames{}.set(), smoke::Frames{}.set());
	}

	Image SmokeGenerator::generate(const int32 size, const SmokeOptions& options)
	{
		Image result{ size };
		generate(result, options);
		return result;
	}

	bool SmokeGenerator::generate(const MutableImageView dst, const SmokeOptions& options)
	{
		if (!dst)
		{
			return false;
		}
		if (ClearSmoke(dst, options))
		{
			return true;
		}

		const smoke::Shape shape{ options };
		if (!pImpl || (pImpl->data.key != shape))
		{
			pImpl = std::make_unique<Detail>(shape);
		}
		PrepareSmoke(pImpl->data, options.advection, smoke::Required(Field::Time{ options.phase }), true);
		pImpl->painter.write(dst, options, pImpl->data);
		return true;
	}

	Image SmokeGenerator::generateSheet(const SpriteSheetLayout& layout, SmokeOptions options)
	{
		return Field::MakeSheet(layout, options, [this](MutableImageView cell, const SmokeOptions& frame)
		{
			generate(cell, frame);
		});
	}

	void SmokeGenerator::release() noexcept
	{
		pImpl.reset();
	}
}

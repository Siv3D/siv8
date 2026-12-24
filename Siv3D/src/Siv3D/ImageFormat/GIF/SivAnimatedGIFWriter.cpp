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

# include <Siv3D/AnimatedGIFWriter.hpp>
# include <Siv3D/ImageFormat/GIFEncoder.hpp>
# include <Siv3D/MemoryWriter.hpp>
# include "../AnimatedImageOutput.hpp"
# include "../../ImageProcessing/ColorQuantization.hpp"
# include "GIFWriter.hpp"
# include <algorithm>
# include <cmath>
# include <cstring>

namespace s3d
{
	namespace
	{
		using ErrorCode = AnimatedGIFEncodeError;

		constexpr double MaxDelay = 655.35;

		template <class Options>
		[[nodiscard]]
		bool ValidOptions(const Options& options, const uint32 playCount) noexcept
		{
			return ((playCount <= 65'536) && (2 <= options.maxColors) && (options.maxColors <= 256)
				&& detail::ImageProcessing::IsValidDither(options.dither)
				&& (not options.palette || (not options.palette->isEmpty() && (options.palette->ssize() <= options.maxColors))));
		}

		[[nodiscard]]
		bool HasTransparency(const AnimatedImage& animation, const uint8 threshold)
		{
			return (threshold && std::ranges::any_of(animation.frames, [threshold](const AnimatedImageFrame& frame)
			{
				return std::ranges::any_of(frame.image, [threshold](const Color c) { return (c.a < threshold); });
			}));
		}

		// 背景のインデックス 0 に透明色を置く。指定パレット中の RGB の順序は変えない。
		[[nodiscard]]
		std::vector<Color> FixedPalette(const Array<Color>& colors, const bool transparent)
		{
			std::vector<Color> palette;
			palette.reserve(colors.size() + transparent);
			if (transparent)
			{
				palette.emplace_back(0, 0);
			}
			for (const Color c : colors)
			{
				palette.push_back(c.withA(255));
			}
			return palette;
		}

		[[nodiscard]]
		std::vector<Color> SharedPalette(const AnimatedImage& animation, const AnimatedGIFEncodeOptions& options)
		{
			if (options.palette)
			{
				return FixedPalette(*options.palette, HasTransparency(animation, options.alphaThreshold));
			}

			std::vector<ImageView> images;
			images.reserve(animation.size());
			for (const auto& frame : animation.frames)
			{
				images.emplace_back(frame.image);
			}

			auto palette = detail::ImageProcessing::BuildPalette(images, options.maxColors,
				options.alphaThreshold, options.premultiplied);
			const auto it = std::ranges::find(palette, 0, &Color::a);
			if (it != palette.end())
			{
				std::rotate(palette.begin(), it, (it + 1));
			}
			return palette;
		}

		// 一括と逐次の共通処理。入力画像は保持せず、不透明な場合だけ前のコマの減色結果を残す。
		class GIFSequence
		{
		public:

			ErrorCode open(IWriter& writer, const Size size, const AnimatedGIFWriterOptions& options)
			{
				const bool reserveTransparent = (options.alphaThreshold != 0);
				std::vector<Color> palette;
				if (options.palette)
				{
					palette = FixedPalette(*options.palette, reserveTransparent);
				}
				return open(writer, size, options, options.playCount, palette, reserveTransparent);
			}

			template <class Options>
			ErrorCode open(IWriter& writer, const Size size, const Options& options, const uint32 playCount,
				const std::span<const Color> globalPalette, const bool reserveTransparent)
			{
				m_size = size;
				m_maxColors = options.maxColors;
				m_alphaThreshold = options.alphaThreshold;
				m_dither = options.dither;
				m_premultiplied = options.premultiplied;
				m_indices = std::make_unique_for_overwrite<uint8[]>(static_cast<size_t>(size.x) * size.y);
				if (not globalPalette.empty())
				{
					m_mapper.emplace(globalPalette);
				}

				// 次のフレームが透明な場所には何も描かれない。前のフレームを表示した後に背景へ戻す。
				m_restore = (globalPalette.empty() ? reserveTransparent : (globalPalette.front().a == 0));
				if (not m_stream.open(writer, size, globalPalette, playCount))
				{
					return m_stream.error();
				}
				return ErrorCode::None_;
			}

			ErrorCode write(const ImageView image, const Duration duration)
			{
				if (image.size() != m_size)
				{
					return ErrorCode::InvalidFrame;
				}
				if (not detail::Animation::ValidDuration(duration, MaxDelay))
				{
					return ErrorCode::InvalidDuration;
				}

				if (not m_restore && m_frameCount)
				{
					if (not m_previous)
					{
						m_previous = std::make_unique_for_overwrite<uint8[]>(image.pixelCount());
					}
					m_indices.swap(m_previous);
				}

				const std::span<uint8> indices{ m_indices.get(), image.pixelCount() };
				std::vector<Color> localPalette;
				if (m_mapper)
				{
					if (not m_mapper->map(image, indices, m_alphaThreshold, m_dither, m_premultiplied))
					{
						return ErrorCode::EncodeFailed;
					}
				}
				else
				{
					localPalette = detail::ImageProcessing::Quantize(image, indices, m_maxColors,
						m_alphaThreshold, m_dither, m_premultiplied, m_restore);
					if (localPalette.empty())
					{
						return ErrorCode::EncodeFailed;
					}
				}

				// 秒のまま補償加算し、フレームの終了時刻を 10 ms 単位に丸める。
				// 24 fps の 3 枚目は 0.125 秒、30 fps では 3, 4, 3 センチ秒を繰り返す。
				const double end = m_clock.add(duration.count());
				const double ticks = (std::round(end * 100.0) - static_cast<double>(m_ticks));
				const auto delay = static_cast<uint16>(std::clamp(ticks, 0.0, 65'535.0));
				// ディザの原点や誤差拡散を変えないよう、全面の減色後に切り出す。
				const Rect rect = frameRect(localPalette);
				if (not m_stream.writeFrame(rect, packedIndices(rect), localPalette, delay, m_restore))
				{
					return m_stream.error();
				}
				if (not m_restore && not localPalette.empty())
				{
					m_previousPalette = std::move(localPalette);
				}

				m_ticks += delay;
				++m_frameCount;
				return ErrorCode::None_;
			}

			ErrorCode close()
			{
				m_indices.reset();
				m_previous.reset();
				m_previousPalette = std::vector<Color>{};
				m_mapper.reset();
				return (m_stream.close() ? ErrorCode::None_ : m_stream.error());
			}

			[[nodiscard]] Size size() const noexcept { return m_size; }
			[[nodiscard]] size_t frameCount() const noexcept { return m_frameCount; }
			[[nodiscard]] Duration duration() const noexcept { return Duration{ (static_cast<double>(m_ticks) / 100.0) }; }

		private:

			detail::GIFStream m_stream;
			Optional<detail::ImageProcessing::ColorMapper> m_mapper;
			std::unique_ptr<uint8[]> m_indices;
			std::unique_ptr<uint8[]> m_previous;
			std::vector<Color> m_previousPalette;
			Size m_size{ 0, 0 };
			size_t m_frameCount = 0;
			uint64 m_ticks = 0;
			detail::Animation::FrameClock m_clock;
			int32 m_maxColors = 0;
			uint8 m_alphaThreshold = 0;
			ImageDither m_dither = ImageDither::Ordered;
			IsAlphaPremultiplied m_premultiplied = IsAlphaPremultiplied::Yes;
			bool m_restore = false;

			[[nodiscard]]
			Rect frameRect(const std::span<const Color> localPalette) const
			{
				if (m_frameCount == 0)
				{
					return Rect{ m_size };
				}
				if (m_restore)
				{
					// 背景復元後には前の絵が残らない。透明色 (0) 以外をすべて描き直す。
					return detail::Animation::FrameBounds(m_size, [&](const int32 i) { return (m_indices[i] != 0); });
				}
				if (localPalette.empty())
				{
					return detail::Animation::FrameBounds(m_size, [&](const int32 i) { return (m_indices[i] != m_previous[i]); });
				}

				// コマごとにパレットが異なる場合は、同じ番号でも色が変わり得る。
				return detail::Animation::FrameBounds(m_size, [&](const int32 i)
				{
					return (localPalette[m_indices[i]] != m_previousPalette[m_previous[i]]);
				});
			}

			[[nodiscard]]
			std::span<uint8> packedIndices(const Rect rect)
			{
				uint8* const start = (m_indices.get() + rect.y * m_size.x + rect.x);
				const size_t count = (static_cast<size_t>(rect.w) * rect.h);
				if ((rect.w == m_size.x) || (rect.h == 1))
				{
					return { start, count };
				}

				// 比較を終えた前のコマの領域を再利用する。背景復元時は現在のコマの中で前に詰める。
				uint8* const dst = (m_restore ? start : m_previous.get());
				for (int32 y = 0; y < rect.h; ++y)
				{
					std::memmove((dst + y * rect.w), (start + y * m_size.x), rect.w);
				}
				return { dst, count };
			}
		};

		[[nodiscard]]
		bool EncodeAnimation(const AnimatedImage& animation, const FilePathView path, IWriter* writer,
			const AnimatedGIFEncodeOptions& options)
		{
			if (not ValidOptions(options, animation.playCount) || (writer && not writer->isOpen())
				|| not detail::Animation::ValidFrames(animation, MaxDelay))
			{
				return false;
			}

			std::vector<Color> palette;
			if ((options.paletteMode != GIFPaletteMode::Global) && (options.paletteMode != GIFPaletteMode::PerFrame))
			{
				return false;
			}
			if (options.palette || (options.paletteMode == GIFPaletteMode::Global))
			{
				palette = SharedPalette(animation, options);
				if (palette.empty() || (static_cast<size_t>(options.maxColors) < palette.size()))
				{
					return false;
				}
			}

			// 一部のデコーダは、背景復元する側のコマに透明色がないと不透明な背景を残す。
			const bool reserveTransparent = (palette.empty() && HasTransparency(animation, options.alphaThreshold));
			const uint32 plays = ((animation.size() == 1) ? 1 : animation.playCount);
			return detail::Animation::Encode<GIFSequence>(animation, path, writer, options, plays, palette, reserveTransparent);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	GIFEncoder
	//
	////////////////////////////////////////////////////////////////

	bool GIFEncoder::save(const AnimatedImage& animation, const FilePathView path, const AnimatedGIFEncodeOptions& options) const
	{
		try
		{
			return EncodeAnimation(animation, path, nullptr, options);
		}
		catch (const std::bad_alloc&)
		{
			return false;
		}
	}

	bool GIFEncoder::encode(const AnimatedImage& animation, IWriter& writer, const AnimatedGIFEncodeOptions& options) const
	{
		try
		{
			return EncodeAnimation(animation, {}, &writer, options);
		}
		catch (const std::bad_alloc&)
		{
			return false;
		}
	}

	Blob GIFEncoder::encode(const AnimatedImage& animation, const AnimatedGIFEncodeOptions& options) const
	{
		MemoryWriter writer;
		if (not encode(animation, writer, options))
		{
			return{};
		}
		return writer.extractBlob();
	}

	////////////////////////////////////////////////////////////////
	//
	//	AnimatedGIFWriter
	//
	////////////////////////////////////////////////////////////////

	class AnimatedGIFWriter::Detail : public detail::Animation::Output<GIFSequence> {};

	AnimatedGIFWriter::AnimatedGIFWriter() noexcept = default;

	AnimatedGIFWriter::AnimatedGIFWriter(const FilePathView path, const Size size, const AnimatedGIFWriterOptions& options)
	{
		open(path, size, options);
	}

	AnimatedGIFWriter::AnimatedGIFWriter(IWriter& writer, const Size size, const AnimatedGIFWriterOptions& options)
	{
		open(writer, size, options);
	}

	AnimatedGIFWriter::AnimatedGIFWriter(AnimatedGIFWriter&&) noexcept = default;

	AnimatedGIFWriter& AnimatedGIFWriter::operator =(AnimatedGIFWriter&&) noexcept = default;

	AnimatedGIFWriter::~AnimatedGIFWriter() = default;

	bool AnimatedGIFWriter::open(const FilePathView path, const Size size, const AnimatedGIFWriterOptions& options)
	{
		return openImpl(path, nullptr, size, options);
	}

	bool AnimatedGIFWriter::open(IWriter& writer, const Size size, const AnimatedGIFWriterOptions& options)
	{
		return openImpl({}, &writer, size, options);
	}

	bool AnimatedGIFWriter::isOpen() const noexcept
	{
		return (pImpl && pImpl->open);
	}

	AnimatedGIFWriter::operator bool() const noexcept
	{
		return isOpen();
	}

	Size AnimatedGIFWriter::imageSize() const noexcept
	{
		return (pImpl ? pImpl->sequence.size() : Size{ 0, 0 });
	}

	size_t AnimatedGIFWriter::frameCount() const noexcept
	{
		return (pImpl ? pImpl->sequence.frameCount() : 0);
	}

	Duration AnimatedGIFWriter::duration() const noexcept
	{
		return (pImpl ? pImpl->sequence.duration() : Duration{ 0 });
	}

	bool AnimatedGIFWriter::writeFrame(const ImageView image, const Duration duration)
	{
		return detail::Animation::Write(pImpl, m_error, image, duration);
	}

	bool AnimatedGIFWriter::writeFrame(const Image& image, const Duration duration)
	{
		return writeFrame(ImageView{ image }, duration);
	}

	bool AnimatedGIFWriter::writeFrame(const AnimatedImageFrame& frame)
	{
		return writeFrame(frame.image, frame.duration);
	}

	bool AnimatedGIFWriter::close()
	{
		return detail::Animation::Close(pImpl, m_error);
	}

	void AnimatedGIFWriter::cancel() noexcept
	{
		pImpl.reset();
		m_error = ErrorCode::None_;
	}

	AnimatedGIFEncodeError AnimatedGIFWriter::error() const noexcept
	{
		return m_error;
	}

	bool AnimatedGIFWriter::openImpl(const FilePathView path, IWriter* writer, const Size size, const AnimatedGIFWriterOptions& options)
	{
		const bool valid = (ValidOptions(options, options.playCount)
			&& not (options.palette && options.alphaThreshold && (options.palette->ssize() == options.maxColors)));
		return detail::Animation::Open(pImpl, m_error, path, writer, size, options, valid);
	}
}

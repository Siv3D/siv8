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
# include "../../FileSystem/AtomicFileWriter.hpp"
# include "../../ImageProcessing/ColorQuantization.hpp"
# include "GIFWriter.hpp"
# include <algorithm>
# include <cmath>

namespace s3d
{
	namespace
	{
		using ErrorCode = AnimatedGIFEncodeError;

		[[nodiscard]]
		bool ValidDuration(const Duration duration) noexcept
		{
			return ((0.0 <= duration.count()) && (duration.count() <= 655.35));
		}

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

		// 一括と逐次の共通処理。入力画像を保持せず、インデックス用の領域は全フレームで共有する。
		class GIFSequence
		{
		public:

			template <class Options>
			ErrorCode open(IWriter& writer, const Size size, const Options& options, const uint32 playCount,
				const std::span<const Color> globalPalette, const bool reserveTransparent)
			{
				if (not writer.isOpen())
				{
					return ErrorCode::OpenFailed;
				}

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
				if (not ValidDuration(duration))
				{
					return ErrorCode::InvalidDuration;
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
				const double increment = (duration.count() - m_correction);
				const double end = (m_elapsed + increment);
				const double ticks = (std::round(end * 100.0) - static_cast<double>(m_ticks));
				const auto delay = static_cast<uint16>(std::clamp(ticks, 0.0, 65'535.0));
				if (not m_stream.writeFrame(indices, localPalette, delay, m_restore))
				{
					return m_stream.error();
				}

				m_correction = ((end - m_elapsed) - increment);
				m_elapsed = end;
				m_ticks += delay;
				++m_frameCount;
				return ErrorCode::None_;
			}

			ErrorCode close()
			{
				m_indices.reset();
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
			Size m_size{ 0, 0 };
			size_t m_frameCount = 0;
			uint64 m_ticks = 0;
			double m_elapsed = 0;
			double m_correction = 0;
			int32 m_maxColors = 0;
			uint8 m_alphaThreshold = 0;
			ImageDither m_dither = ImageDither::Ordered;
			IsAlphaPremultiplied m_premultiplied = IsAlphaPremultiplied::Yes;
			bool m_restore = false;
		};

		[[nodiscard]]
		bool EncodeAnimation(const AnimatedImage& animation, const FilePathView path, IWriter* writer,
			const AnimatedGIFEncodeOptions& options)
		{
			if (not animation || (writer && not writer->isOpen()) || not ValidOptions(options, animation.playCount))
			{
				return false;
			}

			const Size size = animation.frames.front().image.size();
			for (const auto& frame : animation.frames)
			{
				if (not frame.image || (frame.image.size() != size) || not ValidDuration(frame.duration))
				{
					return false;
				}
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
			detail::AtomicFileWriter file;
			if (not writer)
			{
				if (not file.open(path, true))
				{
					return false;
				}
				writer = &file;
			}

			GIFSequence sequence;
			const uint32 plays = ((animation.size() == 1) ? 1 : animation.playCount);
			if (sequence.open(*writer, size, options, plays, palette, reserveTransparent) != ErrorCode::None_)
			{
				return false;
			}
			for (const auto& frame : animation.frames)
			{
				if (sequence.write(frame.image, frame.duration) != ErrorCode::None_)
				{
					return false;
				}
			}
			return ((sequence.close() == ErrorCode::None_) && (not file.isOpen() || file.commit()));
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

	class AnimatedGIFWriter::Detail
	{
	public:

		// ムーブ時も cgif のコールバック先と借用中のファイルのアドレスを保つ。
		detail::AtomicFileWriter file;
		GIFSequence sequence;
		bool open = false;
	};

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
		if (not isOpen())
		{
			return fail(ErrorCode::NotOpen);
		}

		try
		{
			const auto result = pImpl->sequence.write(image, duration);
			return ((result == ErrorCode::None_) || fail(result));
		}
		catch (const std::bad_alloc&)
		{
			return fail(ErrorCode::OutOfMemory);
		}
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
		if (not isOpen())
		{
			return fail(ErrorCode::NotOpen);
		}

		if (const auto result = pImpl->sequence.close(); result != ErrorCode::None_)
		{
			return fail(result);
		}

		try
		{
			if (pImpl->file.isOpen() && not pImpl->file.commit())
			{
				return fail(ErrorCode::WriteFailed);
			}
		}
		catch (const std::bad_alloc&)
		{
			return fail(ErrorCode::OutOfMemory);
		}

		pImpl->open = false;
		return true;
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
		cancel();
		if ((size.x <= 0) || (Image::MaxWidth < size.x) || (size.y <= 0) || (Image::MaxHeight < size.y))
		{
			return fail(ErrorCode::InvalidSize);
		}

		const bool reserveTransparent = (options.alphaThreshold != 0);
		if (not ValidOptions(options, options.playCount)
			|| (options.palette && reserveTransparent && (options.palette->ssize() == options.maxColors)))
		{
			return fail(ErrorCode::InvalidOptions);
		}

		try
		{
			pImpl = std::make_unique<Detail>();
			if (not writer)
			{
				if (not pImpl->file.open(path, true))
				{
					return fail(ErrorCode::OpenFailed);
				}
				writer = &pImpl->file;
			}

			std::vector<Color> palette;
			if (options.palette)
			{
				palette = FixedPalette(*options.palette, reserveTransparent);
			}

			const auto result = pImpl->sequence.open(*writer, size, options, options.playCount, palette, reserveTransparent);
			if (result != ErrorCode::None_)
			{
				return fail(result);
			}

			pImpl->open = true;
			return true;
		}
		catch (const std::bad_alloc&)
		{
			return fail(ErrorCode::OutOfMemory);
		}
	}

	bool AnimatedGIFWriter::fail(const AnimatedGIFEncodeError error) noexcept
	{
		if (m_error == ErrorCode::None_)
		{
			m_error = error;
		}
		pImpl.reset();
		return false;
	}
}

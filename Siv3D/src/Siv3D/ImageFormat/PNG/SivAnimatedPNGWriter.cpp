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

# include <Siv3D/AnimatedPNGWriter.hpp>
# include <Siv3D/ImageFormat/PNGEncoder.hpp>
# include <Siv3D/MemoryWriter.hpp>
# include "../AnimatedImageCanvas.hpp"
# include "APNGStream.hpp"
# include <algorithm>
# include <cmath>

namespace s3d
{
	namespace
	{
		using ErrorCode = AnimatedImageEncodeError;
		constexpr double MaxDelay = 65'535.0;
		constexpr uint32 MaxPNGInteger = 0x7FFF'FFFF;

		template <class Options>
		[[nodiscard]]
		bool ValidOptions(const Options& options, const uint32 playCount) noexcept
		{
			const int32 filters = static_cast<int32>(options.filter);
			return ((playCount <= MaxPNGInteger) && (0 <= options.compressionLevel) && (options.compressionLevel <= 9)
				&& filters && ((filters & ~static_cast<int32>(PNGFilter::All)) == 0));
		}

		struct FrameDelay
		{
			uint16 numerator;
			uint16 denominator;
		};

		// 連分数で分子・分母がともに 16 ビットに収まる最も近い分数を求める。
		// 1/60 秒や 1001/30000 秒をミリ秒に丸めずに記録する。
		[[nodiscard]]
		FrameDelay ToFrameDelay(const double seconds) noexcept
		{
			constexpr uint32 Limit = 65'535;
			uint32 p0 = 0, q0 = 1;
			uint32 p1 = 1, q1 = 0;
			double x = seconds;
			for (;;)
			{
				const uint32 limit = Min((p1 ? ((Limit - p0) / p1) : Limit), (q1 ? ((Limit - q0) / q1) : Limit));
				if ((limit + 1) <= x)
				{
					// 次の収束分数が上限を超える。直前の分数と上限内の中間分数を比較する。
					const uint32 p = (p0 + limit * p1);
					const uint32 q = (q0 + limit * q1);
					if (std::abs(seconds - static_cast<double>(p) / q) < std::abs(seconds - static_cast<double>(p1) / q1))
					{
						p1 = p;
						q1 = q;
					}
					break;
				}
				const uint32 a = static_cast<uint32>(x);
				p0 += (a * p1);
				q0 += (a * q1);
				std::swap(p0, p1);
				std::swap(q0, q1);
				if (x == a)
				{
					break;
				}
				x = (1.0 / (x - a));
			}
			return { static_cast<uint16>(p1), static_cast<uint16>(q1) };
		}

		class PNGSequence
		{
		public:

			ErrorCode open(IWriter& writer, const Size size, const AnimatedPNGWriterOptions& options)
			{
				return open(writer, size, options, options.playCount, 0);
			}

			template <class Options>
			ErrorCode open(IWriter& writer, const Size size, const Options& options, const uint32 plays, const uint32 frameCount)
			{
				m_size = size;
				m_canvas.init(size, options.premultiplied, detail::Animation::FrameCanvas::Layout::Difference, (frameCount == 0));
				return m_stream.open(writer, size, options.filter, options.compressionLevel, plays, frameCount);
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

				const auto region = m_canvas.prepare(image);
				const double seconds = duration.count();
				const double target = ((seconds == 0) ? 0.0 : std::clamp((seconds + m_remainder), 0.0, MaxDelay));
				const FrameDelay delay = ToFrameDelay(target);
				const ErrorCode result = m_stream.writeFrame(region.rect, region.pixels, region.strideBytes,
					delay.numerator, delay.denominator);
				if (result == ErrorCode::None_)
				{
					// 分数への丸め誤差は、表示時間が 0 秒のコマを飛ばして後続のコマで補う。
					// duration() には実際に記録した時間だけを補償加算する。
					const double emitted = (static_cast<double>(delay.numerator) / delay.denominator);
					m_remainder += (seconds - emitted);
					m_clock.add(emitted);
				}
				return result;
			}

			ErrorCode close()
			{
				m_canvas.release();
				return m_stream.close();
			}

			[[nodiscard]] Size size() const noexcept { return m_size; }
			[[nodiscard]] size_t frameCount() const noexcept { return m_stream.frameCount(); }
			[[nodiscard]] Duration duration() const noexcept { return m_clock.duration(); }

		private:

			detail::APNGStream m_stream;
			detail::Animation::FrameClock m_clock;
			detail::Animation::FrameCanvas m_canvas;
			Size m_size{ 0, 0 };
			double m_remainder = 0;
		};

		[[nodiscard]]
		bool EncodeAnimation(const AnimatedImage& animation, const FilePathView path, IWriter* writer,
			const AnimatedPNGEncodeOptions& options)
		{
			if ((MaxPNGInteger < animation.size()) || not ValidOptions(options, animation.playCount)
				|| not detail::Animation::ValidFrames(animation, MaxDelay))
			{
				return false;
			}
			return detail::Animation::Encode<PNGSequence>(animation, path, writer, options,
				animation.playCount, static_cast<uint32>(animation.size()));
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	PNGEncoder
	//
	////////////////////////////////////////////////////////////////

	bool PNGEncoder::save(const AnimatedImage& animation, const FilePathView path, const AnimatedPNGEncodeOptions& options) const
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

	bool PNGEncoder::encode(const AnimatedImage& animation, IWriter& writer, const AnimatedPNGEncodeOptions& options) const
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

	Blob PNGEncoder::encode(const AnimatedImage& animation, const AnimatedPNGEncodeOptions& options) const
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
	//	AnimatedPNGWriter
	//
	////////////////////////////////////////////////////////////////

	class AnimatedPNGWriter::Detail : public detail::Animation::Output<PNGSequence> {};

	AnimatedPNGWriter::AnimatedPNGWriter() noexcept = default;

	AnimatedPNGWriter::AnimatedPNGWriter(const FilePathView path, const Size size, const AnimatedPNGWriterOptions& options)
	{
		open(path, size, options);
	}

	AnimatedPNGWriter::AnimatedPNGWriter(IWriter& writer, const Size size, const AnimatedPNGWriterOptions& options)
	{
		open(writer, size, options);
	}

	AnimatedPNGWriter::AnimatedPNGWriter(AnimatedPNGWriter&&) noexcept = default;

	AnimatedPNGWriter& AnimatedPNGWriter::operator =(AnimatedPNGWriter&&) noexcept = default;

	AnimatedPNGWriter::~AnimatedPNGWriter() = default;

	bool AnimatedPNGWriter::open(const FilePathView path, const Size size, const AnimatedPNGWriterOptions& options)
	{
		return openImpl(path, nullptr, size, options);
	}

	bool AnimatedPNGWriter::open(IWriter& writer, const Size size, const AnimatedPNGWriterOptions& options)
	{
		return openImpl({}, &writer, size, options);
	}

	bool AnimatedPNGWriter::isOpen() const noexcept
	{
		return (pImpl && pImpl->open);
	}

	AnimatedPNGWriter::operator bool() const noexcept
	{
		return isOpen();
	}

	Size AnimatedPNGWriter::imageSize() const noexcept
	{
		return (pImpl ? pImpl->sequence.size() : Size{ 0, 0 });
	}

	size_t AnimatedPNGWriter::frameCount() const noexcept
	{
		return (pImpl ? pImpl->sequence.frameCount() : 0);
	}

	Duration AnimatedPNGWriter::duration() const noexcept
	{
		return (pImpl ? pImpl->sequence.duration() : Duration{ 0 });
	}

	bool AnimatedPNGWriter::writeFrame(const ImageView image, const Duration duration)
	{
		return detail::Animation::Write(pImpl, m_error, image, duration);
	}

	bool AnimatedPNGWriter::writeFrame(const Image& image, const Duration duration)
	{
		return writeFrame(ImageView{ image }, duration);
	}

	bool AnimatedPNGWriter::writeFrame(const AnimatedImageFrame& frame)
	{
		return writeFrame(frame.image, frame.duration);
	}

	bool AnimatedPNGWriter::close()
	{
		return detail::Animation::Close(pImpl, m_error);
	}

	void AnimatedPNGWriter::cancel() noexcept
	{
		pImpl.reset();
		m_error = ErrorCode::None_;
	}

	AnimatedImageEncodeError AnimatedPNGWriter::error() const noexcept
	{
		return m_error;
	}

	bool AnimatedPNGWriter::openImpl(const FilePathView path, IWriter* writer, const Size size, const AnimatedPNGWriterOptions& options)
	{
		return detail::Animation::Open(pImpl, m_error, path, writer, size, options, ValidOptions(options, options.playCount));
	}
}

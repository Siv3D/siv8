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

# include <Siv3D/AnimatedWebPWriter.hpp>
# include <Siv3D/ImageFormat/WebPEncoder.hpp>
# include <Siv3D/MemoryWriter.hpp>
# include "../AnimatedImageCanvas.hpp"
# include "AnimatedWebPStream.hpp"

namespace s3d
{
	namespace
	{
		using ErrorCode = AnimatedImageEncodeError;
		using Canvas = detail::Animation::FrameCanvas;
		constexpr uint32 MaxMilliseconds = 0xFF'FFFF;
		constexpr double MaxDelay = (MaxMilliseconds / 1000.0);
		constexpr uint32 MaxPlays = 65'535;

		class WebPSequence
		{
		public:

			ErrorCode open(IWriter& writer, const Size size, const AnimatedWebPWriterOptions& options)
			{
				return open(writer, size, options.premultiplied, options.playCount, options.lossyQuality, true);
			}

			ErrorCode open(IWriter& writer, const Size size, const IsAlphaPremultiplied premultiplied,
				const uint32 plays, const Optional<int32> quality, const bool streaming = false)
			{
				m_size = size;
				auto result = m_stream.open(writer, size, quality, plays);
				if ((result == ErrorCode::SeekFailed) && not streaming)
				{
					// RIFF のサイズは全フレームを圧縮するまで分からない。一括保存で出力先が
					// シークできない場合だけメモリで組み立て、完成後に一度で書き出す。
					m_forwardOnly = &writer;
					result = m_stream.open(m_buffer, size, quality, plays);
				}
				if (result == ErrorCode::None_)
				{
					const auto layout = (quality ? Canvas::Layout::Full : Canvas::Layout::EvenOrigin);
					m_canvas.init(size, premultiplied, layout, streaming);
				}
				return result;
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
				return m_stream.writeFrame(region.rect, region.pixels, region.strideBytes, m_clock.add(duration));
			}

			ErrorCode close()
			{
				m_canvas.release();
				const auto result = m_stream.close();
				if ((result != ErrorCode::None_) || not m_forwardOnly)
				{
					return result;
				}
				const auto& data = m_buffer.getBlob();
				const bool ok = detail::Animation::Write(*m_forwardOnly, reinterpret_cast<const uint8*>(data.data()),
					static_cast<uint32>(data.size()));
				return (ok ? ErrorCode::None_ : ErrorCode::WriteFailed);
			}

			[[nodiscard]] Size size() const noexcept { return m_size; }
			[[nodiscard]] size_t frameCount() const noexcept { return m_stream.frameCount(); }
			[[nodiscard]] Duration duration() const noexcept { return m_clock.duration(); }

		private:

			MemoryWriter m_buffer;
			IWriter* m_forwardOnly = nullptr;
			detail::AnimatedWebPStream m_stream;
			detail::Animation::TickClock<1000, MaxMilliseconds> m_clock;
			Canvas m_canvas;
			Size m_size{ 0, 0 };
		};

		[[nodiscard]]
		bool EncodeAnimation(const AnimatedImage& animation, const FilePathView path, IWriter* writer,
			const AnimatedWebPEncodeOptions& options, const Optional<int32> quality)
		{
			if ((MaxPlays < animation.playCount) || not detail::Animation::ValidFrames(animation, MaxDelay))
			{
				return false;
			}
			const Size size = animation.frames.front().image.size();
			if ((WEBP_MAX_DIMENSION < size.x) || (WEBP_MAX_DIMENSION < size.y))
			{
				return false;
			}

			try
			{
				return detail::Animation::Encode<WebPSequence>(animation, path, writer, options.premultiplied,
					animation.playCount, quality);
			}
			catch (const std::bad_alloc&)
			{
				return false;
			}
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	WebPEncoder
	//
	////////////////////////////////////////////////////////////////

	bool WebPEncoder::save(const AnimatedImage& animation, const FilePathView path, const AnimatedWebPEncodeOptions& options) const
	{
		return EncodeAnimation(animation, path, nullptr, options, none);
	}

	bool WebPEncoder::saveLossy(const AnimatedImage& animation, const FilePathView path, const int32 quality,
		const AnimatedWebPEncodeOptions& options) const
	{
		return EncodeAnimation(animation, path, nullptr, options, quality);
	}

	bool WebPEncoder::encode(const AnimatedImage& animation, IWriter& writer, const AnimatedWebPEncodeOptions& options) const
	{
		return EncodeAnimation(animation, {}, &writer, options, none);
	}

	Blob WebPEncoder::encode(const AnimatedImage& animation, const AnimatedWebPEncodeOptions& options) const
	{
		MemoryWriter writer;
		if (not encode(animation, writer, options))
		{
			return{};
		}
		return writer.extractBlob();
	}

	bool WebPEncoder::encodeLossy(const AnimatedImage& animation, IWriter& writer, const int32 quality,
		const AnimatedWebPEncodeOptions& options) const
	{
		return EncodeAnimation(animation, {}, &writer, options, quality);
	}

	Blob WebPEncoder::encodeLossy(const AnimatedImage& animation, const int32 quality, const AnimatedWebPEncodeOptions& options) const
	{
		MemoryWriter writer;
		if (not encodeLossy(animation, writer, quality, options))
		{
			return{};
		}
		return writer.extractBlob();
	}

	////////////////////////////////////////////////////////////////
	//
	//	AnimatedWebPWriter
	//
	////////////////////////////////////////////////////////////////

	class AnimatedWebPWriter::Detail : public detail::Animation::Output<WebPSequence> {};

	AnimatedWebPWriter::AnimatedWebPWriter() noexcept = default;

	AnimatedWebPWriter::AnimatedWebPWriter(const FilePathView path, const Size size, const AnimatedWebPWriterOptions& options)
	{
		open(path, size, options);
	}

	AnimatedWebPWriter::AnimatedWebPWriter(IWriter& writer, const Size size, const AnimatedWebPWriterOptions& options)
	{
		open(writer, size, options);
	}

	AnimatedWebPWriter::AnimatedWebPWriter(AnimatedWebPWriter&&) noexcept = default;

	AnimatedWebPWriter& AnimatedWebPWriter::operator =(AnimatedWebPWriter&&) noexcept = default;

	AnimatedWebPWriter::~AnimatedWebPWriter() = default;

	bool AnimatedWebPWriter::open(const FilePathView path, const Size size, const AnimatedWebPWriterOptions& options)
	{
		return openImpl(path, nullptr, size, options);
	}

	bool AnimatedWebPWriter::open(IWriter& writer, const Size size, const AnimatedWebPWriterOptions& options)
	{
		return openImpl({}, &writer, size, options);
	}

	bool AnimatedWebPWriter::isOpen() const noexcept
	{
		return (pImpl && pImpl->open);
	}

	AnimatedWebPWriter::operator bool() const noexcept
	{
		return isOpen();
	}

	Size AnimatedWebPWriter::imageSize() const noexcept
	{
		return (pImpl ? pImpl->sequence.size() : Size{ 0, 0 });
	}

	size_t AnimatedWebPWriter::frameCount() const noexcept
	{
		return (pImpl ? pImpl->sequence.frameCount() : 0);
	}

	Duration AnimatedWebPWriter::duration() const noexcept
	{
		return (pImpl ? pImpl->sequence.duration() : Duration{ 0 });
	}

	bool AnimatedWebPWriter::writeFrame(const ImageView image, const Duration duration)
	{
		return detail::Animation::Write(pImpl, m_error, image, duration);
	}

	bool AnimatedWebPWriter::writeFrame(const Image& image, const Duration duration)
	{
		return writeFrame(ImageView{ image }, duration);
	}

	bool AnimatedWebPWriter::writeFrame(const AnimatedImageFrame& frame)
	{
		return writeFrame(frame.image, frame.duration);
	}

	bool AnimatedWebPWriter::close()
	{
		return detail::Animation::Close(pImpl, m_error);
	}

	void AnimatedWebPWriter::cancel() noexcept
	{
		pImpl.reset();
		m_error = ErrorCode::None_;
	}

	AnimatedImageEncodeError AnimatedWebPWriter::error() const noexcept
	{
		return m_error;
	}

	bool AnimatedWebPWriter::openImpl(const FilePathView path, IWriter* writer, const Size size, const AnimatedWebPWriterOptions& options)
	{
		return detail::Animation::Open(pImpl, m_error, path, writer, size, options,
			(options.playCount <= MaxPlays), Size{ WEBP_MAX_DIMENSION, WEBP_MAX_DIMENSION });
	}
}

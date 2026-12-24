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

# include "IAnimatedImageDecoder.hpp"
# include "WebP/AnimatedWebPDecoder.hpp"
# include "../../ThirdParty/wuffs/WuffsCodecs.hpp"
# include <Siv3D/AnimatedImageReader.hpp>
# include <Siv3D/AnimatedImageDecoder.hpp>
# include <Siv3D/BinaryFileReader.hpp>
# include <cstring>

namespace s3d
{
	bool detail::IAnimatedImageDecoder::setCanvasSize(const uint32 width, const uint32 height) noexcept
	{
		if ((width == 0) || (height == 0) || (Image::MaxWidth < width) || (Image::MaxHeight < height))
		{
			m_error = AnimatedImageDecodeError::InvalidData;
			return false;
		}
		m_imageSize = Size{ static_cast<int32>(width), static_cast<int32>(height) };
		m_imageBytes = (static_cast<uint64>(width) * height * sizeof(Color));
		m_frameCapacity = (m_options.maxDecodedBytes / m_imageBytes);
		if ((m_mode != AnimationDecodeMode::Metadata) && (m_frameCapacity == 0))
		{
			m_error = AnimatedImageDecodeError::DecodedBytesLimitExceeded;
			return false;
		}
		return true;
	}

	AnimatedImageReadStatus detail::IAnimatedImageDecoder::readFrame(AnimatedImageFrame& frame)
	{
		if (m_error != AnimatedImageDecodeError::None)
		{
			return AnimatedImageReadStatus::Error;
		}
		if (m_endOfData)
		{
			return AnimatedImageReadStatus::EndOfStream;
		}

		try
		{
			if (not m_hasFrameConfig)
			{
				if (const auto status = loadFrameConfig(); status != AnimatedImageReadStatus::Frame)
				{
					return status;
				}
			}

			if (m_mode != AnimationDecodeMode::Metadata)
			{
				// 終端を確認した後で判定する。逐次読み込みでは、返却する 1 枚だけを計上する。
				if (m_options.maxFrames <= m_frameCount)
				{
					return fail(AnimatedImageDecodeError::TooManyFrames);
				}
				if ((m_mode == AnimationDecodeMode::AllFrames) && (m_frameCapacity <= m_frameCount))
				{
					return fail(AnimatedImageDecodeError::DecodedBytesLimitExceeded);
				}
				if (const auto status = decodeFrame(); status != AnimatedImageReadStatus::Frame)
				{
					return status;
				}

				frame.image = m_canvas;
				if (m_options.premultiplyAlpha)
				{
					frame.image.premultiplyAlpha();
				}
				frame.duration = m_duration;
			}
			++m_frameCount;
			m_hasFrameConfig = false;
			return AnimatedImageReadStatus::Frame;
		}
		catch (const std::bad_alloc&)
		{
			return fail(AnimatedImageDecodeError::OutOfMemory);
		}
	}

	namespace
	{
		using detail::AnimationDecodeMode;
		using detail::IAnimatedImageDecoder;

		// 先読み・巻き戻しができない Reader でも、識別に使ったバイトをそのまま各形式に渡す。
		[[nodiscard]]
		std::unique_ptr<IAnimatedImageDecoder> OpenDecoder(std::unique_ptr<IReader> reader,
			const AnimatedImageDecodeOptions& options, const AnimationDecodeMode mode, AnimatedImageDecodeError& error)
		{
			if (not reader || not *reader)
			{
				error = AnimatedImageDecodeError::ReadError;
				return{};
			}

			const int64 pos = reader->getPos();
			const int64 size = reader->size();
			if ((pos < 0) || (size < pos))
			{
				error = AnimatedImageDecodeError::ReadError;
				return{};
			}

			uint8 header[12];
			const int64 count = Min<int64>((size - pos), sizeof(header));
			if (not reader->readFully(header, count))
			{
				error = AnimatedImageDecodeError::ReadError;
				return{};
			}

			static constexpr uint8 PNGSignature[] = { 0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A };
			std::unique_ptr<IAnimatedImageDecoder> decoder;
			if ((count == 12) && (std::memcmp(header, "RIFF", 4) == 0) && (std::memcmp((header + 8), "WEBP", 4) == 0))
			{
				decoder = detail::MakeAnimatedWebPDecoder(std::move(reader), header, options, mode);
			}
			else if (((6 <= count) && ((std::memcmp(header, "GIF87a", 6) == 0) || (std::memcmp(header, "GIF89a", 6) == 0)))
				|| ((8 <= count) && (std::memcmp(header, PNGSignature, 8) == 0)))
			{
				decoder = detail::MakeWuffsAnimatedDecoder(std::move(reader),
					{ header, static_cast<size_t>(count) }, options, mode);
			}
			else
			{
				error = AnimatedImageDecodeError::InvalidFormat;
				return{};
			}
			error = decoder->error();
			return decoder;
		}

		[[nodiscard]]
		AnimatedImageDecodeResult Decode(std::unique_ptr<IReader> reader, const AnimatedImageDecodeOptions& options)
		{
			try
			{
				AnimatedImageDecodeResult result;
				auto decoder = OpenDecoder(std::move(reader), options, AnimationDecodeMode::AllFrames, result.error);
				if (not decoder || (result.error != AnimatedImageDecodeError::None))
				{
					return result;
				}
				if (const uint32 count = decoder->reserveFrameCount())
				{
					result.image.frames.reserve(count);
				}
				for (;;)
				{
					AnimatedImageFrame frame;
					const auto status = decoder->readFrame(frame);
					if (status == AnimatedImageReadStatus::Frame)
					{
						result.image.frames.push_back(std::move(frame));
						continue;
					}
					if (status == AnimatedImageReadStatus::Error)
					{
						return{ {}, decoder->error() };
					}
					result.image.playCount = ((result.image.size() == 1) ? 1 : decoder->playCount());
					return result;
				}
			}
			catch (const std::bad_alloc&)
			{
				return{ {}, AnimatedImageDecodeError::OutOfMemory };
			}
		}

		[[nodiscard]]
		Optional<AnimatedImageInfo> GetInfo(std::unique_ptr<IReader> reader)
		{
			try
			{
				AnimatedImageDecodeError error;
				auto decoder = OpenDecoder(std::move(reader), {}, AnimationDecodeMode::Metadata, error);
				if (not decoder || (error != AnimatedImageDecodeError::None))
				{
					return none;
				}
				AnimatedImageInfo info;
				info.imageSize = decoder->imageSize();
				AnimatedImageFrame frame;
				while (decoder->readFrame(frame) == AnimatedImageReadStatus::Frame)
				{
					++info.frameCount;
				}
				if (decoder->error() != AnimatedImageDecodeError::None)
				{
					return none;
				}
				info.duration = decoder->metadataDuration();
				info.playCount = ((info.frameCount == 1) ? 1 : decoder->playCount());
				return info;
			}
			catch (const std::bad_alloc&)
			{
				return none;
			}
		}
	}

	class AnimatedImageReader::AnimatedImageReaderDetail
	{
	public:

		[[nodiscard]]
		bool open(
			std::unique_ptr<IReader> reader,
			const AnimatedImageDecodeOptions& options)
		{
			close();

			try
			{
				m_decoder = OpenDecoder(std::move(reader), options, AnimationDecodeMode::Stream, m_error);
				m_isOpen = (m_error == AnimatedImageDecodeError::None);
				return m_isOpen;
			}
			catch (const std::bad_alloc&)
			{
				m_decoder.reset();
				m_error = AnimatedImageDecodeError::OutOfMemory;
				return false;
			}
		}

		void close() noexcept
		{
			m_decoder.reset();
			m_error = AnimatedImageDecodeError::None;
			m_isOpen = false;
		}

		[[nodiscard]]
		bool isOpen() const noexcept
		{
			return m_isOpen;
		}

		[[nodiscard]]
		Size imageSize() const noexcept
		{
			return m_decoder ? m_decoder->imageSize() : Size{ 0, 0 };
		}

		[[nodiscard]]
		uint32 playCount() const noexcept
		{
			return m_decoder ? m_decoder->playCount() : 0;
		}

		AnimatedImageReadStatus readFrame(AnimatedImageFrame& frame)
		{
			if (not m_isOpen)
			{
				if (m_error == AnimatedImageDecodeError::None)
				{
					m_error = AnimatedImageDecodeError::ReadError;
				}

				return AnimatedImageReadStatus::Error;
			}

			const AnimatedImageReadStatus status =
				m_decoder->readFrame(frame);

			if (status == AnimatedImageReadStatus::Error)
			{
				m_error = m_decoder->error();
				m_isOpen = false;
			}

			return status;
		}

		[[nodiscard]]
		AnimatedImageDecodeError error() const noexcept
		{
			return m_error;
		}

	private:

		std::unique_ptr<IAnimatedImageDecoder> m_decoder;

		AnimatedImageDecodeError m_error = AnimatedImageDecodeError::None;

		bool m_isOpen = false;
	};

	AnimatedImageReader::AnimatedImageReader()
		: pImpl{ std::make_unique<AnimatedImageReaderDetail>() } {}

	AnimatedImageReader::AnimatedImageReader(
		const FilePathView path,
		const AnimatedImageDecodeOptions& options)
		: AnimatedImageReader{}
	{
		open(path, options);
	}

	AnimatedImageReader::AnimatedImageReader(
		std::unique_ptr<IReader> reader,
		const AnimatedImageDecodeOptions& options)
		: AnimatedImageReader{}
	{
		open(std::move(reader), options);
	}

	AnimatedImageReader::AnimatedImageReader(AnimatedImageReader&& other) noexcept = default;

	AnimatedImageReader::~AnimatedImageReader() = default;

	AnimatedImageReader& AnimatedImageReader::operator =(AnimatedImageReader&& other) noexcept = default;

	bool AnimatedImageReader::open(
		const FilePathView path,
		const AnimatedImageDecodeOptions& options)
	{
		return open(std::make_unique<BinaryFileReader>(path), options);
	}

	bool AnimatedImageReader::open(
		std::unique_ptr<IReader> reader,
		const AnimatedImageDecodeOptions& options)
	{
		if (not pImpl)
		{
			pImpl = std::make_unique<AnimatedImageReaderDetail>();
		}

		return pImpl->open(
			std::move(reader),
			options);
	}

	void AnimatedImageReader::close()
	{
		if (pImpl)
		{
			pImpl->close();
		}
	}

	bool AnimatedImageReader::isOpen() const noexcept
	{
		return (pImpl && pImpl->isOpen());
	}

	AnimatedImageReader::operator bool() const noexcept
	{
		return isOpen();
	}

	Size AnimatedImageReader::imageSize() const noexcept
	{
		return pImpl ? pImpl->imageSize() : Size{ 0, 0 };
	}

	uint32 AnimatedImageReader::playCount() const noexcept
	{
		return pImpl ? pImpl->playCount() : 0;
	}

	AnimatedImageReadStatus AnimatedImageReader::readFrame(
		AnimatedImageFrame& frame)
	{
		return pImpl
			? pImpl->readFrame(frame)
			: AnimatedImageReadStatus::Error;
	}

	AnimatedImageReadResult AnimatedImageReader::readFrame()
	{
		AnimatedImageReadResult result;
		result.status = readFrame(result.frame);
		result.error = error();
		return result;
	}

	AnimatedImageDecodeError AnimatedImageReader::error() const noexcept
	{
		return pImpl
			? pImpl->error()
			: AnimatedImageDecodeError::None;
	}

	Optional<AnimatedImageInfo> GetAnimatedImageInfo(
		const FilePathView path)
	{
		return GetInfo(std::make_unique<BinaryFileReader>(path));
	}

	Optional<AnimatedImageInfo> GetAnimatedImageInfo(
		std::unique_ptr<IReader> reader)
	{
		return GetInfo(std::move(reader));
	}

	AnimatedImageDecodeResult DecodeAnimatedImage(
		const FilePathView path,
		const AnimatedImageDecodeOptions& options)
	{
		return Decode(
			std::make_unique<BinaryFileReader>(path),
			options);
	}

	AnimatedImageDecodeResult DecodeAnimatedImage(
		std::unique_ptr<IReader> reader,
		const AnimatedImageDecodeOptions& options)
	{
		return Decode(
			std::move(reader),
			options);
	}
}

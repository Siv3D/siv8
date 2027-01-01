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

# include "AnimatedWebPDecoder.hpp"
# include <Siv3D/2DShapes.hpp>
# include <ThirdParty-prebuilt/libwebp/webp/decode.h>
# include <cstring>

namespace s3d::detail
{
	namespace
	{
		using Status = AnimatedImageReadStatus;
		using DecodeError = AnimatedImageDecodeError;

		[[nodiscard]]
		uint32 Read24(const uint8* p) noexcept
		{
			return (p[0] | (p[1] << 8) | (p[2] << 16));
		}

		[[nodiscard]]
		uint32 Read32(const uint8* p) noexcept
		{
			return (Read24(p) | (static_cast<uint32>(p[3]) << 24));
		}

		struct Chunk
		{
			uint8 header[8];

			[[nodiscard]]
			bool is(const char (&tag)[5]) const noexcept
			{
				return (std::memcmp(header, tag, 4) == 0);
			}

			[[nodiscard]] uint32 size() const noexcept { return Read32(header + 4); }
			[[nodiscard]] int64 paddedSize() const noexcept { return (static_cast<int64>(size()) + (size() & 1)); }
		};

		// libwebp の MODE_RGBA と同じ整数丸めで未乗算の画素を合成する。
		[[nodiscard]]
		Color Over(const Color src, const Color dst) noexcept
		{
			if (src.a == 255)
			{
				return src;
			}
			if (src.a == 0)
			{
				return dst;
			}
			const uint32 weight = ((dst.a * (256u - src.a)) >> 8);
			const uint32 alpha = (src.a + weight);
			const uint32 scale = ((1u << 24) / alpha);
			const auto mix = [=](const uint32 s, const uint32 d)
			{
				return (((s * src.a + d * weight) * scale) >> 24);
			};
			return Color{ mix(src.r, dst.r), mix(src.g, dst.g), mix(src.b, dst.b), alpha };
		}

		class AnimatedWebPDecoder final : public IAnimatedImageDecoder
		{
		public:

			AnimatedWebPDecoder(std::unique_ptr<IReader> reader, const uint8 (&header)[12],
				const AnimatedImageDecodeOptions& options, const AnimationDecodeMode mode)
				: IAnimatedImageDecoder{ options, mode }
				, m_reader{ std::move(reader) }
				, m_input{ *m_reader }
				, m_pos{ m_input.getPos() }
			{
				initialize(header);
			}

			// ImageInfo の取得時だけ、所有権を移さず、読み込み位置も変えない。
			explicit AnimatedWebPDecoder(const IReader& input)
				: IAnimatedImageDecoder{ {}, AnimationDecodeMode::Metadata }
				, m_input{ input }
				, m_pos{ input.getPos() }
			{
				uint8 header[12];
				if (read(header, sizeof(header)))
				{
					initialize(header);
				}
			}

			[[nodiscard]]
			uint32 playCount() const noexcept override { return m_playCount; }

			[[nodiscard]]
			Duration metadataDuration() const noexcept override
			{
				return Duration{ static_cast<double>(m_totalMilliseconds) / 1000.0 };
			}

		private:

			std::unique_ptr<IReader> m_reader;
			const IReader& m_input;
			int64 m_pos;
			int64 m_end = 0;
			int64 m_frameEnd = 0;
			uint32 m_playCount = 0;
			uint64 m_totalMilliseconds = 0;
			bool m_hasAnimation = false;
			Rect m_rect{ 0, 0, 0, 0 };
			uint8 m_flags = 0;
			Rect m_disposed{ 0, 0, 0, 0 };
			bool m_clearCanvas = true;
			std::unique_ptr<uint8[]> m_compressed;
			size_t m_compressedCapacity = 0;
			std::unique_ptr<Color[]> m_overlay;
			size_t m_overlayCapacity = 0;

			[[nodiscard]]
			bool read(void* dst, const int64 size)
			{
				if (not (m_reader ? m_reader->readFully(dst, size) : m_input.lookaheadFully(dst, m_pos, size)))
				{
					m_error = DecodeError::ReadError;
					return false;
				}
				m_pos += size;
				return true;
			}

			[[nodiscard]]
			bool skip(const int64 size)
			{
				if (m_reader && size && (m_reader->skip(size) != (m_pos + size)))
				{
					m_error = DecodeError::ReadError;
					return false;
				}
				m_pos += size;
				return true;
			}

			// ヘッダとパディングを含め、親の RIFF または ANMF 内に収まることを先に確認する。
			[[nodiscard]]
			bool readChunk(Chunk& chunk, const int64 end)
			{
				if (((end - m_pos) < 8) || (not read(chunk.header, 8)) || ((end - m_pos) < chunk.paddedSize()))
				{
					if (m_error == DecodeError::None)
					{
						m_error = DecodeError::InvalidData;
					}
					return false;
				}
				return true;
			}

			void initialize(const uint8 (&header)[12])
			{
				const uint32 size = Read32(header + 4);
				if ((size < 12) || (size % 2) || (0xFFFF'FFF6u < size))
				{
					m_error = DecodeError::InvalidData;
					return;
				}
				if ((m_input.size() - m_pos) < (size - 4))
				{
					m_error = DecodeError::TruncatedInput;
					return;
				}
				m_end = (m_pos + (size - 4));
				Chunk chunk;
				if (not readChunk(chunk, m_end))
				{
					return;
				}
				if (chunk.is("VP8 ") || chunk.is("VP8L"))
				{
					m_error = DecodeError::NotAnimated;
					return;
				}
				if ((not chunk.is("VP8X")) || (chunk.size() != 10))
				{
					m_error = DecodeError::InvalidData;
					return;
				}
				uint8 extended[10];
				if (not read(extended, sizeof(extended)))
				{
					return;
				}
				if (not (extended[0] & 0x02))
				{
					m_error = DecodeError::NotAnimated;
					return;
				}
				if ((not setCanvasSize((Read24(extended + 4) + 1), (Read24(extended + 7) + 1)))
					|| (loadFrameConfig() != Status::Frame) || (m_mode == AnimationDecodeMode::Metadata))
				{
					return;
				}
				if (m_options.maxWorkingMemoryBytes < (2 * m_imageBytes))
				{
					m_error = DecodeError::WorkingMemoryLimitExceeded;
					return;
				}
				m_canvas = Image{ m_imageSize, Color{ 0, 0 } };
			}

			Status loadFrameConfig() override
			{
				while (m_pos < m_end)
				{
					Chunk chunk;
					if (not readChunk(chunk, m_end))
					{
						return Status::Error;
					}
					if (chunk.is("ANIM"))
					{
						if (m_hasAnimation || (chunk.size() != 6))
						{
							return fail(DecodeError::InvalidData);
						}
						uint8 anim[6];
						if (not read(anim, sizeof(anim)))
						{
							return Status::Error;
						}
						// 背景色はヒント。初期背景と破棄領域には libwebp と同様に透明黒を使う。
						m_playCount = (anim[4] | (anim[5] << 8));
						m_hasAnimation = true;
					}
					else if (chunk.is("ANMF"))
					{
						if ((not m_hasAnimation) || (chunk.size() < 16) || (chunk.size() % 2))
						{
							return fail(DecodeError::InvalidData);
						}
						m_frameEnd = (m_pos + chunk.size());
						uint8 frame[16];
						if (not read(frame, sizeof(frame)))
						{
							return Status::Error;
						}
						m_rect = Rect{ static_cast<int32>(Read24(frame) * 2), static_cast<int32>(Read24(frame + 3) * 2),
							static_cast<int32>(Read24(frame + 6) + 1), static_cast<int32>(Read24(frame + 9) + 1) };
						if ((m_imageSize.x < (m_rect.x + m_rect.w)) || (m_imageSize.y < (m_rect.y + m_rect.h)))
						{
							return fail(DecodeError::InvalidData);
						}
						const uint32 milliseconds = Read24(frame + 12);
						m_hasFrameConfig = true;
						if (m_mode == AnimationDecodeMode::Metadata)
						{
							m_totalMilliseconds += milliseconds;
							return readImage();
						}
						m_duration = Duration{ milliseconds / 1000.0 };
						m_flags = frame[15];
						return Status::Frame;
					}
					else if (chunk.is("VP8X") || chunk.is("VP8 ") || chunk.is("VP8L") || chunk.is("ALPH"))
					{
						return fail(DecodeError::InvalidData);
					}
					else if (not skip(chunk.paddedSize()))
					{
						return Status::Error;
					}
				}
				if (not m_frameCount)
				{
					return fail(DecodeError::InvalidData);
				}
				m_endOfData = true;
				return Status::EndOfStream;
			}

			Status decodeFrame() override
			{
				// 保持中の出力 1 枚とキャンバスに加え、現在の ANMF だけを読み込む。
				const size_t size = static_cast<size_t>(m_frameEnd - m_pos);
				const uint64 budget = (m_options.maxWorkingMemoryBytes - 2 * m_imageBytes);
				if (budget < size)
				{
					return fail(DecodeError::WorkingMemoryLimitExceeded);
				}
				// 前の大きな圧縮データの容量が次の合成領域を圧迫する場合は、読み込む前に縮小する。
				const bool mayBlend = (not m_clearCanvas && not (m_flags & 2));
				const size_t overlayBytes = (static_cast<size_t>(m_rect.w) * m_rect.h * sizeof(Color));
				if ((m_compressedCapacity < size)
					|| (mayBlend && (size < m_compressedCapacity) && (budget < (m_compressedCapacity + overlayBytes))))
				{
					if (budget < (size + m_overlayCapacity * sizeof(Color)))
					{
						m_overlay.reset();
						m_overlayCapacity = 0;
					}
					m_compressed.reset();
					m_compressed = std::make_unique_for_overwrite<uint8[]>(size);
					m_compressedCapacity = size;
				}
				return readImage();
			}

			// ANMF 内の画像は VP8L または [ALPH +] VP8。情報だけなら圧縮データの先頭だけを調べる。
			Status readImage()
			{
				const bool metadata = (m_mode == AnimationDecodeMode::Metadata);
				bool hasAlpha = false;
				bool hasImage = false;
				size_t length = 0;
				WebPBitstreamFeatures features{};
				while (m_pos < m_frameEnd)
				{
					Chunk chunk;
					if (not readChunk(chunk, m_frameEnd))
					{
						return Status::Error;
					}
					const bool alpha = chunk.is("ALPH");
					const bool lossless = chunk.is("VP8L");
					if (not (alpha || lossless || chunk.is("VP8 ")))
					{
						if (not skip(chunk.paddedSize()))
						{
							return Status::Error;
						}
						continue;
					}
					const uint32 required = (alpha ? 1 : (lossless ? 5 : 10));
					if (hasImage || (hasAlpha && (alpha || lossless)) || (chunk.size() < required))
					{
						return fail(DecodeError::InvalidData);
					}

					uint8 prefix[18];
					uint8* const dst = (metadata ? prefix : (m_compressed.get() + length));
					const int64 count = (metadata ? required : chunk.paddedSize());
					std::memcpy(dst, chunk.header, 8);
					if ((not read((dst + 8), count)) || (not skip(chunk.paddedSize() - count)))
					{
						return Status::Error;
					}
					length += (8 + count);
					if (alpha)
					{
						hasAlpha = true;
						continue;
					}
					// 画像本体のサイズは ANMF と独立に符号化される。直接書き込む前に両者を照合する。
					if ((::WebPGetFeatures(dst, (8 + required), &features) != VP8_STATUS_OK)
						|| (features.width != m_rect.w) || (features.height != m_rect.h))
					{
						return fail(DecodeError::InvalidData);
					}
					hasImage = true;
				}
				if (not hasImage)
				{
					return fail(DecodeError::InvalidData);
				}
				return (metadata ? Status::Frame : composite(length, (hasAlpha || features.has_alpha), (features.format == 2)));
			}

			Status composite(const size_t length, const bool hasAlpha, const bool lossless)
			{
				const bool full = (m_rect.size == m_imageSize);
				const bool replace = ((m_flags & 2) != 0);
				const bool independent = (m_clearCanvas || (full && (replace || not hasAlpha)));
				// ALPH のない VP8 は不透明。VP8L のアルファフラグはヒントなので画素を確認する。
				const bool blend = (not independent && not replace && (hasAlpha || lossless));
				const size_t pixels = (static_cast<size_t>(m_rect.w) * m_rect.h);

				// 上書きのときはキャンバスに直接展開する。合成が必要なときだけ矩形分の領域を使う。
				if (blend && (m_overlayCapacity < pixels))
				{
					const uint64 needed = (2 * m_imageBytes + pixels * sizeof(Color));
					if (m_options.maxWorkingMemoryBytes < (needed + m_compressedCapacity))
					{
						return fail(DecodeError::WorkingMemoryLimitExceeded);
					}
					m_overlay.reset();
					m_overlay = std::make_unique_for_overwrite<Color[]>(pixels);
					m_overlayCapacity = pixels;
				}
				if (m_disposed.w && (not (independent && full)))
				{
					m_canvas(m_disposed).fill(Color{ 0, 0 });
				}

				WebPDecoderConfig config;
				if (not ::WebPInitDecoderConfig(&config))
				{
					return fail(DecodeError::UnsupportedFeature);
				}
				config.output.colorspace = MODE_RGBA;
				config.output.is_external_memory = 1;
				auto& rgba = config.output.u.RGBA;
				rgba.rgba = reinterpret_cast<uint8*>(blend ? m_overlay.get() : &m_canvas[m_rect.y, m_rect.x]);
				rgba.stride = static_cast<int32>((blend ? m_rect.w : m_imageSize.x) * sizeof(Color));
				rgba.size = (static_cast<size_t>(m_rect.h - 1) * rgba.stride + m_rect.w * sizeof(Color));
				const auto status = ::WebPDecode(m_compressed.get(), length, &config);
				::WebPFreeDecBuffer(&config.output);
				if (status != VP8_STATUS_OK)
				{
					if (status == VP8_STATUS_OUT_OF_MEMORY)
					{
						return fail(DecodeError::OutOfMemory);
					}
					if (status == VP8_STATUS_UNSUPPORTED_FEATURE)
					{
						return fail(DecodeError::UnsupportedFeature);
					}
					return fail(DecodeError::InvalidData);
				}
				if (blend)
				{
					// 破棄した領域は半開区間。そこだけ透明画素の RGB も含めて新しい画素を使う。
					for (int32 y = 0; y < m_rect.h; ++y)
					{
						const Color* src = (m_overlay.get() + y * m_rect.w);
						Color* dst = &m_canvas[(m_rect.y + y), m_rect.x];
						for (int32 x = 0; x < m_rect.w; ++x)
						{
							dst[x] = (m_disposed.containsIndex((m_rect.x + x), (m_rect.y + y))
								? src[x] : Over(src[x], dst[x]));
						}
					}
				}
				const bool dispose = ((m_flags & 1) != 0);
				m_disposed = (dispose ? m_rect : Rect{ 0, 0, 0, 0 });
				m_clearCanvas = (dispose && (independent || full));
				return Status::Frame;
			}
		};
	}

	std::unique_ptr<IAnimatedImageDecoder> MakeAnimatedWebPDecoder(std::unique_ptr<IReader> reader,
		const uint8 (&header)[12], const AnimatedImageDecodeOptions& options, const AnimationDecodeMode mode)
	{
		return std::make_unique<AnimatedWebPDecoder>(std::move(reader), header, options, mode);
	}

	Optional<ImageInfo> GetAnimatedWebPImageInfo(const IReader& reader)
	{
		AnimatedWebPDecoder decoder{ reader };
		AnimatedImageFrame frame;
		if (decoder.readFrame(frame) != Status::Frame)
		{
			return none;
		}
		const auto next = decoder.readFrame(frame);
		if (next == Status::Error)
		{
			return none;
		}
		return ImageInfo{ decoder.imageSize(), ImageFormat::WebP, ImagePixelFormat::R8G8B8A8, (next == Status::Frame) };
	}
}

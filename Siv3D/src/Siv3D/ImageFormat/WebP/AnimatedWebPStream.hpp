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

# pragma once
# include <Siv3D/2DShapes.hpp>
# include <Siv3D/AnimatedImageEncodeError.hpp>
# include <Siv3D/Optional.hpp>
# include <ThirdParty-prebuilt/libwebp/webp/encode.h>

namespace s3d
{
	class IWriter;

	namespace detail
	{
		class AnimatedWebPStream
		{
		public:

			AnimatedWebPStream() noexcept
			{
				::WebPMemoryWriterInit(&m_frame);
			}

			AnimatedWebPStream(const AnimatedWebPStream&) = delete;
			AnimatedWebPStream& operator =(const AnimatedWebPStream&) = delete;

			~AnimatedWebPStream()
			{
				::WebPMemoryWriterClear(&m_frame);
			}

			[[nodiscard]]
			AnimatedImageEncodeError open(IWriter& writer, Size size, Optional<int32> lossyQuality, uint32 playCount) noexcept;

			// pixels は偶数座標から始まる rect の左上の未乗算 RGBA8。先頭と非可逆圧縮時は全面を渡す。
			[[nodiscard]]
			AnimatedImageEncodeError writeFrame(Rect rect, const Color* pixels, size_t strideBytes, uint32 milliseconds) noexcept;

			[[nodiscard]]
			AnimatedImageEncodeError close() noexcept;

			[[nodiscard]]
			size_t frameCount() const noexcept
			{
				return m_frames;
			}

		private:

			IWriter* m_writer = nullptr;
			WebPMemoryWriter m_frame;
			Optional<int32> m_lossyQuality;
			Size m_size{};
			int64 m_start = 0;
			size_t m_frames = 0;
			uint32 m_fileSize = 0;
			uint32 m_playCount = 0;
			bool m_hasAlpha = false;

			[[nodiscard]]
			AnimatedImageEncodeError compressFrame(Size size, const Color* pixels, size_t strideBytes) noexcept;
		};
	}
}

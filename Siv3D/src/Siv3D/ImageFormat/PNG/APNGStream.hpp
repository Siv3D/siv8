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
# include <Siv3D/AnimatedImageEncodeError.hpp>
# include <Siv3D/PNGFilter.hpp>
# include <Siv3D/2DShapes.hpp>

namespace s3d
{
	class IWriter;

	namespace detail
	{
		class APNGStream
		{
		public:

			APNGStream() = default;
			APNGStream(const APNGStream&) = delete;
			APNGStream& operator =(const APNGStream&) = delete;

			// frameCount が 0 のときだけ close() で acTL を書き戻す。
			[[nodiscard]]
			AnimatedImageEncodeError open(IWriter& writer, Size size, PNGFilter filter,
				int32 compressionLevel, uint32 playCount, uint32 frameCount) noexcept;

			// pixels は rect 左上の未乗算 RGBA8。最初のフレームはキャンバス全体を渡す。
			[[nodiscard]]
			AnimatedImageEncodeError writeFrame(Rect rect, const Color* pixels, size_t strideBytes,
				uint16 numerator, uint16 denominator) noexcept;

			[[nodiscard]]
			AnimatedImageEncodeError close() noexcept;

			[[nodiscard]] uint32 frameCount() const noexcept { return m_frames; }

		private:

			IWriter* m_writer = nullptr;
			Size m_size{};
			PNGFilter m_filter = PNGFilter::Default;
			int32 m_compressionLevel = 0;
			uint32 m_playCount = 0;
			uint32 m_declaredFrames = 0;
			uint32 m_frames = 0;
			uint32 m_sequence = 0;
			int64 m_controlPos = 0;

			[[nodiscard]]
			AnimatedImageEncodeError compressFrame(Size size, const Color* pixels, size_t strideBytes) noexcept;

			[[nodiscard]]
			AnimatedImageEncodeError writeImageData(const uint8* data, size_t length) noexcept;
		};
	}
}

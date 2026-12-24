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
# include <Siv3D/AnimatedGIFOptions.hpp>
# include <Siv3D/Image.hpp>
# include <Siv3D/2DShapes.hpp>
# include <ThirdParty/cgif/cgif_raw.h>
# include <array>
# include <span>

namespace s3d
{
	class IWriter;

	namespace detail
	{
		// 透過色は高々 1 色。cgif の引数は非 const だが、インデックスは読み取り専用で使う。
		[[nodiscard]]
		bool WriteGIF(IWriter& writer, Size size, std::span<const Color> palette, std::span<uint8> indices);

		// cgif のコールバックが this を保持する。writer は close() または cancel() まで借用する。
		class GIFStream
		{
		public:

			GIFStream() = default;
			GIFStream(const GIFStream&) = delete;
			GIFStream(GIFStream&&) = delete;
			GIFStream& operator =(const GIFStream&) = delete;
			GIFStream& operator =(GIFStream&&) = delete;

			~GIFStream()
			{
				cancel();
			}

			[[nodiscard]]
			bool open(IWriter& writer, Size size, std::span<const Color> globalPalette, uint32 playCount) noexcept
			{
				return openImpl(writer, size, globalPalette, playCount, true);
			}

			// indices は rect 内を行ごとに隙間なく並べる。入力はこの呼び出し中に消費する。
			// localPalette が空なら共通パレットを使う。
			[[nodiscard]]
			bool writeFrame(Rect rect, std::span<uint8> indices, std::span<const Color> localPalette,
				uint16 delay, bool restoreBackground) noexcept;

			[[nodiscard]]
			bool close() noexcept;

			void cancel() noexcept;

			[[nodiscard]]
			AnimatedGIFEncodeError error() const noexcept
			{
				return m_error;
			}

		private:

			friend bool WriteGIF(IWriter&, Size, std::span<const Color>, std::span<uint8>);

			CGIFRaw* m_gif = nullptr;
			IWriter* m_writer = nullptr;
			AnimatedGIFEncodeError m_error = AnimatedGIFEncodeError::None_;
			int32 m_globalTransparent = -1;
			std::array<uint8, 256 * 3> m_rgb;

			static int WriteChunk(void* context, const uint8* data, size_t size) noexcept;

			[[nodiscard]]
			uint16 packPalette(std::span<const Color> palette, int32& transparent) noexcept;

			[[nodiscard]]
			bool openImpl(IWriter& writer, Size size, std::span<const Color> globalPalette,
				uint32 playCount, bool animated) noexcept;

			[[nodiscard]]
			bool fail(AnimatedGIFEncodeError error) noexcept;
		};
	}
}

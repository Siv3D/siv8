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
# include <Siv3D/AnimatedImageDecodeOptions.hpp>
# include <Siv3D/AnimatedImageReadResult.hpp>
# include <Siv3D/IReader.hpp>

namespace s3d::detail
{
	enum class AnimationDecodeMode
	{
		AllFrames,
		Stream,
		Metadata,
	};

	// 圧縮形式ごとにフレーム情報を読み、未乗算のキャンバスを更新する。
	// 画像の返却、上限と終端の判定は全形式で共通。
	class IAnimatedImageDecoder
	{
	public:

		virtual ~IAnimatedImageDecoder() = default;

		[[nodiscard]] Size imageSize() const noexcept { return m_imageSize; }
		[[nodiscard]] AnimatedImageDecodeError error() const noexcept { return m_error; }
		[[nodiscard]] virtual uint32 playCount() const noexcept = 0;
		[[nodiscard]] virtual Duration metadataDuration() const noexcept = 0;
		[[nodiscard]] virtual uint32 reserveFrameCount() const noexcept { return 0; }

		[[nodiscard]]
		AnimatedImageReadStatus readFrame(AnimatedImageFrame& frame);

	protected:

		IAnimatedImageDecoder(const AnimatedImageDecodeOptions& options, const AnimationDecodeMode mode) noexcept
			: m_options{ options }
			, m_mode{ mode } {}

		[[nodiscard]]
		bool setCanvasSize(uint32 width, uint32 height) noexcept;

		[[nodiscard]]
		AnimatedImageReadStatus fail(const AnimatedImageDecodeError error) noexcept
		{
			m_error = error;
			return AnimatedImageReadStatus::Error;
		}

		AnimatedImageDecodeOptions m_options;
		AnimationDecodeMode m_mode;
		Size m_imageSize{ 0, 0 };
		uint64 m_imageBytes = 0;
		size_t m_frameCount = 0;
		Image m_canvas;
		Duration m_duration{ 0 };
		AnimatedImageDecodeError m_error = AnimatedImageDecodeError::None;
		bool m_hasFrameConfig = false;
		bool m_endOfData = false;

	private:

		virtual AnimatedImageReadStatus loadFrameConfig() = 0;
		virtual AnimatedImageReadStatus decodeFrame() = 0;

		uint64 m_frameCapacity = 0;
	};
}

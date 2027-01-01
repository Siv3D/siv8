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
# include "../AudioReadResult.hpp"
# include <memory>
# include <span>
# include <Siv3D/AudioInfo.hpp>
# include <Siv3D/IReader.hpp>
# include <Siv3D/StereoSampleFloat32.hpp>

namespace s3d::detail
{
	// 入力の現在位置から始まる、全長が既知でシーク可能なネイティブ FLAC を読む。
	class FLACReader
	{
	public:

		[[nodiscard]]
		static Optional<FLACReader> Open(std::unique_ptr<IReader> reader);

		FLACReader(FLACReader&&) noexcept;
		FLACReader& operator =(FLACReader&&) noexcept;
		~FLACReader();

		[[nodiscard]]
		AudioInfo info() const noexcept;

		[[nodiscard]]
		uint64 positionFrames() const noexcept;

		[[nodiscard]]
		bool seekFrame(uint64 frame);

		[[nodiscard]]
		AudioReadResult readFrames(std::span<StereoSampleFloat32> dst);

	private:

		struct Decoder;

		explicit FLACReader(std::unique_ptr<Decoder> decoder) noexcept;

		std::unique_ptr<Decoder> m_decoder;
	};
}

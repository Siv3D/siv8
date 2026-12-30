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
# include <Siv3D/Wave.hpp>

namespace s3d::detail
{
	// 単一の Ogg Vorbis 音源を現在位置から順に復号する。全長を調べるための走査は行わない。
	class OggVorbisReader
	{
	public:

		[[nodiscard]]
		static Optional<OggVorbisReader> Open(std::unique_ptr<IReader> reader);

		OggVorbisReader(OggVorbisReader&&) noexcept;
		OggVorbisReader& operator =(OggVorbisReader&&) noexcept;
		~OggVorbisReader();

		[[nodiscard]]
		AudioInfo info() const noexcept;

		[[nodiscard]]
		uint64 positionFrames() const noexcept;

		[[nodiscard]]
		AudioReadResult readFrames(std::span<StereoSampleFloat32> dst);

		[[nodiscard]]
		Wave readRemaining();

		// 元の入力位置へ戻し、ヘッダから復号状態を作り直す。
		[[nodiscard]]
		bool rewind();

	private:

		explicit OggVorbisReader(std::unique_ptr<IReader> reader);

		struct Decoder;

		std::unique_ptr<IReader> m_reader;
		int64 m_start;
		std::unique_ptr<Decoder> m_decoder;
	};
}

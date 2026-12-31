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

		// 再生用。先頭と末尾から原音の全フレーム数を確定できない場合は失敗する。
		[[nodiscard]]
		static Optional<OggVorbisReader> OpenForStreaming(std::unique_ptr<IReader> reader);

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

		// 復号の開始前に指定すると、周回時にイントロの再復号を省くための位置を 1 つ記録する。
		// 既にその位置を復号済みで、履歴を作るために巻き戻しが必要な場合は false を返す。
		bool setLoopStart(uint64 frame) noexcept;

		// 復号後の原音フレームで位置を指定する。全長を超えると終端まで読み、false を返す。
		[[nodiscard]]
		bool seekFrame(uint64 frame);

		// 復元位置から最大 maxFrames だけ読み飛ばす。途中のパケット境界で次の巡回に譲ることがある。
		// 成功時は positionFrames() で到達を確認する。途中からも読み取りや再シークが可能。
		[[nodiscard]]
		bool seekTowards(uint64 frame, uint64 maxFrames);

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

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
	// Xing / Info の総数またはフレーム走査で全長を確定し、遅延と余白を除いた原音位置を扱う。
	class MP3Reader
	{
	public:

		[[nodiscard]]
		static Optional<MP3Reader> Open(std::unique_ptr<IReader> reader);

		MP3Reader(MP3Reader&&) noexcept;
		MP3Reader& operator =(MP3Reader&&) noexcept;
		~MP3Reader();

		[[nodiscard]]
		AudioInfo info() const noexcept;

		[[nodiscard]]
		uint64 positionFrames() const noexcept;

		[[nodiscard]]
		bool seekFrame(uint64 frame);

		[[nodiscard]]
		AudioReadResult readFrames(std::span<StereoSampleFloat32> dst);

		// 最大 maxFrames だけ進め、長いシークでは他の音源に補充の機会を譲る。
		[[nodiscard]]
		bool seekTowards(uint64 frame, uint64 maxFrames);

		// ループ開始位置を含むパケットの復号直前に、再開に必要な状態を保存する。
		// 既にその位置を復号済みで、履歴を作るために巻き戻しが必要な場合は false を返す。
		bool setLoopStart(uint64 frame) noexcept;

	private:

		struct Decoder;

		explicit MP3Reader(std::unique_ptr<Decoder> decoder) noexcept;

		std::unique_ptr<Decoder> m_decoder;
	};
}

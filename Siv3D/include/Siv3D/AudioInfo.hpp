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
# include "AudioFormat.hpp"
# include "Optional.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	AudioInfo
	//
	////////////////////////////////////////////////////////////////

	/// @brief 音声ファイルの情報
	struct AudioInfo
	{
		/// @brief 音声のエンコード形式
		AudioFormat audioFormat = AudioFormat::Unknown;

		/// @brief Wave に変換する前のチャンネル数
		uint32 channels = 0;

		/// @brief サンプルレート（Hz）
		uint32 sampleRate = 0;

		/// @brief ヘッダから分かる PCM フレーム数。不明な場合は none
		/// @remark 1 フレームは全チャンネルの同じ時刻のサンプルです。例えば 48,000 Hz で 2 秒なら、モノラルでもステレオでも 96,000 フレームです。
		Optional<uint64> frameCount;
	};
}

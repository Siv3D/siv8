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
# include "Types.hpp"

namespace s3d
{
	struct FormatData;

	/// @brief WAV に格納するサンプル形式とチャンネル数
	/// @remark モノラルでは左右の平均を使います。整数 PCM は振幅を [-1, 1] に収め、NaN は無音として扱います。
	/// Float32 は [-1, 1] を超える振幅もそのまま保存し、NaN や無限大も置き換えません。
	enum class WAVSaveFormat
	{
		PCM8Mono,

		PCM8Stereo,

		PCM16Mono,
	
		PCM16Stereo,
	
		PCM24Mono,

		PCM24Stereo,
	
		PCM32Mono,

		PCM32Stereo,

		/// @brief 32 ビット浮動小数点、モノラル
		Float32Mono,

		/// @brief 32 ビット浮動小数点、ステレオ
		Float32Stereo,

		Default = PCM16Stereo,
	};

	////////////////////////////////////////////////////////////////
	//
	//	Formatter
	//
	////////////////////////////////////////////////////////////////

	void Formatter(FormatData& formatData, const WAVSaveFormat value);
}

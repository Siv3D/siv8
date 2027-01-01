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

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	AudioPlaybackOptions
	//
	////////////////////////////////////////////////////////////////

	/// @brief 音声の再生時の音量、左右のバランス、再生速度です。
	/// @remark 範囲外の値を指定すると再生要求は失敗します。
	struct AudioPlaybackOptions
	{
		/// @brief 音量の倍率。0 以上の float で表せる範囲。1 で原音の音量、0 でも再生は進みます。
		double volume = 1.0;

		/// @brief 左右のバランス（−1 ～ 1）。0 で原音のまま、−1 で左だけ、1 で右だけになります。
		double pan = 0.0;

		/// @brief 再生速度の倍率（0.25 ～ 4）。1 で等速。速度に応じて音の高さも変わります。
		double speed = 1.0;
	};
}

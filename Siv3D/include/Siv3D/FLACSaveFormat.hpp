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

	////////////////////////////////////////////////////////////////
	//
	//	FLACSaveFormat
	//
	////////////////////////////////////////////////////////////////

	/// @brief FLAC に格納する整数 PCM のビット深度とチャンネル数
	/// @remark 振幅を −1～1 に制限して整数化します。FLAC はこの整数値を可逆圧縮します。
	/// モノラルでは左右の平均を使用します。
	enum class FLACSaveFormat : uint8
	{
		/// @brief 16 ビット、モノラル
		PCM16Mono,

		/// @brief 16 ビット、ステレオ
		PCM16Stereo,

		/// @brief 24 ビット、モノラル
		PCM24Mono,

		/// @brief 24 ビット、ステレオ
		PCM24Stereo,

		/// @brief 24 ビット、ステレオ
		Default = PCM24Stereo,
	};

	////////////////////////////////////////////////////////////////
	//
	//	Formatter
	//
	////////////////////////////////////////////////////////////////

	/// @brief FLAC の保存形式を文字列に変換します。
	/// @param formatData 文字列バッファ
	/// @param value FLAC の保存形式
	/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
	void Formatter(FormatData& formatData, FLACSaveFormat value);
}

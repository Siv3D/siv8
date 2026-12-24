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
	//	AIFFSaveFormat
	//
	////////////////////////////////////////////////////////////////

	/// @brief AIFF に格納する符号付き整数 PCM のビット深度とチャンネル数
	/// @remark モノラルでは左右の平均を使います。振幅を [-1, 1] に収め、NaN は無音として扱います。
	enum class AIFFSaveFormat : uint8
	{
		/// @brief 8 ビット、モノラル
		PCM8Mono,

		/// @brief 8 ビット、ステレオ
		PCM8Stereo,

		/// @brief 16 ビット、モノラル
		PCM16Mono,

		/// @brief 16 ビット、ステレオ
		PCM16Stereo,

		/// @brief 24 ビット、モノラル
		PCM24Mono,

		/// @brief 24 ビット、ステレオ
		PCM24Stereo,

		/// @brief 32 ビット、モノラル
		PCM32Mono,

		/// @brief 32 ビット、ステレオ
		PCM32Stereo,

		/// @brief 16 ビット、ステレオ
		Default = PCM16Stereo,
	};

	////////////////////////////////////////////////////////////////
	//
	//	Formatter
	//
	////////////////////////////////////////////////////////////////

	/// @brief AIFF の保存形式を文字列に変換します。
	/// @param formatData 文字列バッファ
	/// @param value AIFF の保存形式
	/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
	void Formatter(FormatData& formatData, AIFFSaveFormat value);
}

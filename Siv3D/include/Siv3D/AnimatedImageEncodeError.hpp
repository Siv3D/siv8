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
	/// @brief アニメーション画像の逐次出力で発生したエラー
	enum class AnimatedImageEncodeError : uint8
	{
		/// @brief エラーなし
		None_,

		/// @brief キャンバスの寸法が範囲外
		InvalidSize,

		/// @brief 保存設定が無効
		InvalidOptions,

		/// @brief フレームが空またはキャンバスと寸法が異なる
		InvalidFrame,

		/// @brief 表示時間が範囲外
		InvalidDuration,

		/// @brief フレームを 1 枚も書き込んでいない
		NoFrames,

		/// @brief 出力を開始していない
		NotOpen,

		/// @brief 出力先を開けない
		OpenFailed,

		/// @brief 書き込みまたはファイルの確定に失敗
		WriteFailed,

		/// @brief フレームのエンコードに失敗
		EncodeFailed,

		/// @brief メモリの確保に失敗
		OutOfMemory,

		/// @brief 出力形式が表せるサイズ、フレーム数または連番の上限を超えた
		OutputTooLarge,

		/// @brief 出力先の位置を取得または変更できない
		SeekFailed,
	};
}

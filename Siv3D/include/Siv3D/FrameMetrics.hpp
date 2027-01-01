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
# include "Common.hpp"
# include "String.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	FrameMetrics
	//
	////////////////////////////////////////////////////////////////

	struct FrameMetrics
	{
		/// @brief フレームのインデックス
		int64 frameIndex = 0;

		/// @brief 発行した 2D 描画命令の回数
		/// @remark 同じ描画設定の図形は、複数の draw() が 1 回にまとまることがあります。
		/// Print やレンダーテクスチャへの描画、RenderTextureOps の画像処理で発行した描画命令も含みます。
		/// 単純なコピー、クリア、MSAA の解決、シーンをウィンドウに表示するための最終合成は含みません。
		/// GPU 負荷を比較するときは、描画面積や重ね描き、使うシェーダの違いも考慮します。
		int64 drawCalls = 0;

		/// @brief drawCalls に含まれる描画命令で指定した三角形の総数
		/// @remark 画面外の三角形も含みます。例えば正の σ で画像全体を GaussianBlur すると、水平・垂直の描画で各 1 個を加算します。
		int64 triangleCount = 0;

		/// @brief メインループ開始処理（エンジンコード）の CPU 時間（マイクロ秒）
		int64 engineBeginTimeUs = 0;

		/// @brief ユーザーコードの経過時間（マイクロ秒）
		/// @remark 最初のフレーム（`frameIndex == 0`）では `Main()` の開始から最初の `System::Update()` の呼び出しまでを計測します。
		/// 以降は前回の `System::Update()` が戻ってから次の呼び出しまでを計測します。
		int64 userUpdateTimeUs = 0;

		/// @brief メインループ終了処理（エンジンコード）の CPU 時間（マイクロ秒）
		int64 engineEndTimeUs = 0;

		/// @brief 次フレーム開始待ちの CPU 時間（マイクロ秒）
		int64 gpuWaitTimeUs = 0;

		////////////////////////////////////////////////////////////////
		//
		//	format
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		String format() const;

		////////////////////////////////////////////////////////////////
		//
		//	Formatter
		//
		////////////////////////////////////////////////////////////////

		/// @brief FrameMetrics を文字列に変換します。
		/// @param formatData 文字列バッファ
		/// @param value FrameMetrics
		/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
		friend void Formatter(FormatData& formatData, const FrameMetrics& value);
	};
}

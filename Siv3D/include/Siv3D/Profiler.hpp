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
# include "GPUMemoryInfo.hpp"
# include "Optional.hpp"

namespace s3d
{
	struct FrameMetrics;

	namespace Profiler
	{
		////////////////////////////////////////////////////////////////
		//
		//	FPS
		//
		////////////////////////////////////////////////////////////////

		/// @brief 1 秒間に更新されたフレーム数（フレームレート）を返します。
		/// @remark この値は 1 秒ごとに更新されます。
		/// @return 1 秒間に更新されたフレーム数
		[[nodiscard]]
		int32 FPS() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	EnableAssetCreationWarning
		//
		////////////////////////////////////////////////////////////////

		/// @brief アセットを毎フレーム連続して作成した場合の警告の ON / OFF を設定します。
		/// @param enabled 警告を有効にするか
		void EnableAssetCreationWarning(bool enabled);

		////////////////////////////////////////////////////////////////
		//
		//	GetFrameMetrics
		//
		////////////////////////////////////////////////////////////////

		/// @brief 直前のフレームの 2D 描画回数、三角形数、処理時間などを取得します。
		/// @return エンジンが保持する最新の計測結果への参照
		/// @remark `while (System::Update())` の中で、前回のループ内の描画を確認できます。
		/// 最初のループの `userUpdateTimeUs` は `Main()` 内の初期化時間です。ループ本体の処理時間を比較するには 2 回目以降の値を使います。
		/// @remark 次のフレームでも値を残すには `const auto metrics = Profiler::GetFrameMetrics();` のようにコピーします。
		/// @remark 時間はマイクロ秒単位です。`gpuWaitTimeUs` は CPU が次のフレームの開始を待った時間で、GPU の描画時間とは異なります。
		/// @par 同じ配置で描いた 200 個の円の描画回数を一度だけ表示する例
		/// @code
		/// # include <Siv3D.hpp>
		///
		/// void Main()
		/// {
		/// 	DefaultRNG rng{ uint64{ 12345 } };
		/// 	Array<Circle> stars;
		/// 	for (int32 i = 0; i < 200; ++i)
		/// 	{
		/// 		stars << Circle{ Random(0, 799, rng), Random(0, 599, rng), Random(0.5, 2.5, rng) };
		/// 	}
		///
		/// 	while (System::Update())
		/// 	{
		/// 		const auto& metrics = Profiler::GetFrameMetrics();
		/// 		if (metrics.frameIndex == 1)
		/// 		{
		/// 			Print << U"Draw calls = " << metrics.drawCalls;
		/// 		}
		/// 		for (const auto& star : stars)
		/// 		{
		/// 			star.draw(Palette::Skyblue);
		/// 		}
		/// 	}
		/// }
		/// @endcode
		[[nodiscard]]
		const FrameMetrics& GetFrameMetrics();

		////////////////////////////////////////////////////////////////
		//
		//	GetGPUMemoryInfo
		//
		////////////////////////////////////////////////////////////////

		/// @brief アプリケーションの現在の GPU メモリ使用状況を取得します。
		/// @return GPU メモリの使用量と予算の目安。非対応の環境や取得できない場合は none
		/// @remark 呼び出すたびに描画デバイスに問い合わせます。同じ時点の値を複数箇所で使う場合は取得結果を再利用します。
		/// @code
		/// if (const auto memory = Profiler::GetGPUMemoryInfo())
		/// {
		/// 	Print << U"GPU: " << FormatDataSize(memory->usageBytes) << U" / " << FormatDataSize(memory->budgetBytes);
		/// }
		/// @endcode
		[[nodiscard]]
		Optional<GPUMemoryInfo> GetGPUMemoryInfo() noexcept;
	}
}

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
# include "../Common.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	JitterSettings
	//
	////////////////////////////////////////////////////////////////

	/// @brief ジッター（手描き風揺れ）の設定
	struct JitterSettings
	{
		/// @brief ノイズ用シード
		uint64 seed = 0;

		/// @brief 揺らぎの強さ
		double roughness = 1.0;

		/// @brief 分割の細かさ（ピクセル）
		double segmentLength = 8.0;

		/// @brief ノイズ周波数（入力スケール）
		double noiseFrequency = 0.05;
		
		/// @brief 法線方向ジッターのスケール（ピクセル）
		double normalScale = 4.0;
		
		/// @brief 接線方向ジッターのスケール（ピクセル）
		double tangentScale = 2.0;

		/// @brief FBM のオクターブ数
		int32 fbmOctaves = 3;

		/// @brief FBM の高周波成分の減衰率
		double fbmPersistence = 0.5;
	};
}

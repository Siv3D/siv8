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
	//	SceneResolutionMode
	//
	////////////////////////////////////////////////////////////////

	/// @brief シーンの描画解像度の決め方
	/// @remark 設定中のモードは `Scene::GetConfig().resolutionMode`、実際の描画解像度は `Scene::RenderResolution()` で取得できます。
	enum class SceneResolutionMode : uint8
	{
		/// @brief シーンサイズと同じピクセル数で描く
		SceneSize,

		/// @brief シーンの表示領域に合わせて描画解像度を増やす。シーンサイズ未満には下げない
		/// @remark 描画解像度が縦横とも 2 倍になると、全画面の描画対象は 4 倍の画素数になります。
		/// 表示領域を拡大しても描画の画素数を固定するには、SceneConfig::Fixed() で SceneSize を指定します。
		Display,
	};

	////////////////////////////////////////////////////////////////
	//
	//	Formatter
	//
	////////////////////////////////////////////////////////////////

	/// @brief 描画解像度の方針を文字列に変換します。
	/// @param formatData 出力先
	/// @param value 変換する値
	void Formatter(FormatData& formatData, SceneResolutionMode value);
}

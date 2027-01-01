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
# include "ImageMask.hpp"
# include "LineString.hpp"

namespace s3d::ImageProcessing
{
	////////////////////////////////////////////////////////////////
	//
	//	FindContours
	//
	////////////////////////////////////////////////////////////////

	/// @brief 指定した成分を二値化し、画素の辺に沿った閉じた輪郭を抽出します。
	/// @anchor image_find_contours
	/// @param src 入力領域。領域外は常に背景です。
	/// @param threshold この値以上の画素を前景とします。0 なら領域全体が前景です。
	/// @param channel 参照する格納成分。RGB はアルファ除算しません。
	/// @return 左上隅を (0, 0) とした局所座標の輪郭の配列。前景がなければ空の配列
	/// @remark 頂点は画素の角で、一直線上の中間点と終点の重複を省きます。画面上で外周は時計回り、穴は反時計回りです。
	/// @remark 前景は上下左右に接する画素をつなぎ、斜めに接するだけの画素はその角ではつなぎません。
	/// 点で接する輪郭や自己接触を含むことがあります。Geometry2D::ComposePolygons() は有効なリングを得られた場合に使えます。
	[[nodiscard]]
	Array<LineString> FindContours(ImageView src, uint8 threshold = 128, ImageChannel channel = ImageChannel::Alpha);

	/// @brief 抽出結果で dst を置き換えます。輪郭ごとの頂点配列の容量も再利用します。
	/// @see @ref image_find_contours
	void FindContours(ImageView src, Array<LineString>& dst, uint8 threshold = 128, ImageChannel channel = ImageChannel::Alpha);
}

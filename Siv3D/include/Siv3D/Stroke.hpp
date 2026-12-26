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
# include "Colors.hpp"
# include "LineCap.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	StrokeSample
	//
	////////////////////////////////////////////////////////////////

	/// @brief ベジェ曲線上の 1 点での全幅と、進行方向に対する左右の色
	/// @remark `StrokeSample{ w }` で白、`StrokeSample{ w, color }` で単色になります。右向きの線では上側が左縁です。
	/// @anchor bezier_stroke_sampling
	/// @par ベジェ曲線の drawStroke() の評価規則
	/// 分割数が 1～4096 の範囲外なら関数を呼ばず、描画しません。有効なら曲線の媒介変数 `t = i / segments` を
	/// 0 から 1 まで昇順に、両端を含めて各 1 回渡します。関数は保持しません。
	/// すべての評価を終えてから呼び出し時の曲線を描きます。評価位置がすべて同じなら描画しません。
	/// @remark 分割数を減らすと評価回数は減りますが、評価点の間の幅のピークや折り返しを見落とすことがあります。
	struct StrokeSample
	{
		/// @brief 線の全幅
		double width = 1.0;

		/// @brief 左縁の色
		ColorF left{ 1.0 };

		/// @brief 右縁の色。省略時は初期化時の left の値
		ColorF right = left;
	};

	////////////////////////////////////////////////////////////////
	//
	//	StrokeOptions
	//
	////////////////////////////////////////////////////////////////

	/// @brief 可変幅の線を描く drawStroke() の設定
	/// @remark 負の幅は補間前に 0 とします。幅 0 の点は先端やくびれになり、線は途切れません。
	/// Square と Round はその端の半幅だけ外側まで描きます。折り返しなどで重なる部分は複数回合成されます。
	struct StrokeOptions
	{
		/// @brief 始点側の線端の形状
		LineCap startCap = LineCap::Flat;

		/// @brief 終点側の線端の形状
		LineCap endCap = LineCap::Flat;
	};
}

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
# include "YesNo.hpp"

namespace s3d
{
	/// @brief 即座に処理を開始するかどうかを指定
	using StartImmediately = YesNo<struct StartImmediately_tag>;

	/// @brief 大文字小文字を保持するかどうかを指定
	using PreserveCase = YesNo<struct PreserveCase_tag>;

	/// @brief サブディレクトリを含め再帰的に処理するかどうかを指定
	using Recursive = YesNo<struct Recursive_tag>;

	/// @brief 削除対象をゴミ箱へ移動するかどうかを指定
	using MoveToTrash = YesNo<struct MoveToTrash_tag>;

	/// @brief 小数点以下の桁数を固定するかどうかを指定
	using FixDecimalPlaces = YesNo<struct FixDecimalPlaces_tag>;

	/// @brief エラー時に例外を発生させるかどうかを指定
	using AllowExceptions = YesNo<struct AllowExceptions_tag>;

	/// @brief ASCII 文字のみに変換するかどうかを指定
	using EnsureAscii = YesNo<struct EnsureAscii_tag>;

	/// @brief 乗算済みアルファを使用するかどうかを指定
	using PremultiplyAlpha = YesNo<struct PremultiplyAlpha_tag>;

	/// @brief 乗算済みアルファが使用されているかどうかを指定
	using IsAlphaPremultiplied = YesNo<struct IsAlphaPremultiplied_tag>;

	/// @brief ウィンドウを画面中央へ移動するかどうかを指定
	using CenterWindow = YesNo<struct CenterWindow_tag>;

	/// @brief カーソル座標を変換するかどうかを指定
	using TransformCursor = YesNo<struct TransformCursor_tag>;

	/// @brief 距離が近い順にソートするかどうかを指定
	using SortByDistance = YesNo<struct SortByDistance_tag>;

	/// @brief 回転を許可するかどうかを指定
	using AllowRotation = YesNo<struct AllowRotation_tag>;

	/// @brief 入力の妥当性チェックをスキップするかどうかを指定
	using SkipValidation = YesNo<struct SkipValidation_tag>;

	/// @brief 先頭と終端を接続して閉じた輪にするかどうかを指定
	using CloseRing = YesNo<struct CloseRing_tag>;

	/// @brief 半球の底面を閉じるかどうかを指定
	using CloseBottom = YesNo<struct CloseBottom_tag>;

	/// @brief 形状の両端を閉じるかどうかを指定
	using CloseEnds = YesNo<struct CloseEnds_tag>;

	/// @brief 画像の拡大処理を許可するかどうかを指定
	using AllowUpscaling = YesNo<struct AllowUpscaling_tag>;

	/// @brief ミップマップを生成するかどうかを指定
	using GenerateMipmaps = YesNo<struct GenerateMipmaps_tag>;

	/// @brief 欧文の fi などの任意合字を使うかどうかを指定します。No でも必須合字は維持します。
	using EnableLigatures = YesNo<struct EnableLigatures_tag>;

	/// @brief フォントのフォールバックを使うかどうかを指定
	using EnableFontFallback = YesNo<struct EnableFontFallback_tag>;

	/// @brief ヒンティングを使うかどうかを指定
	using EnableHinting = YesNo<struct EnableHinting_tag>;

	/// @brief 描画順序のソートを有効にするかどうかを指定
	using SortingEnabled = YesNo<struct SortingEnabled_tag>;

	/// @brief 事前に計算を行うかどうかを指定
	using Precompute = YesNo<struct Precompute_tag>;

	/// @brief 画像への図形描画時にアンチエイリアシングを有効にするかどうかを指定
	using EnableAntialiasing = YesNo<struct EnableAntialiasing_tag>;
}

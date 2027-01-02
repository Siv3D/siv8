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
# include "Image.hpp"
# include "ImageBorder.hpp"
# include "Mat3x3.hpp"

namespace s3d::ImageProcessing
{
	////////////////////////////////////////////////////////////////
	//
	//	GetPixel, SamplePixel
	//
	////////////////////////////////////////////////////////////////

	/// @brief 境界処理を指定して 1 画素を読み取ります。
	/// @param src 画像またはビュー。境界はビューの端です。
	/// @param pos 左上の画素を (0, 0) とする添字
	/// @param border 画像外の画素の扱い
	/// @return 格納されている色。空画像では透明な黒
	[[nodiscard]]
	Color GetPixel(ImageView src, Point pos, ImageBorder border = ImageBorder::Transparent) noexcept;

	/// @brief 周囲の 4 画素をバイリニア補間します。
	/// @param src 画像またはビュー
	/// @param pos 左上の画素の中心を (0.5, 0.5) とする有限の座標。正規化座標 uv なら `uv * src.size()`
	/// @param border 各画素がビューの外にあるときの扱い
	/// @param premultiplied 入出力の RGB がアルファ乗算済みかどうか
	/// @return 入力と同じアルファ表現の色。空画像では透明な黒
	/// @remark 色空間の変換は行いません。未乗算の色も乗算してから補間し、未乗算に戻します。補間後のアルファが 0 なら未乗算の RGB は 0 です。
	[[nodiscard]]
	ColorF SamplePixel(ImageView src, Vec2 pos, ImageBorder border = ImageBorder::Transparent,
		IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) noexcept;

	////////////////////////////////////////////////////////////////
	//
	//	Clipped, Padded
	//
	////////////////////////////////////////////////////////////////

	/// @brief 指定した大きさを保って矩形を切り出します。
	/// @param src 画像またはビュー
	/// @param rect ビュー内の局所座標で表した矩形
	/// @param fill 画像外を埋める色（格納値）
	/// @return rect と同じ大きさの画像。入力が空、または出力寸法が無効なら空の画像
	/// @remark 画像内との交差だけが必要な場合は `src.subview(rect)` でコピーを省けます。
	[[nodiscard]]
	Image Clipped(ImageView src, Rect rect, Color fill = Color{ 0, 0 });

	/// @brief origin を左上、dst の大きさを寸法として切り出します。領域が重なる場合も元の画素を使います。
	/// @return 入出力のいずれかが空なら書き込まず false、それ以外は true
	/// @see Clipped
	bool Clipped(ImageView src, MutableImageView dst, Point origin, Color fill = Color{ 0, 0 }) noexcept;

	/// @brief 画像の四辺に同じ幅の余白を付けます。
	/// @param padding 各辺の余白の幅（ピクセル）
	/// @param fill 余白の色（格納値）
	/// @return 余白を含む画像。空入力、負の幅、出力寸法が上限を超える場合は空の画像
	/// @remark 各辺で幅を変えたいときは Clipped を使います。
	[[nodiscard]]
	Image Padded(ImageView src, int32 padding, Color fill = Color{ 0, 0 });

	////////////////////////////////////////////////////////////////
	//
	//	Mirror, Flip, Rotate90
	//
	////////////////////////////////////////////////////////////////

	/// @brief 画像を左右反転します。
	/// @return src と同じ大きさの画像
	[[nodiscard]]
	Image Mirror(ImageView src);

	/// @brief 左右反転して書き込みます。`Mirror(image, image)` ならその場で反転します。
	/// @return 入力が空、または入出力の寸法が異なる場合は書き込まず false、それ以外は true。重複可
	bool Mirror(ImageView src, MutableImageView dst) noexcept;

	/// @brief 画像を上下反転します。
	/// @return src と同じ大きさの画像
	[[nodiscard]]
	Image Flip(ImageView src);

	/// @brief 上下反転して書き込みます。
	/// @return 入力が空、または入出力の寸法が異なる場合は書き込まず false、それ以外は true。重複可
	bool Flip(ImageView src, MutableImageView dst) noexcept;

	/// @brief 90° 単位で画素を並べ替えます。
	/// @param turns 時計回りの回数。-1 なら反時計回りに 90°、2 なら 180°
	/// @return 奇数回なら幅と高さが入れ替わった画像、偶数回なら同じ大きさの画像
	[[nodiscard]]
	Image Rotate90(ImageView src, int32 turns = 1);

	/// @brief 90° 単位で回転して書き込みます。
	/// @return 入力が空、または dst の寸法が回転後の寸法と異なる場合は書き込まず false、それ以外は true。重複可
	/// @remark 正方形は `Rotate90(image, image)` でその場で回転できます。
	/// 90°・270° の回転では、入出力が一部だけ重なると元の画素を退避します。領域を分けるとこのコピーを省けます。
	/// @see Rotate90
	bool Rotate90(ImageView src, MutableImageView dst, int32 turns = 1);

	////////////////////////////////////////////////////////////////
	//
	//	Resize, Fit
	//
	////////////////////////////////////////////////////////////////

	/// @brief 画像を拡大・縮小します。
	/// @param src 画像またはビュー
	/// @param size 出力寸法（ピクセル）
	/// @param premultiplied 入出力の RGB がアルファ乗算済みかどうか
	/// @return 拡縮した画像。入力が空、出力寸法が無効、または拡縮できなかった場合は空の画像
	/// @remark ビューの端の画素を延長し、色空間を変換せずアルファを考慮して補間します。等倍なら格納値をそのままコピーします。
	/// @remark 乗算済み画像の拡縮では補間後の RGB 各成分をアルファ値以下に制限します。各成分に別々のデータを格納した画像には ResizeChannels() を使います。
	[[nodiscard]]
	Image Resize(ImageView src, Size size, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	/// @brief 一時画像を含む Image 全体を拡大・縮小します。
	/// @param src 入力画像
	/// @param size 出力寸法（ピクセル）
	/// @param premultiplied 入出力の RGB がアルファ乗算済みかどうか
	/// @return 画像全体をビューとして渡した場合と同じ結果
	/// @see Resize(ImageView, Size, IsAlphaPremultiplied)
	[[nodiscard]]
	Image Resize(const Image& src, Size size, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	/// @brief dst 全体に合わせて拡大・縮小します。
	/// @return 入出力のいずれかが空、または拡縮できなかった場合は false、それ以外は true
	/// @remark 拡縮時に入出力が重なると入力のコピーが必要です。別のセルや別画像に出力するとこれを省けます。
	/// @see Resize
	bool Resize(ImageView src, MutableImageView dst, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	/// @brief RGBA 各成分を独立した値として拡大・縮小します。複数のマスクを 1 枚にまとめた画像などに使えます。
	/// @return Resize() と同じ寸法の画像。入力が空、出力寸法が無効、または拡縮できなかった場合は空の画像
	/// @remark 透明画素の RGB も周囲に混ざります。透明な素材の拡縮には Resize() を使います。
	[[nodiscard]]
	Image ResizeChannels(ImageView src, Size size);

	/// @brief RGBA 各成分を独立に拡縮して dst 全体に書き込みます。
	/// @return 入出力のいずれかが空、または拡縮できなかった場合は false、それ以外は true。重複可
	/// @see ResizeChannels
	bool ResizeChannels(ImageView src, MutableImageView dst);

	/// @brief 縦横比を保ち、bounds に収まる最大の大きさを求めます。
	/// @return 一方の辺を bounds に合わせ、もう一方を四捨五入した寸法（最低 1）。各寸法に 0 以下の値があれば { 0, 0 }
	[[nodiscard]]
	Size FitSize(Size original, Size bounds) noexcept;

	/// @brief 縦横比を保ち、bounds に収まる最大の大きさに拡大・縮小します。
	/// @return `Resize(src, FitSize(src.size(), bounds), premultiplied)` の結果。余白は付きません。
	[[nodiscard]]
	Image Fit(ImageView src, Size bounds, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	////////////////////////////////////////////////////////////////
	//
	//	WarpAffine, WarpPerspective, Rotate
	//
	////////////////////////////////////////////////////////////////

	/// @brief アフィン変換し、指定した出力範囲をバイリニア補間で描きます。
	/// @anchor image_warp
	/// @pre WarpAffine と WarpPerspective には、各成分と行列式が有限の行列を指定してください。
	/// 行列式が 0 でなければ、逆行列の各成分も float で有限値として計算できる必要があります。
	/// @param src 画像またはビュー
	/// @param size 出力寸法（ピクセル）
	/// @param transform 入力座標を出力座標に移す行列。両方の左上の画素中心は (0.5, 0.5) です。
	/// @param border 入力の外側の扱い
	/// @param premultiplied 入出力の RGB がアルファ乗算済みかどうか
	/// @return 変換した画像。空入力、無効な出力寸法、行列式が 0 の場合は空の画像
	/// @remark 大きく縮小するときは Resize で事前に縮小すると細かい模様のちらつきを抑えられます。
	/// @see SamplePixel
	/// @see @ref image_paint_alpha "図形を paint() した画像を変形するとき"
	[[nodiscard]]
	Image WarpAffine(ImageView src, Size size, const Mat3x2& transform, ImageBorder border = ImageBorder::Transparent,
		IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	/// @brief アフィン変換し、dst 全体に書き込みます。
	/// @return 入出力のいずれかが空、または行列式が 0 なら書き込まず false、それ以外は true
	/// @remark 入出力が重なるときは元の画素を退避します。
	/// @see @ref image_warp
	bool WarpAffine(ImageView src, MutableImageView dst, const Mat3x2& transform, ImageBorder border = ImageBorder::Transparent,
		IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	/// @brief 射影変換し、指定した出力範囲を描きます。座標と補間は WarpAffine と同じです。
	/// @param transform 入力座標を出力座標に移す行列。逆変換で分母が 0 になる画素には透明な黒を使います。
	/// @return 変換した画像。空入力、無効な出力寸法、行列式が 0 の場合は空の画像
	/// @see @ref image_warp, Mat3x3::Homography
	[[nodiscard]]
	Image WarpPerspective(ImageView src, Size size, const Mat3x3& transform, ImageBorder border = ImageBorder::Transparent,
		IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	/// @brief 射影変換し、dst 全体に書き込みます。
	/// @return 入出力のいずれかが空、または行列式が 0 なら書き込まず false、それ以外は true。重複可
	/// @see @ref image_warp
	bool WarpPerspective(ImageView src, MutableImageView dst, const Mat3x3& transform, ImageBorder border = ImageBorder::Transparent,
		IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	/// @brief 画像の中心を軸に回転し、元の寸法で切り取ります。
	/// @param angle float で有限な回転角（ラジアン）。時計回りが正です。
	/// @return 回転した画像。入力が空なら空の画像
	/// @remark 直角回転で幅と高さを入れ替えるときは、補間を省ける Rotate90 を使えます。
	/// @see WarpAffine
	[[nodiscard]]
	Image Rotate(ImageView src, double angle, ImageBorder border = ImageBorder::Transparent,
		IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	/// @brief 画像の中心を軸に回転し、同じ寸法の dst に書き込みます。
	/// @return 入力が空、または入出力の寸法が異なる場合は書き込まず false、それ以外は true。重複可
	/// @see Rotate
	bool Rotate(ImageView src, MutableImageView dst, double angle, ImageBorder border = ImageBorder::Transparent,
		IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);
}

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
# include <memory>
# include "Image.hpp"
# include "ImageBorder.hpp"
# include "ImageMask.hpp"

namespace s3d::ImageProcessing
{
	////////////////////////////////////////////////////////////////
	//
	//	BlurWorkspace
	//
	////////////////////////////////////////////////////////////////

	/// @brief ぼかしと鮮鋭化の中間画像・係数を再利用する作業領域
	/// @remark 同じサイズのコマを繰り返し処理するときに使うと、毎回の作業領域の確保を省けます。
	/// 最大画素数 × 16 バイトの中間画像と行・係数用の領域を保持します。複数の操作で同時には使えません。
	/// @see @ref box_blur_bands "大きな画像を帯に分けて中間画像を小さくする例"
	class BlurWorkspace
	{
	public:

		[[nodiscard]]
		BlurWorkspace() = default;

		BlurWorkspace(const BlurWorkspace&) = delete;

		[[nodiscard]]
		BlurWorkspace(BlurWorkspace&&) noexcept = default;

		BlurWorkspace& operator =(const BlurWorkspace&) = delete;

		BlurWorkspace& operator =(BlurWorkspace&&) noexcept = default;

	private:

		std::unique_ptr<Float4[]> m_pixels;
		size_t m_capacity = 0;
		Array<Float4> m_row;
		Array<Vec4> m_sums;
		Array<float> m_weightsX, m_weightsY;

		Float4* prepare(Size size, int32 radiusX);

		void gaussian(ImageView src, MutableImageView dst, Size radius, ImageBorder border,
			IsAlphaPremultiplied premultiplied, double sharpenAmount);

		friend bool GaussianBlur(ImageView, MutableImageView, Size, ImageBorder, IsAlphaPremultiplied, BlurWorkspace*);
		friend bool BoxBlur(ImageView, MutableImageView, Size, ImageBorder, IsAlphaPremultiplied, BlurWorkspace*);
		friend bool Sharpen(ImageView, MutableImageView, int32, double, ImageBorder, IsAlphaPremultiplied, BlurWorkspace*);
	};

	////////////////////////////////////////////////////////////////
	//
	//	GaussianBlur
	//
	////////////////////////////////////////////////////////////////

	/// @brief ガウスぼかしを適用します。各軸の標準偏差は `0.3 × 半径 + 0.5` ピクセルです。
	/// @anchor image_filter
	/// @param src 入力画像。部分領域は独立した画像とみなします。
	/// @param dst 同じサイズの出力先。入力との重複が可能です。
	/// @param radius 横・縦の半径（各 0～16384 ピクセル）。0 の軸ではぼかしません。
	/// @param border 画像の外側の扱い。既定では透明な黒です。
	/// @param premultiplied 入力がアルファ乗算済みか。乗算済みの状態で色を混ぜ、入力と同じ表現で出力します。
	/// @param workspace 再利用する作業領域。省略時は呼び出しごとに確保します。
	/// @return 成功した場合 true。空画像、サイズ不一致、範囲外の半径では書き込まず false
	/// @remark 色空間の変換は行いません。半径が両軸とも 0 なら、透明画素の RGB を含めそのままコピーします。
	/// @remark 半径に比例して計算量が増えます。BoxBlur() は広い範囲をより軽くぼかせますが、輪郭が角張ります。
	bool GaussianBlur(ImageView src, MutableImageView dst, Size radius, ImageBorder border = ImageBorder::Transparent,
		IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes, BlurWorkspace* workspace = nullptr);

	/// @brief 横・縦を同じ半径でガウスぼかしします。
	/// @see @ref image_filter
	bool GaussianBlur(ImageView src, MutableImageView dst, int32 radius, ImageBorder border = ImageBorder::Transparent,
		IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes, BlurWorkspace* workspace = nullptr);

	/// @brief ガウスぼかしした画像を作成します。
	/// @return 入力と同じサイズの画像。空画像、範囲外の半径では空の画像
	/// @see @ref image_filter
	[[nodiscard]]
	Image GaussianBlur(ImageView src, Size radius, ImageBorder border = ImageBorder::Transparent,
		IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	/// @brief 横・縦を同じ半径でガウスぼかしした画像を作成します。
	/// @return 入力と同じサイズの画像。空画像、範囲外の半径では空の画像
	/// @see @ref image_filter
	[[nodiscard]]
	Image GaussianBlur(ImageView src, int32 radius, ImageBorder border = ImageBorder::Transparent,
		IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	////////////////////////////////////////////////////////////////
	//
	//	BoxBlur
	//
	////////////////////////////////////////////////////////////////

	/// @brief 横・縦それぞれ `半径 × 2 + 1` ピクセルの矩形内を均等に平均してぼかします。
	/// @remark 上下に縦の半径分の余白を取って帯ごとにぼかすと、余白の処理が重複する代わりに
	/// BlurWorkspace の中間画像を帯の大きさに抑えられます。
	/// @see @ref box_blur_bands "帯に分ける例"
	/// @see @ref image_filter
	bool BoxBlur(ImageView src, MutableImageView dst, Size radius, ImageBorder border = ImageBorder::Transparent,
		IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes, BlurWorkspace* workspace = nullptr);

	/// @brief 横・縦を同じ半径で平均してぼかします。
	/// @anchor box_blur_bands
	/// @par 大きな画像を帯に分けてぼかす例
	/// アルファ乗算済みの画像を 256 行ずつ処理します。次の帯でも元の画素を使うため、余白を除く行を別の画像に書き込みます。
	/// 上下端では帯を内側にずらし、画像の端を延長します。ImageBorder::Repeat には反対側の行が必要です。
	/// 8000 × 6000 画素、半径 16 なら中間画像は 768 MB から約 37 MB に減ります。帯の出力には別途約 9 MB を使います。
	/// @code
	/// Image BoxBlurInBands(const Image& src)
	/// {
	/// 	constexpr int32 rows = 256;
	/// 	constexpr int32 radius = 16;
	/// 	const int32 w = src.width(), h = src.height();
	/// 	const int32 bandHeight = Min(h, rows + 2 * radius);
	/// 	Image dst{ src.size() };
	/// 	Image band{ w, bandHeight };
	/// 	ImageProcessing::BlurWorkspace workspace;
	///
	/// 	for (int32 y = 0; y < h; y += rows)
	/// 	{
	/// 		const int32 top = Clamp(y - radius, 0, h - bandHeight);
	/// 		const int32 count = Min(rows, h - y);
	/// 		ImageProcessing::BoxBlur(src(0, top, w, bandHeight), band, radius,
	/// 			ImageBorder::Clamp, IsAlphaPremultiplied::Yes, &workspace);
	/// 		band(0, y - top, w, count).overwrite(dst, Point{ 0, y });
	/// 	}
	/// 	return dst;
	/// }
	/// @endcode
	/// @see @ref image_filter
	bool BoxBlur(ImageView src, MutableImageView dst, int32 radius, ImageBorder border = ImageBorder::Transparent,
		IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes, BlurWorkspace* workspace = nullptr);

	/// @brief 矩形内を均等に平均してぼかした画像を作成します。
	/// @return 入力と同じサイズの画像。空画像、範囲外の半径では空の画像
	/// @see @ref image_filter
	[[nodiscard]]
	Image BoxBlur(ImageView src, Size radius, ImageBorder border = ImageBorder::Transparent,
		IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	/// @brief 横・縦を同じ半径で平均してぼかした画像を作成します。
	/// @return 入力と同じサイズの画像。空画像、範囲外の半径では空の画像
	/// @see @ref image_filter
	[[nodiscard]]
	Image BoxBlur(ImageView src, int32 radius, ImageBorder border = ImageBorder::Transparent,
		IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	////////////////////////////////////////////////////////////////
	//
	//	Sharpen
	//
	////////////////////////////////////////////////////////////////

	/// @brief アルファを保ち、ガウスぼかしとの差を RGB に加えて輪郭を強調します。
	/// @param amount 差の倍率（0 以上の有限値）。0 ではそのままコピーし、負の場合は書き込まず false を返します。
	/// @param border 画像の外側の扱い。既定では端の画素を延長します。
	/// @see @ref image_filter
	bool Sharpen(ImageView src, MutableImageView dst, int32 radius, double amount = 1.0,
		ImageBorder border = ImageBorder::Clamp, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes,
		BlurWorkspace* workspace = nullptr);

	/// @brief 輪郭を強調した画像を作成します。
	/// @return 入力と同じサイズの画像。空画像、範囲外の半径、負の倍率では空の画像
	/// @see @ref image_filter
	[[nodiscard]]
	Image Sharpen(ImageView src, int32 radius, double amount = 1.0, ImageBorder border = ImageBorder::Clamp,
		IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	////////////////////////////////////////////////////////////////
	//
	//	DilateAlpha, ErodeAlpha, OutlineAlpha
	//
	////////////////////////////////////////////////////////////////

	/// @brief アルファを周囲の最大値で膨張させた白いマスクを書き込みます。
	/// @anchor image_alpha_filter
	/// @param src 入力画像。部分領域の外は透明として扱います。
	/// @param dst 同じサイズの出力先。入力との重複が可能です。
	/// @param radius 半径（0～16384 ピクセル）。一辺が `半径 × 2 + 1` ピクセルの正方形内を調べます。
	/// @return 成功した場合 true。空画像、サイズ不一致、範囲外の半径では書き込まず false
	/// @remark 入力の RGB は無視し、出力の RGB にはすべてアルファと同じ値を格納します（乗算済みの白）。
	bool DilateAlpha(ImageView src, MutableImageView dst, int32 radius);

	/// @brief アルファを膨張させた白いマスクを作成します。
	/// @return 入力と同じサイズの画像。空画像、範囲外の半径では空の画像
	/// @see @ref image_alpha_filter
	[[nodiscard]]
	Image DilateAlpha(ImageView src, int32 radius);

	/// @brief アルファを周囲の最小値で収縮させた白いマスクを書き込みます。
	/// @see @ref image_alpha_filter
	bool ErodeAlpha(ImageView src, MutableImageView dst, int32 radius);

	/// @brief アルファを収縮させた白いマスクを作成します。
	/// @return 入力と同じサイズの画像。空画像、範囲外の半径では空の画像
	/// @see @ref image_alpha_filter
	[[nodiscard]]
	Image ErodeAlpha(ImageView src, int32 radius);

	/// @brief アルファの膨張結果から元のアルファを引いた、白い外縁マスクを書き込みます。
	/// @see @ref image_alpha_filter
	bool OutlineAlpha(ImageView src, MutableImageView dst, int32 radius);

	/// @brief 白い外縁マスクを作成します。
	/// @return 入力と同じサイズの画像。空画像、範囲外の半径では空の画像
	/// @see @ref image_alpha_filter
	[[nodiscard]]
	Image OutlineAlpha(ImageView src, int32 radius);

	////////////////////////////////////////////////////////////////
	//
	//	Sobel
	//
	////////////////////////////////////////////////////////////////

	/// @brief 3×3 の Sobel フィルタで輪郭の強さを抽出し、白い乗算済みマスクにします。
	/// @param src 入力画像。部分領域は独立した画像とみなします。
	/// @param dst 同じサイズの出力先。入力との重複が可能です。
	/// @param channel 参照する格納値。透明な素材の輪郭には ImageChannel::Alpha を指定します。
	/// @param border 画像の外側の扱い。既定では端の画素を延長します。
	/// @return 成功した場合 true。空画像、サイズ不一致では書き込まず false
	/// @remark 縦横の勾配ベクトルの長さを 4 で割り、上限を 255 として RGBA の全成分に格納します。
	/// @remark 入力と出力の領域を分けると、参照成分の退避に必要な領域を数行分に抑えられます。
	bool Sobel(ImageView src, MutableImageView dst, ImageChannel channel = ImageChannel::Grayscale,
		ImageBorder border = ImageBorder::Clamp);

	/// @brief Sobel フィルタで輪郭の強さを表す白いマスクを作成します。
	/// @return 入力と同じサイズの画像。空画像では空の画像
	/// @see Sobel()
	[[nodiscard]]
	Image Sobel(ImageView src, ImageChannel channel = ImageChannel::Grayscale, ImageBorder border = ImageBorder::Clamp);

	////////////////////////////////////////////////////////////////
	//
	//	SignedDistanceField
	//
	////////////////////////////////////////////////////////////////

	/// @brief アルファから符号付き距離場を作成します。
	/// @param src 入力画像。部分領域の外は常に外側です。
	/// @param dst 入力と同じサイズに変更して書き込む距離場（ピクセル）
	/// @param threshold この値以上のアルファを内側（正）、それ以外を外側（負）とします。
	/// @return 成功した場合 true。空画像では書き込まず false
	/// @remark 絶対値は内外の異なる最寄りの画素中心へのユークリッド距離から 0.5 を引いた値です。
	/// 内側の画素がない場合は、画像の対角線の長さに負号を付けた値で埋めます。
	bool SignedDistanceField(ImageView src, Grid<float>& dst, uint8 threshold = 128);

	/// @brief アルファから符号付き距離場を作成します。
	/// @return 入力と同じサイズの距離場。空画像では空の Grid
	/// @see SignedDistanceField()
	[[nodiscard]]
	Grid<float> SignedDistanceField(ImageView src, uint8 threshold = 128);
}

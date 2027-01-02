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
# include "Array.hpp"
# include "Grid.hpp"
# include "AlignedAllocator.hpp"
# include "Colors.hpp"
# include "Emoji.hpp"
# include "ImageFormat.hpp"
# include "Blob.hpp"
# include "PNGFilter.hpp"
# include "PredefinedYesNo.hpp"
# include "ImageView.hpp"
# include "MutableImageView.hpp"
# include "ImagePaintTarget.hpp"

namespace s3d
{
	class IReader;
	struct Icon;

	////////////////////////////////////////////////////////////////
	//
	//	Image
	//
	////////////////////////////////////////////////////////////////

	/// @brief 画像データ
	/// @remark アルファ乗算の有無は記録しません。ファイル読込は既定で乗算し、色や生成関数の値はそのまま格納します。
	/// @see @ref image_processing "画像全体と矩形領域の生成・加工・合成"
	/// @see @ref image_paint_alpha "図形を描き込むときのアルファ表現"
	/// @remark 寸法を指定するコンストラクタ、resize()、resizeHeight() では、幅が 1～`MaxWidth`、高さが 1～`MaxHeight` のいずれかの範囲を外れると空の画像になります。
	/// @remark 要素を所有します。ポインタ・イテレータ・span の取得は左辺値に限定され、元の要素の寿命と無効化規則に従います。
	/// @remark 右辺値の要素アクセスは値を返し、const 右辺値からの借用はできません。
	class Image
	{
	public:

		/// @brief 作成可能な最大の画像の幅（ピクセル）
		static constexpr int32 MaxWidth		= 16384;

		/// @brief 作成可能な最大の画像の高さ（ピクセル）
		static constexpr int32 MaxHeight	= 16384;

		/// @brief 画像データのアライメント（バイト）
		/// @remark メモリはこの値の倍数で確保されます。
		static constexpr int32 DataAlignment	= 32;

		/// @brief 画素データ先頭のアライメントを画素数で表した値
		static constexpr int32 PixelAlignment	= (DataAlignment / sizeof(Color));

		/// @brief 画素を格納する配列の型
		using base_type					= Array<Color, AlignedAllocator<Color, DataAlignment>>;
		/// @brief 画素のイテレータ
		using iterator					= base_type::iterator;
		/// @brief 画素の読み取り専用イテレータ
		using const_iterator			= base_type::const_iterator;
		/// @brief 画素の逆イテレータ
		using reverse_iterator			= base_type::reverse_iterator;
		/// @brief 画素の読み取り専用逆イテレータ
		using const_reverse_iterator	= base_type::const_reverse_iterator;

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デフォルトコンストラクタ
		[[nodiscard]]
		Image() = default;

		/// @brief コピーコンストラクタ
		/// @param image コピー元の画像
		[[nodiscard]]
		Image(const Image& image);

		/// @brief ムーブコンストラクタ
		/// @param image ムーブする画像データ
		[[nodiscard]]
		Image(Image&& image) noexcept;

		/// @brief 画像データを作成します。
		/// @param size 画像の幅と高さ（ピクセル）
		[[nodiscard]]
		explicit Image(Concept::Integral auto size);

		/// @brief 画像データを作成します。
		/// @param size 画像の幅と高さ（ピクセル）
		/// @param color そのまま格納する RGBA。乗算済み画像に半透明色を使う場合は `color.premultiplied()`
		[[nodiscard]]
		explicit Image(Concept::Integral auto size, Color color);

		/// @brief 画像データを作成します。
		/// @param width 画像の幅（ピクセル）
		/// @param height 画像の高さ（ピクセル）
		[[nodiscard]]
		Image(Concept::Integral auto width, Concept::Integral auto height);

		/// @brief 画像データを作成します。
		/// @param width 画像の幅（ピクセル）
		/// @param height 画像の高さ（ピクセル）
		/// @param color そのまま格納する RGBA。乗算済み画像に半透明色を使う場合は `color.premultiplied()`
		[[nodiscard]]
		Image(Concept::Integral auto width, Concept::Integral auto height, Color color);

		/// @brief 画像データを作成します。
		/// @param size 画像の幅と高さ（ピクセル）
		[[nodiscard]]
		explicit Image(Size size);

		/// @brief 画像データを作成します。
		/// @param size 画像の幅と高さ（ピクセル）
		/// @param color そのまま格納する RGBA。乗算済み画像に半透明色を使う場合は `color.premultiplied()`
		[[nodiscard]]
		Image(Size size, Color color);

		/// @brief 各画素を生成する関数から正方形の画像を作成します。
		/// @anchor image_generator
		/// @param size 一辺の長さ（ピクセル）
		/// @param generator 引数を取らずに色を返す関数
		/// @remark `Arg::generator` と `Arg::generator0_1` では、上の行から順に各行の左から右へ、画素ごとに 1 回ずつ関数を呼びます。
		/// 返された色はアルファ乗算せずに格納します。
		/// @remark `Arg::generator` の画素座標は左上が (0, 0) です。`Arg::generator0_1` では画素 (x, y) の中心を
		/// `((x + 0.5) / 幅, (y + 0.5) / 高さ)` に正規化します。例えば幅 2 の画像の U 座標は 0.25 と 0.75 です。
		/// @remark 寸法が範囲外の場合は生成関数を呼びません。
		/// @throws std::bad_alloc 画素のメモリ確保に失敗した場合
		/// @exception ... 生成関数が送出した例外を伝播します。
		[[nodiscard]]
		Image(Concept::Integral auto size, Arg::generator_<FunctionRef<Color()>> generator);

		/// @brief 各画素を生成する関数から正方形の画像を作成します。
		/// @param size 一辺の長さ（ピクセル）
		/// @param generator 画素の X, Y 座標を `int32` で受け取り、色を返す関数
		/// @see @ref image_generator "画素の生成順序と座標"
		[[nodiscard]]
		Image(Concept::Integral auto size, Arg::generator_<FunctionRef<Color(int32, int32)>> generator);

		/// @brief 各画素を生成する関数から正方形の画像を作成します。
		/// @param size 一辺の長さ（ピクセル）
		/// @param generator 画素の座標を `Point` で受け取り、色を返す関数
		/// @see @ref image_generator "画素の生成順序と座標"
		[[nodiscard]]
		Image(Concept::Integral auto size, Arg::generator_<FunctionRef<Color(Point)>> generator);

		/// @brief 正規化した画素中心の座標から正方形の画像を作成します。
		/// @param size 一辺の長さ（ピクセル）
		/// @param generator 画素中心の U, V 座標を `double` で受け取り、色を返す関数
		/// @see @ref image_generator "画素の生成順序と座標"、premultiplyAlpha() の作例
		[[nodiscard]]
		Image(Concept::Integral auto size, Arg::generator0_1_<FunctionRef<Color(double, double)>> generator);

		/// @brief 正規化した画素中心の座標から正方形の画像を作成します。
		/// @param size 一辺の長さ（ピクセル）
		/// @param generator 画素中心の UV 座標を `Vec2` で受け取り、色を返す関数
		/// @see @ref image_generator "画素の生成順序と座標"、premultiplyAlpha() の作例
		[[nodiscard]]
		Image(Concept::Integral auto size, Arg::generator0_1_<FunctionRef<Color(Vec2)>> generator);

		/// @brief 各画素を生成する関数から画像を作成します。
		/// @param width 幅（ピクセル）
		/// @param height 高さ（ピクセル）
		/// @param generator 引数を取らずに色を返す関数
		/// @see @ref image_generator "画素の生成順序と座標"
		[[nodiscard]]
		Image(Concept::Integral auto width, Concept::Integral auto height, Arg::generator_<FunctionRef<Color()>> generator);

		/// @brief 各画素を生成する関数から画像を作成します。
		/// @param width 幅（ピクセル）
		/// @param height 高さ（ピクセル）
		/// @param generator 画素の X, Y 座標を `int32` で受け取り、色を返す関数
		/// @see @ref image_generator "画素の生成順序と座標"
		[[nodiscard]]
		Image(Concept::Integral auto width, Concept::Integral auto height, Arg::generator_<FunctionRef<Color(int32, int32)>> generator);

		/// @brief 各画素を生成する関数から画像を作成します。
		/// @param width 幅（ピクセル）
		/// @param height 高さ（ピクセル）
		/// @param generator 画素の座標を `Point` で受け取り、色を返す関数
		/// @see @ref image_generator "画素の生成順序と座標"
		[[nodiscard]]
		Image(Concept::Integral auto width, Concept::Integral auto height, Arg::generator_<FunctionRef<Color(Point)>> generator);

		/// @brief 正規化した画素中心の座標から画像を作成します。
		/// @param width 幅（ピクセル）
		/// @param height 高さ（ピクセル）
		/// @param generator 画素中心の U, V 座標を `double` で受け取り、色を返す関数
		/// @see @ref image_generator "画素の生成順序と座標"、premultiplyAlpha() の作例
		[[nodiscard]]
		Image(Concept::Integral auto width, Concept::Integral auto height, Arg::generator0_1_<FunctionRef<Color(double, double)>> generator);

		/// @brief 正規化した画素中心の座標から画像を作成します。
		/// @param width 幅（ピクセル）
		/// @param height 高さ（ピクセル）
		/// @param generator 画素中心の UV 座標を `Vec2` で受け取り、色を返す関数
		/// @see @ref image_generator "画素の生成順序と座標"、premultiplyAlpha() の作例
		[[nodiscard]]
		Image(Concept::Integral auto width, Concept::Integral auto height, Arg::generator0_1_<FunctionRef<Color(Vec2)>> generator);

		/// @brief 各画素を生成する関数から画像を作成します。
		/// @param size 幅と高さ（ピクセル）
		/// @param generator 引数を取らずに色を返す関数
		/// @see @ref image_generator "画素の生成順序と座標"
		[[nodiscard]]
		Image(Size size, Arg::generator_<FunctionRef<Color()>> generator);

		/// @brief 各画素を生成する関数から画像を作成します。
		/// @param size 幅と高さ（ピクセル）
		/// @param generator 画素の X, Y 座標を `int32` で受け取り、色を返す関数
		/// @see @ref image_generator "画素の生成順序と座標"
		[[nodiscard]]
		Image(Size size, Arg::generator_<FunctionRef<Color(int32, int32)>> generator);

		/// @brief 各画素を生成する関数から画像を作成します。
		/// @param size 幅と高さ（ピクセル）
		/// @param generator 画素の座標を `Point` で受け取り、色を返す関数
		/// @see @ref image_generator "画素の生成順序と座標"
		[[nodiscard]]
		Image(Size size, Arg::generator_<FunctionRef<Color(Point)>> generator);

		/// @brief 正規化した画素中心の座標から画像を作成します。
		/// @param size 幅と高さ（ピクセル）
		/// @param generator 画素中心の U, V 座標を `double` で受け取り、色を返す関数
		/// @see @ref image_generator "画素の生成順序と座標"、premultiplyAlpha() の作例
		[[nodiscard]]
		Image(Size size, Arg::generator0_1_<FunctionRef<Color(double, double)>> generator);

		/// @brief 正規化した画素中心の座標から画像を作成します。
		/// @param size 幅と高さ（ピクセル）
		/// @param generator 画素中心の UV 座標を `Vec2` で受け取り、色を返す関数
		/// @see @ref image_generator "画素の生成順序と座標"、premultiplyAlpha() の作例
		[[nodiscard]]
		Image(Size size, Arg::generator0_1_<FunctionRef<Color(Vec2)>> generator);

		/// @brief 画像ファイルの内容から画像データを作成します。
		/// @param path 画像ファイルのパス
		/// @param premultiplyAlpha アルファ乗算処理を適用するか
		/// @param format 画像ファイルのフォーマット。`ImageFormat::Unspecified` の場合は自動で判断
		[[nodiscard]]
		explicit Image(FilePathView path, PremultiplyAlpha premultiplyAlpha = PremultiplyAlpha::Yes, ImageFormat format = ImageFormat::Unspecified);

		/// @brief Reader から画像ファイルを読み込んで画像データを作成します。
		/// @param reader Reader オブジェクト
		/// @param premultiplyAlpha アルファ乗算処理を適用するか
		/// @param format 画像ファイルのフォーマット。`ImageFormat::Unspecified` の場合は自動で判断
		[[nodiscard]]
		explicit Image(std::unique_ptr<IReader> reader, PremultiplyAlpha premultiplyAlpha = PremultiplyAlpha::Yes, ImageFormat format = ImageFormat::Unspecified);

		/// @brief リーダーから画像を読み込みます。デコードに失敗した場合は空の画像になります。
		/// @tparam Reader `IReader` を継承したリーダーの型
		/// @param reader ムーブして使用するリーダー
		/// @param premultiplyAlpha 読み込んだ画素にアルファ乗算を適用するか
		/// @param format 画像のフォーマット。`ImageFormat::Unspecified` で自動判別
		template <ReaderObject Reader>
		[[nodiscard]]
		explicit Image(Reader&& reader, PremultiplyAlpha premultiplyAlpha = PremultiplyAlpha::Yes, ImageFormat format = ImageFormat::Unspecified);

		/// @brief 一方の画像ファイルから RGB チャンネルを、もう一方の画像ファイルからアルファチャンネルを読み込んで画像データを作成します。
		/// @param rgb RGB チャンネルの画像ファイルのパス
		/// @param alpha アルファチャンネルの画像ファイルのパス（R 成分がアルファチャンネルとして使用されます）
		/// @param premultiplyAlpha アルファ乗算処理を適用するか
		[[nodiscard]]
		Image(FilePathView rgb, FilePathView alpha, PremultiplyAlpha premultiplyAlpha = PremultiplyAlpha::Yes);

		/// @brief 指定した色を RGB チャンネルに、指定した画像ファイルの内容をアルファチャンネルに使用して画像データを作成します。
		/// @param rgb RGB チャンネルの色
		/// @param alpha アルファチャンネルの画像ファイルのパス（R 成分がアルファチャンネルとして使用されます）
		/// @param premultiplyAlpha アルファ乗算処理を適用するか
		[[nodiscard]]
		Image(Color rgb, FilePathView alpha, PremultiplyAlpha premultiplyAlpha = PremultiplyAlpha::Yes);

		/// @brief 絵文字から正方形の画像を作成します。生成に失敗した場合は空の画像になります。
		/// @param emoji 絵文字
		/// @param size 一辺の長さ（1～16384 ピクセル）
		/// @see Emoji::CreateImage()
		[[nodiscard]]
		explicit Image(const Emoji& emoji, int32 size = Emoji::DefaultSize);

		/// @brief アイコンから画像を作成します。生成に失敗した場合は空の画像になります。
		/// @param icon アイコン
		/// @param size 描画に使うフォントサイズ。画像の幅と高さは字形によって決まります。
		/// @see Icon::CreateImage()
		[[nodiscard]]
		Image(const Icon& icon, int32 size);

		/// @brief 二次元配列から画像データを作成します。
		/// @param grid 二次元配列
		[[nodiscard]]
		explicit Image(const Grid<Color>& grid);

		/// @brief 二次元配列から画像データを作成します。
		/// @param grid 二次元配列
		[[nodiscard]]
		explicit Image(const Grid<ColorF>& grid);

		/// @brief 二次元配列の各要素を色に変換して画像データを作成します。
		/// @tparam Type 二次元配列の要素の型
		/// @tparam Fty 変換関数の型
		/// @param grid 二次元配列
		/// @param converter const Type& を受け取り、Color に暗黙変換できる値を返す関数
		/// @remark 行優先の順序で各要素を 1 回ずつ変換します。アルファ乗算は適用しません。
		/// @remark grid が空、または寸法が MaxWidth / MaxHeight を超える場合は空の画像になり、converter は呼ばれません。
		/// @throws std::bad_alloc メモリ確保に失敗した場合
		/// @exception ... converter の呼び出しや戻り値の Color への変換が送出した例外を伝播します。
		template <class Type, class Fty>
		[[nodiscard]]
		explicit Image(const Grid<Type>& grid, Fty converter)
			requires std::is_invocable_r_v<Color, Fty&, const Type&>;

		////////////////////////////////////////////////////////////////
		//
		//	operator =
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像をコピー代入します。
		/// @param other コピー元の画像
		/// @return *this
		/// @throws std::bad_alloc メモリ確保に失敗した場合。代入先の画像は変更されません。
		Image& operator =(const Image& other);

		/// @brief 画像をムーブ代入します。
		/// @param other ムーブ元の画像。自分自身への代入を除き、代入後は空になります。
		/// @return *this
		Image& operator =(Image&& other) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	width, height
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像の幅（ピクセル）を返します。
		/// @return 画像の幅（ピクセル）
		[[nodiscard]]
		int32 width() const noexcept;

		/// @brief 画像の高さ（ピクセル）を返します。
		/// @return 画像の高さ（ピクセル）
		[[nodiscard]]
		int32 height() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	bytesPerRow
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像の各行のサイズ（バイト）を返します。
		/// @remark `(width() * sizeof(Color))` です。
		/// @return 画像の各行のサイズ（バイト）
		[[nodiscard]]
		uint32 bytesPerRow() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	size
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像の幅と高さ（ピクセル）を返します。
		/// @return 画像の幅と高さ（ピクセル）
		[[nodiscard]]
		Size size() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	size_bytes
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像のデータサイズ（バイト）を返します。
		/// @remark `(stride() * height())` です。
		/// @return 画像のデータサイズ（バイト）
		[[nodiscard]]
		size_t size_bytes() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	pixelCount
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像の総ピクセル数を返します。
		/// @remark `(width() * height())` です。
		/// @return 画像の総ピクセル数
		[[nodiscard]]
		size_t pixelCount() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isEmpty
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像が空であるかを返します。
		/// @return 画像が空である場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isEmpty() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator bool
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像が空でないかを返します。
		/// @return 画像が空でない場合 true, それ以外の場合は false
		[[nodiscard]]
		explicit operator bool() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	horizontalAspectRatio
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像の幅を高さで割った値を返します。
		/// @tparam Float 戻り値の浮動小数点型
		/// @return 幅と高さの比。空の画像の場合は 0
		template <Concept::FloatingPoint Float = double>
		[[nodiscard]]
		Float horizontalAspectRatio() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	shrink_to_fit
		//
		////////////////////////////////////////////////////////////////

		/// @brief 使用するメモリ量を現在のサイズまで切り詰めます。
		void shrink_to_fit();

		////////////////////////////////////////////////////////////////
		//
		//	clear
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像を消去し、空の画像にします。
		/// @remark メモリを解放したい場合は、さらに shrink_to_fit() を呼びます。
		void clear() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	release
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像を消去して空の画像にし、使用するメモリ量を切り詰めます。
		/// @remark 動的に確保した記憶領域をアロケータへ返します。OS への返却を保証するものではありません。
		void release();

		////////////////////////////////////////////////////////////////
		//
		//	swap
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像を別の画像と交換します。
		/// @param image 交換する画像
		void swap(Image& image) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	row
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した行の要素にアクセスするビューを返します。
		/// @param y 行のインデックス
		/// @return 指定した行の要素にアクセスするビュー
		[[nodiscard]]
		std::span<Color> row(size_t y) & noexcept;

		/// @brief 指定した行の要素にアクセスするビューを返します。
		/// @param y 行のインデックス
		/// @return 指定した行の要素にアクセスするビュー
		[[nodiscard]]
		std::span<const Color> row(size_t y) const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void row(size_t y) const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	column
		//
		////////////////////////////////////////////////////////////////

	# if defined(__cpp_lib_ranges_stride)

		/// @brief 指定した列の要素にアクセスするビューを返します。
		/// @param x 列のインデックス
		/// @return 指定した列の要素にアクセスするビュー
		/// @remark ダングリング参照を防ぐため、右辺値オブジェクトからの呼び出しはコンパイルエラーになります。
		[[nodiscard]]
		auto column(size_t x) & noexcept;

		/// @brief 指定した列の要素にアクセスするビューを返します。
		/// @param x 列のインデックス
		/// @return 指定した列の要素にアクセスするビュー
		/// @remark ダングリング参照を防ぐため、右辺値オブジェクトからの呼び出しはコンパイルエラーになります。
		[[nodiscard]]
		auto column(size_t x) const& noexcept;

		void column(size_t) && = delete;

		void column(size_t) const&& = delete;

	# endif

		////////////////////////////////////////////////////////////////
		//
		//	operator ()
		//
		////////////////////////////////////////////////////////////////

		/// @brief 左上座標と辺の長さを指定して正方形領域を参照します。
		/// @param x 左上の X 座標
		/// @param y 左上の Y 座標
		/// @param size 幅と高さ（ピクセル）
		/// @see operator()(Rect)
		[[nodiscard]]
		MutableImageView operator ()(int32 x, int32 y, int32 size) & noexcept;

		/// @brief 左上座標と辺の長さを指定して正方形領域を参照します。
		/// @param x 左上の X 座標
		/// @param y 左上の Y 座標
		/// @param size 幅と高さ（ピクセル）
		/// @see operator()(Rect)
		[[nodiscard]]
		ImageView operator ()(int32 x, int32 y, int32 size) const& noexcept;

		/// @brief 左上座標と幅・高さを指定して矩形領域を参照します。
		/// @param x 左上の X 座標
		/// @param y 左上の Y 座標
		/// @param w 幅（ピクセル）
		/// @param h 高さ（ピクセル）
		/// @see operator()(Rect)
		[[nodiscard]]
		MutableImageView operator ()(int32 x, int32 y, int32 w, int32 h) & noexcept;

		/// @brief 左上座標と幅・高さを指定して矩形領域を参照します。
		/// @param x 左上の X 座標
		/// @param y 左上の Y 座標
		/// @param w 幅（ピクセル）
		/// @param h 高さ（ピクセル）
		/// @see operator()(Rect)
		[[nodiscard]]
		ImageView operator ()(int32 x, int32 y, int32 w, int32 h) const& noexcept;

		/// @brief 左上座標と幅・高さを指定して矩形領域を参照します。
		/// @param pos 左上の座標
		/// @param w 幅（ピクセル）
		/// @param h 高さ（ピクセル）
		/// @see operator()(Rect)
		[[nodiscard]]
		MutableImageView operator ()(Point pos, int32 w, int32 h) & noexcept;

		/// @brief 左上座標と幅・高さを指定して矩形領域を参照します。
		/// @param pos 左上の座標
		/// @param w 幅（ピクセル）
		/// @param h 高さ（ピクセル）
		/// @see operator()(Rect)
		[[nodiscard]]
		ImageView operator ()(Point pos, int32 w, int32 h) const& noexcept;

		/// @brief 左上座標とサイズを指定して矩形領域を参照します。
		/// @param x 左上の X 座標
		/// @param y 左上の Y 座標
		/// @param size 幅と高さ（ピクセル）
		/// @see operator()(Rect)
		[[nodiscard]]
		MutableImageView operator ()(int32 x, int32 y, Size size) & noexcept;

		/// @brief 左上座標とサイズを指定して矩形領域を参照します。
		/// @param x 左上の X 座標
		/// @param y 左上の Y 座標
		/// @param size 幅と高さ（ピクセル）
		/// @see operator()(Rect)
		[[nodiscard]]
		ImageView operator ()(int32 x, int32 y, Size size) const& noexcept;

		/// @brief 左上座標と辺の長さを指定して正方形領域を参照します。
		/// @param pos 左上の座標
		/// @param size 幅と高さ（ピクセル）
		/// @see operator()(Rect)
		[[nodiscard]]
		MutableImageView operator ()(Point pos, int32 size) & noexcept;

		/// @brief 左上座標と辺の長さを指定して正方形領域を参照します。
		/// @param pos 左上の座標
		/// @param size 幅と高さ（ピクセル）
		/// @see operator()(Rect)
		[[nodiscard]]
		ImageView operator ()(Point pos, int32 size) const& noexcept;

		/// @brief 左上座標とサイズを指定して矩形領域を参照します。
		/// @param pos 左上の座標
		/// @param size 幅と高さ（ピクセル）
		/// @see operator()(Rect)
		[[nodiscard]]
		MutableImageView operator ()(Point pos, Size size) & noexcept;

		/// @brief 左上座標とサイズを指定して矩形領域を参照します。
		/// @param pos 左上の座標
		/// @param size 幅と高さ（ピクセル）
		/// @see operator()(Rect)
		[[nodiscard]]
		ImageView operator ()(Point pos, Size size) const& noexcept;

		/// @brief 画像と rect の交差領域を参照するビューを返します。
		/// @param rect 画像内の座標での矩形
		/// @return 交差がない場合や rect の幅・高さが非正の場合は空のビュー
		/// @remark 借用と無効化の規則は ImageView を参照してください。ImageView::subview() と同じ clipping を行います。
		[[nodiscard]]
		MutableImageView operator ()(Rect rect) & noexcept;

		/// @brief 画像と rect の交差領域を参照するビューを返します。
		/// @param rect 画像内の座標での矩形
		/// @return 交差がない場合や rect の幅・高さが非正の場合は空のビュー
		/// @remark 借用と無効化の規則は ImageView を参照してください。ImageView::subview() と同じ clipping を行います。
		[[nodiscard]]
		ImageView operator ()(Rect rect) const& noexcept;

		/// @brief 一時画像からの借用を禁止します。
		void operator ()(int32 x, int32 y, int32 size) const&& = delete;
		void operator ()(int32 x, int32 y, int32 w, int32 h) const&& = delete;
		void operator ()(Point pos, int32 w, int32 h) const&& = delete;
		void operator ()(int32 x, int32 y, Size size) const&& = delete;
		void operator ()(Point pos, int32 size) const&& = delete;
		void operator ()(Point pos, Size size) const&& = delete;
		void operator ()(Rect rect) const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	cloned
		//
		////////////////////////////////////////////////////////////////

		/// @brief 内容をコピーした新しい画像を作成して返します。
		/// @return 内容をコピーした新しい画像
		[[nodiscard]]
		Image cloned() const&;

		/// @brief 内容をコピーした新しい画像を作成して返します。
		/// @return 内容をコピーした新しい画像
		[[nodiscard]]
		Image cloned() && noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	indexInBounds
		//
		////////////////////////////////////////////////////////////////

		/// @brief `image[y][x]` の添字が画像の範囲内かを調べます。
		/// @param y 行のインデックス
		/// @param x 列のインデックス
		/// @return `y` が [0, height())、`x` が [0, width()) の範囲にある場合は `true`
		[[nodiscard]]
		bool indexInBounds(int64 y, int64 x) const noexcept;

		/// @brief 指定した画素が画像の範囲内かを調べます。
		/// @param pos 左上を (0, 0) とする画素の座標
		/// @return `indexInBounds(pos.y, pos.x)` と同じ結果
		[[nodiscard]]
		bool indexInBounds(Point pos) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator []
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した行の先頭ポインタを返します。
		/// @param y 位置（行）
		/// @remark image[y][x] で指定したピクセルにアクセスします。
		/// @return 指定した行の先頭ポインタ
		[[nodiscard]]
		Color* operator [](size_t y) &;

		/// @brief 指定した行の先頭ポインタを返します。
		/// @param y 位置（行）
		/// @remark image[y][x] で指定したピクセルにアクセスします。
		/// @return 指定した行の先頭ポインタ
		[[nodiscard]]
		const Color* operator [](size_t y) const&;

		/// @brief const 右辺値からの借用を禁止します。
		void operator [](size_t y) const&& = delete;

		/// @brief 指定した位置のピクセルの参照を返します。
		/// @param pos 位置
		/// @return 指定した位置のピクセルの参照
		[[nodiscard]]
		Color& operator [](Point pos)&;

		/// @brief 指定した位置のピクセルの参照を返します。
		/// @param pos 位置
		/// @return 指定した位置のピクセルの参照
		[[nodiscard]]
		const Color& operator [](Point pos) const&;

		/// @brief const 右辺値からの借用を禁止します。
		void operator [](Point pos) const&& = delete;

		/// @brief 指定した位置のピクセルを返します。
		/// @param pos 位置
		/// @return 指定した位置のピクセル
		[[nodiscard]]
		Color operator [](Point pos)&&;

		/// @brief 指定した位置のピクセルの参照を返します。
		/// @param y 位置（行）
		/// @param x 位置（列）
		/// @remark image[y, x] で指定したピクセルにアクセスします。
		/// @return 指定した位置のピクセルの参照
		[[nodiscard]]
		Color& operator [](size_t y, size_t x)&;

		/// @brief 指定した位置のピクセルの参照を返します。
		/// @param y 位置（行）
		/// @param x 位置（列）
		/// @remark image[y, x] で指定したピクセルにアクセスします。
		/// @return 指定した位置のピクセルの参照
		[[nodiscard]]
		const Color& operator [](size_t y, size_t x) const&;

		/// @brief const 右辺値からの借用を禁止します。
		void operator [](size_t y, size_t x) const&& = delete;

		/// @brief 指定した位置のピクセルを返します。
		/// @param y 位置（行）
		/// @param x 位置（列）
		/// @remark image[y, x] で指定したピクセルにアクセスします。
		/// @return 指定した位置のピクセル
		[[nodiscard]]
		Color operator [](size_t y, size_t x)&&;

		////////////////////////////////////////////////////////////////
		//
		//	data
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像データの先頭ポインタを返します。
		/// @return 画像データの先頭ポインタ
		/// @remark 先頭ポインタは `DataAlignment` にアラインメントされています。
		/// @remark メモリは `DataAlignment` の倍数になるよう（必要な場合は余分に）確保されています。
		[[nodiscard]]
		Color* data() &;

		/// @brief 画像データの先頭ポインタを返します。
		/// @return 画像データの先頭ポインタ
		/// @remark 先頭ポインタは `DataAlignment` にアラインメントされています。
		/// @remark メモリは `DataAlignment` の倍数になるよう（必要な場合は余分に）確保されています。
		[[nodiscard]]
		const Color* data() const&;

		/// @brief const 右辺値からの借用を禁止します。
		void data() const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	dataAsUint8
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像データの先頭ポインタを uint8* 型で返します。
		/// @return 画像データの先頭ポインタ
		/// @remark 先頭ポインタは `DataAlignment` にアラインメントされています。
		/// @remark メモリは `DataAlignment` の倍数になるよう（必要な場合は余分に）確保されています。
		[[nodiscard]]
		uint8* dataAsUint8() &;

		/// @brief 画像データの先頭ポインタを uint8* 型で返します。
		/// @return 画像データの先頭ポインタ
		/// @remark 先頭ポインタは `DataAlignment` にアラインメントされています。
		/// @remark メモリは `DataAlignment` の倍数になるよう（必要な場合は余分に）確保されています。
		[[nodiscard]]
		const uint8* dataAsUint8() const&;

		/// @brief const 右辺値からの借用を禁止します。
		void dataAsUint8() const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	begin, end
		//
		////////////////////////////////////////////////////////////////

		/// @brief ピクセル配列の先頭位置を指すイテレータを返します。
		/// @return ピクセル配列の先頭位置を指すイテレータ
		[[nodiscard]]
		iterator begin() & noexcept;

		/// @brief ピクセル配列の終端位置を指すイテレータを返します。
		/// @return ピクセル配列の終端位置を指すイテレータ
		[[nodiscard]]
		iterator end() & noexcept;

		/// @brief ピクセル配列の先頭位置を指すイテレータを返します。
		/// @return ピクセル配列の先頭位置を指すイテレータ
		[[nodiscard]]
		const_iterator begin() const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void begin() const&& = delete;

		/// @brief ピクセル配列の終端位置を指すイテレータを返します。
		/// @return ピクセル配列の終端位置を指すイテレータ
		[[nodiscard]]
		const_iterator end() const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void end() const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	cbegin, cend
		//
		////////////////////////////////////////////////////////////////

		/// @brief ピクセル配列の先頭位置を指すイテレータを返します。
		/// @return ピクセル配列の先頭位置を指すイテレータ
		[[nodiscard]]
		const_iterator cbegin() const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void cbegin() const&& = delete;

		/// @brief ピクセル配列の終端位置を指すイテレータを返します。
		/// @return ピクセル配列の終端位置を指すイテレータ
		[[nodiscard]]
		const_iterator cend() const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void cend() const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	rbegin, rend
		//
		////////////////////////////////////////////////////////////////

		/// @brief ピクセル配列の末尾位置を指すリバース・イテレータを返します。
		/// @return ピクセル配列の末尾位置を指すリバース・イテレータ
		[[nodiscard]]
		reverse_iterator rbegin() & noexcept;

		/// @brief ピクセル配列の先端位置を指すリバース・イテレータを返します。
		/// @return ピクセル配列の先端位置を指すリバース・イテレータ
		[[nodiscard]]
		reverse_iterator rend() & noexcept;

		/// @brief ピクセル配列の末尾位置を指すリバース・イテレータを返します。
		/// @return ピクセル配列の末尾位置を指すリバース・イテレータ
		[[nodiscard]]
		const_reverse_iterator rbegin() const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void rbegin() const&& = delete;

		/// @brief ピクセル配列の先端位置を指すリバース・イテレータを返します。
		/// @return ピクセル配列の先端位置を指すリバース・イテレータ
		[[nodiscard]]
		const_reverse_iterator rend() const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void rend() const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	crbegin, crend
		//
		////////////////////////////////////////////////////////////////

		/// @brief ピクセル配列の末尾位置を指すリバース・イテレータを返します。
		/// @return ピクセル配列の末尾位置を指すリバース・イテレータ
		[[nodiscard]]
		const_reverse_iterator crbegin() const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void crbegin() const&& = delete;

		/// @brief ピクセル配列の先端位置を指すリバース・イテレータを返します。
		/// @return ピクセル配列の先端位置を指すリバース・イテレータ
		[[nodiscard]]
		const_reverse_iterator crend() const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void crend() const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	fill
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像を指定した色で塗りつぶします。
		/// @param color そのまま格納する RGBA。乗算済み画像に半透明色を使う場合は `color.premultiplied()`
		void fill(Color color) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	resize
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像のサイズを変更します。
		/// @param width 新しい幅（ピクセル）
		/// @param height 新しい高さ（ピクセル）
		/// @remark サイズが変更された場合、画像の内容は不定になります。
		/// @throws std::bad_alloc メモリ確保に失敗した場合。画像は変更されません。
		void resize(size_t width, size_t height);

		/// @brief 画像のサイズを変更します。
		/// @param size 新しい幅と高さ（ピクセル）
		/// @remark サイズが変更された場合、画像の内容は不定になります。
		/// @throws std::bad_alloc メモリ確保に失敗した場合。画像は変更されません。
		void resize(Size size);

		/// @brief 画像のサイズを変更します。
		/// @param width 新しい幅（ピクセル）
		/// @param height 新しい高さ（ピクセル）
		/// @param fillColor リサイズ後の画像を塗りつぶす色
		/// @remark リサイズ後の画像は `fillColor` で塗りつぶされます。
		/// @throws std::bad_alloc メモリ確保に失敗した場合。画像は変更されません。
		void resize(size_t width, size_t height, Color fillColor);

		/// @brief 画像のサイズを変更します。
		/// @param size 新しい幅と高さ（ピクセル）
		/// @param fillColor リサイズ後の画像を塗りつぶす色
		/// @remark リサイズ後の画像は `fillColor` で塗りつぶされます。
		/// @throws std::bad_alloc メモリ確保に失敗した場合。画像は変更されません。
		void resize(Size size, Color fillColor);

		////////////////////////////////////////////////////////////////
		//
		//	resizeHeight
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像の高さを変更します。
		/// @param height 新しい高さ（ピクセル）
		/// @remark 高さが増えた部分は `Color{ 0, 0, 0, 0 }` で塗りつぶされます。
		/// @throws std::bad_alloc メモリ確保に失敗した場合。画像は変更されません。
		void resizeHeight(size_t height);

		/// @brief 画像の高さを変更します。
		/// @param height 新しい高さ（ピクセル）
		/// @param fillColor 増えた部分を塗りつぶす色
		/// @remark 高さが増えた部分は `fillColor` で塗りつぶされます。
		/// @throws std::bad_alloc メモリ確保に失敗した場合。画像は変更されません。
		void resizeHeight(size_t height, Color fillColor);

		////////////////////////////////////////////////////////////////
		//
		//	premultiplyAlpha
		//
		////////////////////////////////////////////////////////////////

		/// @brief 全画素の RGB にアルファ値を乗算します。アルファ値は変更しません。
		/// @param useSIMD 利用可能な場合に SIMD による高速化を許可するか
		/// @remark RGB の各成分に `A / 255.0` を掛けて最も近い整数に丸めます。例えば (255, 128, 0, 128) は (128, 64, 0, 128) になります。
		/// @remark `Texture{ image }` は画素をそのまま使います。半透明の色をアルファ未乗算で作成した場合は、標準の 2D 描画用にテクスチャを作る前に 1 回だけ呼びます。
		/// 画像ファイルから既定の設定で読み込んだ画像は乗算済みです。
		/// @remark 画素の生成時に Color::premultiplied() の戻り値を格納すれば、後から画像全体を走査する処理を省けます。
		/// @par 画素の中心座標から、縁に向かって透明になる光を作る例
		/// @code
		/// # include <Siv3D.hpp>
		///
		/// void Main()
		/// {
		/// 	Image image{ 256, Arg::generator0_1 = [](Vec2 uv)
		/// 	{
		/// 		const double a = Max(0.0, 1.0 - 4.0 * (uv - Vec2{ 0.5, 0.5 }).lengthSq());
		/// 		return ColorF{ 1.0, a * a }.toColor();
		/// 	} };
		/// 	image.premultiplyAlpha();
		/// 	const Texture light{ image };
		///
		/// 	while (System::Update())
		/// 	{
		/// 		light.drawAt(340, 300, Palette::Skyblue);
		/// 		light.drawAt(460, 300, Palette::Orange);
		/// 	}
		/// }
		/// @endcode
		/// @see unpremultiplyAlpha()
		void premultiplyAlpha(bool useSIMD = true);

		////////////////////////////////////////////////////////////////
		//
		//	unpremultiplyAlpha
		//
		////////////////////////////////////////////////////////////////

		/// @brief 全画素のアルファ乗算を解除します。アルファ値は変更しません。
		/// @param useSIMD 利用可能な場合に SIMD による高速化を許可するか
		/// @remark Color::unpremultiplied() と同じ結果になります。`A > 0` では RGB の各成分を `255.0 / A` 倍して四捨五入し、
		/// 上限を 255 とします。`A == 0` では RGB をすべて 0 にします。
		/// 乗算時に丸めや完全な透明化で失われた色は復元できません。
		/// @see premultiplyAlpha()
		void unpremultiplyAlpha(bool useSIMD = true);

		////////////////////////////////////////////////////////////////
		//
		//	bgraToRGBA
		//
		////////////////////////////////////////////////////////////////

		/// @brief 全画素の R と B を入れ替え、BGRA 順に格納されたデータを RGBA 順に変換します。
		/// @param useSIMD 利用可能な場合に SIMD による高速化を許可するか
		void bgraToRGBA(bool useSIMD = true);

		////////////////////////////////////////////////////////////////
		//
		//	encodePNG
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像を既定の圧縮設定で PNG 形式にエンコードします。
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return PNG データ。失敗した場合は空の Blob
		/// @see @ref image_save_alpha
		[[nodiscard]]
		Blob encodePNG(IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const;

		/// @brief 画像を既定の圧縮レベルで PNG 形式にエンコードします。
		/// @param filter フィルタの候補
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return PNG データ。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encodePNG(PNGFilter filter, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const;

		/// @brief 画像を PNG 形式にエンコードします。
		/// @param filter フィルタの候補
		/// @param compressionLevel 圧縮レベル（0 ～ 9）
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return PNG データ。圧縮レベルが範囲外の場合やエンコードに失敗した場合は空の Blob
		/// @see PNGEncoder
		[[nodiscard]]
		Blob encodePNG(PNGFilter filter, int32 compressionLevel, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	save
		//
		////////////////////////////////////////////////////////////////

		/// @anchor image_save_alpha
		/// @brief 拡張子に応じた形式で画像を保存します。
		/// @param path 保存先のファイルパス
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return 保存に成功した場合は true、失敗した場合は false
		/// @remark PNG・WebP・TIFF・TGA・GIF では、乗算済みの RGB を未乗算に戻します。アルファが 0 のときは黒になります。
		/// 透明画素の RGB も残すには `Image{ path, PremultiplyAlpha::No }` で読み、`image.save(U"out.png", IsAlphaPremultiplied::No)` で保存します。
		/// @remark BMP・JPEG・PPM は格納された RGB を使い、アルファを破棄します。乗算済みなら黒背景に重ねた色になります。
		/// @remark DDS は格納値を BC7 で圧縮し、ミップマップを生成します。幅と高さはそれぞれ 4 の倍数にしてください。
		/// @see BCnEncoder
		bool save(FilePathView path, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const;

		/// @brief 形式を指定して画像を保存します。
		/// @param path 保存先のファイルパス
		/// @param format 保存形式。`ImageFormat::Unspecified` のときは拡張子から判断
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return 保存に成功した場合は true、失敗した場合は false
		/// @see @ref image_save_alpha
		bool save(FilePathView path, ImageFormat format, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwrite
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像の画素を dst の pos へ上書きコピーします。
		/// @remark dst の範囲外を切り捨てます。alpha 合成は行いません。同じ Image へのコピーは何もしません。
		void overwrite(Image& dst, Point pos) const;

		/// @brief 画像の画素をビューの局所座標 pos へ上書きコピーします。
		/// @remark 範囲・重複の扱いは ImageView::overwrite() と同じです。
		void overwrite(MutableImageView dst, Point pos = Point{ 0, 0 }) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	swap
		//
		////////////////////////////////////////////////////////////////

		/// @brief 2 つの画像の画素データとサイズを交換します。
		/// @param lhs 交換する画像
		/// @param rhs 交換するもう一方の画像
		friend void swap(Image& lhs, Image& rhs) noexcept
		{
			lhs.swap(rhs);
		}

		////////////////////////////////////////////////////////////////
		//
		//	operator ==
		//
		////////////////////////////////////////////////////////////////

		/// @brief 2 つの画像データが等しいかを返します。
		/// @param lhs 一方の画像データ
		/// @param rhs もう一方の画像データ
		/// @return 2 つの画像データが等しい場合 true, それ以外の場合は false
		friend bool operator ==(const Image& lhs, const Image& rhs) noexcept
		{
			return ((lhs.m_size == rhs.m_size)
				&& (std::memcmp(lhs.m_pixels.data(), rhs.m_pixels.data(), lhs.size_bytes()) == 0));
		}

		////////////////////////////////////////////////////////////////
		//
		//	get_if
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定座標の要素へのポインタを返します。範囲外（負の座標を含む）では nullptr を返します。
		[[nodiscard]]
		Color* get_if(Point pos) & noexcept;

		/// @brief 指定位置の要素へのポインタを返します。範囲外では nullptr を返します。
		[[nodiscard]]
		Color* get_if(size_t y, size_t x) & noexcept;

		/// @brief 指定位置の要素へのポインタを返します。範囲外では nullptr を返します。
		[[nodiscard]]
		const Color* get_if(Point pos) const& noexcept;

		/// @brief 指定位置の要素へのポインタを返します。範囲外では nullptr を返します。
		[[nodiscard]]
		const Color* get_if(size_t y, size_t x) const& noexcept;

		void get_if(Point) const&& = delete;
		void get_if(size_t, size_t) const&& = delete;

	private:

		Size m_size{ 0, 0 };

		base_type m_pixels;

		[[nodiscard]]
		static constexpr size_t PaddedCapacity(size_t count) noexcept;

		void reserveForResize(size_t count);

		[[nodiscard]]
		static constexpr Size ValidImageSizeOrEmpty(Concept::Integral auto width, Concept::Integral auto height) noexcept;

		[[nodiscard]]
		static constexpr Size ToImageSize(Concept::Integral auto width, Concept::Integral auto height) noexcept;
	};
}

# include "detail/Image.ipp"

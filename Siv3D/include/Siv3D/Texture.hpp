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
# include "Anchor.hpp"
# include "PredefinedNamedParameter.hpp"
# include "PredefinedYesNo.hpp"
# include "Colors.hpp"
# include "IReader.hpp"
# include "Grid.hpp"
# include "TextureDesc.hpp"
# include "TextureFormat.hpp"
# include "AssetHandle.hpp"
# include "2DShapesFwd.hpp"

# if SIV3D_PLATFORM(WINDOWS)

	struct ID3D11Texture2D;

# endif

namespace s3d
{
	class HalfFloat;
	struct Emoji;
	struct Icon;
	struct TextureRegion;
	struct TexturedQuad;
	struct TexturedRoundRect;
	struct BCnData;

	////////////////////////////////////////////////////////////////
	//
	//	Texture
	//
	////////////////////////////////////////////////////////////////

	/// @brief 画像を GPU に保持し、繰り返し描画するためのテクスチャです。
	/// @remark `Main()` の開始後に作成してください。コピーや部分テクスチャは同じ GPU リソースを共有します。
	/// 画像の読み込みや GPU リソースの作成に失敗すると空になります。作成できたかは `if (texture)` で判定できます。
	/// @remark 同じ画像を繰り返し描く場合は、テクスチャを再利用すると、毎回の画像の読み込みや GPU への転送を省けます。
	/// 同じサイズ・形式の画像で頻繁に内容を更新する場合は DynamicTexture が適しています。
	///
	/// @par 範囲の指定と描画
	/// `texture(x, y, w, h)` は元画像のピクセル単位で、`texture.uv(u, v, w, h)` は画像全体を幅・高さ 1 として切り出します。
	/// どちらも描画サイズや向きを変更できる TextureRegion を返します。
	/// `region()` / `regionAt()` は描画せずに配置領域を求め、`draw()` / `drawAt()` は描画してその領域を返します。
	/// 位置と戻り値は描画時の座標変換を適用する前の座標です。
	/// @see @ref texture_tiling "1 枚の画像を繰り返し敷き詰める"
	///
	/// @par 縦横比を保って写真を正方形に配置する
	/// 左は `fitted()` で写真全体を枠内に収め、右は `drawCover()` で枠いっぱいに描いてはみ出す部分を切り落とします。
	/// @code
	/// # include <Siv3D.hpp>
	///
	/// void Main()
	/// {
	/// 	const Texture photo{ U"example/bay.jpg" };
	/// 	if (not photo)
	/// 	{
	/// 		return;
	/// 	}
	///
	/// 	const RectF left{ 48, 140, 320, 320 };
	/// 	const RectF right = left.movedBy(384, 0);
	/// 	const auto thumbnail = photo.fitted(left.size);
	///
	/// 	while (System::Update())
	/// 	{
	/// 		thumbnail.drawAt(left.center());
	/// 		photo.drawCover(right);
	/// 		left.drawFrame(2, Palette::Skyblue);
	/// 		right.drawFrame(2, Palette::Skyblue);
	/// 	}
	/// }
	/// @endcode
	class Texture : public AssetHandle<Texture>
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デフォルトコンストラクタ。空のテクスチャを作成します。
		[[nodiscard]]
		Texture();

		/// @brief 画像の画素をそのまま使ってテクスチャを作成します。
		/// @param image 画像。空の場合は空のテクスチャになります。
		/// @param desc テクスチャの設定。`sRGB` に応じて RGBA 各 8 ビットの形式を選びます。
		/// @remark アルファ乗算は行いません。標準の 2D 描画にはアルファ乗算済みの画像を使ってください。
		[[nodiscard]]
		explicit Texture(const Image& image, TextureDesc desc = TextureDesc::Default2D);

		/// @brief 画像とミップマップからテクスチャを作成します。
		/// @param image レベル 0 の画像。空の場合は空のテクスチャになります。
		/// @param mipmaps レベル 1 から順に並べた画像。各辺は前段の半分（端数切り捨て、最小 1）で、途中の段まで指定できます。空の配列ならレベル 0 だけを使います。
		/// @param desc テクスチャの設定。ミップマップが無効の場合は基本画像だけを使います。
		/// @remark ミップマップが有効なとき、規定のサイズに合わない画像や 1×1 より後の画像があれば、警告を 1 回出し、その直前の段までを使います。
		[[nodiscard]]
		Texture(const Image& image, const Array<Image>& mipmaps, TextureDesc desc = TextureDesc::Default2D);

		/// @brief 画像ファイルを読み込んでテクスチャを作成します。
		/// @anchor texture_file
		/// @param path 画像ファイルのパス
		/// @param desc テクスチャの設定
		/// @remark 通常の画像は `Image` の既定と同じくアルファ乗算して読み込みます。
		/// 対応する BCn 圧縮 DDS は圧縮されたまま読み込み、`desc.hasMipmap` にかかわらずファイル内のミップレベルを使います。
		[[nodiscard]]
		explicit Texture(FilePathView path, TextureDesc desc = TextureDesc::Default2D);

		/// @brief リーダーから画像を読み込んでテクスチャを作成します。
		/// @param reader 所有権を移すリーダー。`nullptr` または開いていない場合は空のテクスチャになります。
		/// @param desc テクスチャの設定
		/// @see @ref texture_file "画像の読み込みとミップマップ"
		[[nodiscard]]
		explicit Texture(std::unique_ptr<IReader> reader, TextureDesc desc = TextureDesc::Default2D);

		/// @brief リーダーをムーブして画像を読み込み、テクスチャを作成します。
		/// @tparam Reader `IReader` を継承するムーブ構築可能な型
		/// @param reader リーダーの一時オブジェクト、または `std::move(reader)` で渡すリーダー
		/// @param desc テクスチャの設定
		/// @see @ref texture_file "画像の読み込みとミップマップ"
		template <ReaderObject Reader>
		[[nodiscard]]
		explicit Texture(Reader&& reader, TextureDesc desc = TextureDesc::Default2D);

		/// @brief 同じサイズの 2 枚の画像を合成して、アルファ乗算済みのテクスチャを作成します。
		/// @param rgb RGB 成分を使う画像ファイルのパス。元のアルファ値は使いません。
		/// @param alpha R 成分をアルファ値に使う画像ファイルのパス。サイズが一致しない場合は空のテクスチャになります。
		/// @param desc テクスチャの設定
		[[nodiscard]]
		Texture(FilePathView rgb, FilePathView alpha, TextureDesc desc = TextureDesc::Default2D);

		/// @brief 指定した色と画像の濃淡からアルファ乗算済みのテクスチャを作成します。
		/// @param rgb RGB 成分を使う色。元のアルファ値は使いません。
		/// @param alpha R 成分をアルファ値に使う画像ファイルのパス
		/// @param desc テクスチャの設定
		[[nodiscard]]
		Texture(const Color& rgb, FilePathView alpha, TextureDesc desc = TextureDesc::Default2D);

		/// @brief 絵文字からテクスチャを作成します。
		/// @param emoji 絵文字
		/// @param desc テクスチャの設定
		/// @remark テクスチャのサイズは `Emoji::ImageSize` です。
		[[nodiscard]]
		explicit Texture(const Emoji& emoji, TextureDesc desc = TextureDesc::Default2D);

		/// @brief 絵文字からテクスチャを作成します。
		/// @param emoji 絵文字
		/// @param size 正方形の一辺の長さ（1～16384 ピクセル）
		/// @param desc テクスチャの設定
		[[nodiscard]]
		explicit Texture(const Emoji& emoji, int32 size, TextureDesc desc = TextureDesc::Default2D);

		/// @brief アイコンからテクスチャを作成します。
		/// @param icon アイコン
		/// @param size アイコンの描画に使うフォントサイズ。テクスチャの幅と高さは字形によって決まります。
		/// @param desc テクスチャの設定
		[[nodiscard]]
		explicit Texture(const Icon& icon, int32 size, TextureDesc desc = TextureDesc::Default2D);
		
		/// @brief 図形を白で塗りつぶした正方形のテクスチャを作成します。
		/// @param shape 図形
		/// @param size 一辺の長さ（ピクセル）
		/// @param desc テクスチャの設定
		/// @remark 例えば `const Texture star{ Shape2D::Star(30), 64 };` を一度作成しておくと、描画時に色を変えて再利用できます。
		/// @see @ref texture_shape2d "図形の配置と描画"
		[[nodiscard]]
		explicit Texture(const Shape2D& shape, int32 size, TextureDesc desc = TextureDesc::Default2D);

		/// @brief 図形を白で塗りつぶしたテクスチャを作成します。
		/// @anchor texture_shape2d
		/// @param shape 図形。頂点を順に結んだ輪郭を使います。
		/// @param size 幅と高さ（ピクセル）。各辺が 1～16384 の範囲外の場合は空のテクスチャになります。
		/// @param desc テクスチャの設定。距離場の生成は行いません。
		/// @remark 図形の原点を画像の中心に置き、1 単位を 1 ピクセルとして描きます。画像の外側は切り取られます。
		/// 背景は透明で、縁にはアンチエイリアスがかかります。頂点が 3 個未満のときは画像全体が透明になります。
		/// @see Shape2D::overwrite()
		[[nodiscard]]
		explicit Texture(const Shape2D& shape, const Size& size, TextureDesc desc = TextureDesc::Default2D);

		/// @brief 図形の枠だけを白で描いた正方形のテクスチャを作成します。
		/// @param shape 図形
		/// @param size 一辺の長さ（ピクセル）
		/// @param thickness 枠の太さ（ピクセル）。`Arg::thickness = 4` のように指定します。
		/// @param desc テクスチャの設定
		/// @see @ref texture_shape2d_frame "図形の枠の描画"
		[[nodiscard]]
		explicit Texture(const Shape2D& shape, int32 size, Arg::thickness_<double> thickness, TextureDesc desc = TextureDesc::Default2D);

		/// @brief 図形の枠だけを白で描いたテクスチャを作成します。
		/// @anchor texture_shape2d_frame
		/// @param shape 図形
		/// @param size 幅と高さ（ピクセル）
		/// @param thickness 輪郭を中心とした枠の太さ（ピクセル）。0 以下の場合は画像全体が透明になります。
		/// @param desc テクスチャの設定
		/// @remark 枠の角は丸くなります。枠の外側も収めるには、太さの半分以上の余白を確保してください。
		/// @see @ref texture_shape2d "図形の配置と描画"
		/// @see Shape2D::overwriteFrame()
		[[nodiscard]]
		explicit Texture(const Shape2D& shape, const Size& size, Arg::thickness_<double> thickness, TextureDesc desc = TextureDesc::Default2D);

		// 幅と高さを並べた指定が、正方形の一辺と枠の太さとして解釈されるのを防ぐ
		Texture(const Shape2D&, int32, double, TextureDesc = TextureDesc::Default2D) = delete;
		Texture(const Shape2D&, const Size&, double, TextureDesc = TextureDesc::Default2D) = delete;

		/// @brief 各要素を 1 画素として `R8_Unorm` 形式のテクスチャを作成します。
		/// @param image 各画素の R 成分（0～255 が 0～1 に対応）
		/// @param desc テクスチャの設定
		[[nodiscard]]
		explicit Texture(const Grid<uint8>& image, TextureDesc desc = TextureDesc::Default2D);

		/// @brief 各要素を 1 画素として `R16_Float` 形式のテクスチャを作成します。
		/// @param image 各画素の R 成分（半精度浮動小数点数）
		/// @param desc テクスチャの設定
		[[nodiscard]]
		explicit Texture(const Grid<HalfFloat>& image, TextureDesc desc = TextureDesc::Default2D);

		/// @brief 各要素を 1 画素として `R8G8B8A8_Unorm` 形式のテクスチャを作成します。
		/// @param image 各画素の色（RGBA 各 8 ビット）
		/// @param desc テクスチャの設定
		/// @remark `desc.sRGB` にかかわらずこの形式を使います。sRGB 形式には `CreateR8G8B8A8_Unorm_SRGB()` を使ってください。
		[[nodiscard]]
		explicit Texture(const Grid<Color>& image, TextureDesc desc = TextureDesc::Default2D);

		/// @brief 各要素を 1 画素として `R32_Float` 形式のテクスチャを作成します。
		/// @param image 各画素の R 成分（単精度浮動小数点数）
		/// @param desc テクスチャの設定
		[[nodiscard]]
		explicit Texture(const Grid<float>& image, TextureDesc desc = TextureDesc::Default2D);

		/// @brief 各要素を 1 画素として `R32G32_Float` 形式のテクスチャを作成します。
		/// @param image 画素ごとのベクトル。`x`、`y` をそれぞれ R、G 成分に使います。
		/// @param desc テクスチャの設定
		[[nodiscard]]
		explicit Texture(const Grid<Float2>& image, TextureDesc desc = TextureDesc::Default2D);

		/// @brief 各要素を 1 画素として `R32G32B32A32_Float` 形式のテクスチャを作成します。
		/// @param image 画素ごとのベクトル。`x`、`y`、`z`、`w` をそれぞれ R、G、B、A 成分に使います。
		/// @param desc テクスチャの設定
		[[nodiscard]]
		explicit Texture(const Grid<Float4>& image, TextureDesc desc = TextureDesc::Default2D);

		/// @brief BCn 圧縮データからテクスチャを作成します。
		/// @param bcnData レベル 0 から順に並べた BCn 圧縮データ。基底の幅・高さは各 4～16384 の 4 の倍数で、ミップは途中の段まで指定できます。
		/// @remark 作成に成功すると、`isSRGB()` は `bcnData.format.isSRGB()` と一致します。
		/// @remark 形式または基底サイズが条件外の場合、レベル 0 がない場合、またはそのバイト数が TextureFormat::packedDataSize() と異なる場合は、空のテクスチャになります。
		/// @remark レベル 1 以降でバイト数が合わない段や 1×1 より後の段があれば、警告を 1 回出し、その直前の段までを使います。
		[[nodiscard]]
		explicit Texture(const BCnData& bcnData);

		////////////////////////////////////////////////////////////////
		//
		//	(destructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デストラクタ
		virtual ~Texture();

		////////////////////////////////////////////////////////////////
		//
		//	width, height
		//
		////////////////////////////////////////////////////////////////

		/// @brief テクスチャの幅（ピクセル）を返します。
		/// @return テクスチャの幅（ピクセル）
		[[nodiscard]]
		int32 width() const;

		/// @brief テクスチャの高さ（ピクセル）を返します。
		/// @return テクスチャの高さ（ピクセル）
		[[nodiscard]]
		int32 height() const;

		////////////////////////////////////////////////////////////////
		//
		//	size
		//
		////////////////////////////////////////////////////////////////

		/// @brief テクスチャの幅と高さを返します。
		/// @return レベル 0 のサイズ（ピクセル）
		/// @remark 空のテクスチャでは代替画像のサイズが返ることがあります。空の判定には `isEmpty()` を使ってください。
		[[nodiscard]]
		Size size() const;

		////////////////////////////////////////////////////////////////
		//
		//	horizontalAspectRatio
		//
		////////////////////////////////////////////////////////////////

		/// @brief テクスチャのアスペクト比（幅 / 高さ）を返します。
		/// @tparam Float アスペクト比の型
		/// @return テクスチャのアスペクト比（幅 / 高さ）
		template <Concept::FloatingPoint Float = double>
		[[nodiscard]]
		Float horizontalAspectRatio() const;

		////////////////////////////////////////////////////////////////
		//
		//	getDesc
		//
		////////////////////////////////////////////////////////////////

		/// @brief テクスチャの設定を返します。
		/// @return テクスチャに記録された設定
		/// @remark 実際に確保されたミップレベル数は `mipLevels()`、画素形式は `format()` で確認できます。
		[[nodiscard]]
		TextureDesc getDesc() const;

		////////////////////////////////////////////////////////////////
		//
		//	hasMipmaps
		//
		////////////////////////////////////////////////////////////////

		/// @brief 元のサイズより小さいミップレベルがあるかを返します。
		/// @return `mipLevels()` が 2 以上なら `true`、それ以外は `false`
		[[nodiscard]]
		bool hasMipmaps() const;

		////////////////////////////////////////////////////////////////
		//
		//	isSRGB
		//
		////////////////////////////////////////////////////////////////

		/// @brief テクスチャの設定で sRGB が有効かを返します。
		/// @return `getDesc().sRGB` の値
		/// @remark `Grid<Color>` から作成する場合など、画素形式が固定のときも、作成時の `desc.sRGB` の値を保持します。
		/// サンプリング時に sRGB からリニアへの変換が行われる形式かどうかは `format().isSRGB()` で確認できます。
		[[nodiscard]]
		bool isSRGB() const;

		////////////////////////////////////////////////////////////////
		//
		//	isSDF
		//
		////////////////////////////////////////////////////////////////

		/// @brief テクスチャに SDF（符号付き距離場）の設定があるかを返します。
		/// @return `getDesc().isSDF` の値
		[[nodiscard]]
		bool isSDF() const;

		////////////////////////////////////////////////////////////////
		//
		//	mipLevels
		//
		////////////////////////////////////////////////////////////////

		/// @brief 確保されているミップレベルの数を返します。
		/// @return 元の画像（レベル 0）を含む段数。元の画像だけの場合は 1
		[[nodiscard]]
		uint32 mipLevels() const;

		////////////////////////////////////////////////////////////////
		//
		//	mipSize
		//
		////////////////////////////////////////////////////////////////

		/// @brief 確保されているミップレベルのサイズを返します。
		/// @param level ミップレベル（0 が元のサイズ）
		/// @return サイズ（ピクセル）。空のテクスチャ、存在しないレベルでは { 0, 0 }
		[[nodiscard]]
		Size mipSize(uint32 level) const;

		////////////////////////////////////////////////////////////////
		//
		//	format
		//
		////////////////////////////////////////////////////////////////

		/// @brief テクスチャのフォーマットを返します。
		/// @return テクスチャのフォーマット
		[[nodiscard]]
		TextureFormat format() const;

		////////////////////////////////////////////////////////////////
		//
		//	hasDepth
		//
		////////////////////////////////////////////////////////////////

		/// @brief テクスチャが深度バッファを持つかを返します。
		/// @return 深度バッファを持つ場合は `true`、それ以外は `false`
		[[nodiscard]]
		bool hasDepth() const;

		////////////////////////////////////////////////////////////////
		//
		//	swap
		//
		////////////////////////////////////////////////////////////////

		/// @brief 別の Texture と内容を交換します。
		/// @param other 別の Texture
		void swap(Texture& other) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	region
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した位置にテクスチャを描画する際の領域を返します。
		/// @param x テクスチャの左上を配置する X 座標
		/// @param y テクスチャの左上を配置する Y 座標
		/// @return テクスチャが描画される領域
		[[nodiscard]]
		Rect region(int32 x, int32 y) const;

		/// @brief 指定した位置にテクスチャを描画する際の領域を返します。
		/// @param pos テクスチャの左上を配置する座標
		/// @return テクスチャが描画される領域
		[[nodiscard]]
		Rect region(Point pos = Point{ 0, 0 }) const;

		/// @brief 指定した位置にテクスチャを描画する際の領域を返します。
		/// @param x テクスチャの左上を配置する X 座標
		/// @param y テクスチャの左上を配置する Y 座標
		/// @return テクスチャが描画される領域
		[[nodiscard]]
		RectF region(double x, double y) const;

		/// @brief 指定した位置にテクスチャを描画する際の領域を返します。
		/// @param pos テクスチャの左上を配置する座標
		/// @return テクスチャが描画される領域
		[[nodiscard]]
		RectF region(Vec2 pos) const;

		////////////////////////////////////////////////////////////////
		//
		//	regionAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した位置を中心にテクスチャを描画する際の領域を返します。
		/// @param x テクスチャの中心を配置する X 座標
		/// @param y テクスチャの中心を配置する Y 座標
		/// @return テクスチャが描画される領域
		[[nodiscard]]
		RectF regionAt(double x, double y) const;

		/// @brief 指定した位置を中心にテクスチャを描画する際の領域を返します。
		/// @param pos テクスチャの中心を配置する座標
		/// @return テクスチャが描画される領域
		[[nodiscard]]
		RectF regionAt(Vec2 pos) const;

		////////////////////////////////////////////////////////////////
		//
		//	draw
		//
		////////////////////////////////////////////////////////////////

		/// @brief 位置 (0, 0) にテクスチャを描画します。
		/// @param diffuse 描画時に乗算する色
		/// @return テクスチャが描画された領域
		RectF draw(const ColorF& diffuse = Palette::White) const;

		/// @brief 位置 (0, 0) にテクスチャを描画します。
		/// @param topLeftColor 描画時に左上の頂点に乗算する色
		/// @param topRightColor 描画時に右上の頂点に乗算する色
		/// @param bottomRightColor 描画時に右下の頂点に乗算する色
		/// @param bottomLeftColor 描画時に左下の頂点に乗算する色
		/// @return テクスチャが描画された領域
		RectF draw(const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const;

		/// @brief 位置 (0, 0) にテクスチャを描画します。
		/// @param topColor 描画時に上側の頂点に乗算する色
		/// @param bottomColor 描画時に下側の頂点に乗算する色
		/// @return テクスチャが描画された領域
		RectF draw(Arg::top_<ColorF> topColor, Arg::bottom_<ColorF> bottomColor) const;

		/// @brief 位置 (0, 0) にテクスチャを描画します。
		/// @param leftColor 描画時に左側の頂点に乗算する色
		/// @param rightColor 描画時に右側の頂点に乗算する色
		/// @return テクスチャが描画された領域
		RectF draw(Arg::left_<ColorF> leftColor, Arg::right_<ColorF> rightColor) const;

		/// @brief 指定した位置にテクスチャを描画します。
		/// @param x テクスチャの左上を配置する X 座標
		/// @param y テクスチャの左上を配置する Y 座標
		/// @param diffuse 描画時に乗算する色
		/// @return テクスチャが描画された領域
		RectF draw(double x, double y, const ColorF& diffuse = Palette::White) const;

		/// @brief 指定した位置にテクスチャを描画します。
		/// @param x テクスチャの左上を配置する X 座標
		/// @param y テクスチャの左上を配置する Y 座標
		/// @param topLeftColor 描画時に左上の頂点に乗算する色
		/// @param topRightColor 描画時に右上の頂点に乗算する色
		/// @param bottomRightColor 描画時に右下の頂点に乗算する色
		/// @param bottomLeftColor 描画時に左下の頂点に乗算する色
		/// @return テクスチャが描画された領域
		RectF draw(double x, double y, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const;

		/// @brief 指定した位置にテクスチャを描画します。
		/// @param x テクスチャの左上を配置する X 座標
		/// @param y テクスチャの左上を配置する Y 座標
		/// @param topColor 描画時に上側の頂点に乗算する色
		/// @param bottomColor 描画時に下側の頂点に乗算する色
		/// @return テクスチャが描画された領域
		RectF draw(double x, double y, Arg::top_<ColorF> topColor, Arg::bottom_<ColorF> bottomColor) const;

		/// @brief 指定した位置にテクスチャを描画します。
		/// @param x テクスチャの左上を配置する X 座標
		/// @param y テクスチャの左上を配置する Y 座標
		/// @param leftColor 描画時に左側の頂点に乗算する色
		/// @param rightColor 描画時に右側の頂点に乗算する色
		/// @return テクスチャが描画された領域
		RectF draw(double x, double y, Arg::left_<ColorF> leftColor, Arg::right_<ColorF> rightColor) const;

		/// @brief 指定した位置にテクスチャを描画します。
		/// @param pos テクスチャの左上を配置する座標
		/// @param diffuse 描画時に乗算する色
		/// @return テクスチャが描画された領域
		RectF draw(const Vec2& pos, const ColorF& diffuse = Palette::White) const;

		/// @brief 指定した位置にテクスチャを描画します。
		/// @param pos テクスチャの左上を配置する座標
		/// @param topLeftColor 描画時に左上の頂点に乗算する色
		/// @param topRightColor 描画時に右上の頂点に乗算する色
		/// @param bottomRightColor 描画時に右下の頂点に乗算する色
		/// @param bottomLeftColor 描画時に左下の頂点に乗算する色
		/// @return テクスチャが描画された領域
		RectF draw(const Vec2& pos, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const;

		/// @brief 指定した位置にテクスチャを描画します。
		/// @param pos テクスチャの左上を配置する座標
		/// @param topColor 描画時に上側の頂点に乗算する色
		/// @param bottomColor 描画時に下側の頂点に乗算する色
		/// @return テクスチャが描画された領域
		RectF draw(const Vec2& pos, Arg::top_<ColorF> topColor, Arg::bottom_<ColorF> bottomColor) const;

		/// @brief 指定した位置にテクスチャを描画します。
		/// @param pos テクスチャの左上を配置する座標
		/// @param leftColor 描画時に左側の頂点に乗算する色
		/// @param rightColor 描画時に右側の頂点に乗算する色
		/// @return テクスチャが描画された領域
		RectF draw(const Vec2& pos, Arg::left_<ColorF> leftColor, Arg::right_<ColorF> rightColor) const;

		/// @brief 指定したアンカーを基準にテクスチャを描画します。
		/// @param anchor 指定座標に合わせる画像上の基準位置
		/// @param x アンカーの X 座標
		/// @param y アンカーの Y 座標
		/// @param diffuse 描画時に乗算する色
		/// @return テクスチャが描画された領域
		RectF draw(Anchor anchor, double x, double y, const ColorF& diffuse = Palette::White) const;

		/// @brief 指定したアンカーを基準にテクスチャを描画します。
		/// @param anchor 指定座標に合わせる画像上の基準位置
		/// @param pos アンカーの座標
		/// @param diffuse 描画時に乗算する色
		/// @return テクスチャが描画された領域
		RectF draw(Anchor anchor, const Vec2& pos, const ColorF& diffuse = Palette::White) const;

		/// @brief 指定したアンカーを基準にテクスチャを描画します。
		/// @param anchor 指定座標に合わせる画像上の基準位置
		/// @param x アンカーの X 座標
		/// @param y アンカーの Y 座標
		/// @param topLeftColor 描画時に左上の頂点に乗算する色
		/// @param topRightColor 描画時に右上の頂点に乗算する色
		/// @param bottomRightColor 描画時に右下の頂点に乗算する色
		/// @param bottomLeftColor 描画時に左下の頂点に乗算する色
		/// @return テクスチャが描画された領域
		RectF draw(Anchor anchor, double x, double y, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const;

		/// @brief 指定したアンカーを基準にテクスチャを描画します。
		/// @param anchor 指定座標に合わせる画像上の基準位置
		/// @param pos アンカーの座標
		/// @param topLeftColor 描画時に左上の頂点に乗算する色
		/// @param topRightColor 描画時に右上の頂点に乗算する色
		/// @param bottomRightColor 描画時に右下の頂点に乗算する色
		/// @param bottomLeftColor 描画時に左下の頂点に乗算する色
		/// @return テクスチャが描画された領域
		RectF draw(Anchor anchor, const Vec2& pos, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const;

		/// @brief 指定したアンカーを基準にテクスチャを描画します。
		/// @param anchor 指定座標に合わせる画像上の基準位置
		/// @param x アンカーの X 座標
		/// @param y アンカーの Y 座標
		/// @param topColor 描画時に上側の頂点に乗算する色
		/// @param bottomColor 描画時に下側の頂点に乗算する色
		/// @return テクスチャが描画された領域
		RectF draw(Anchor anchor, double x, double y, Arg::top_<ColorF> topColor, Arg::bottom_<ColorF> bottomColor) const;

		/// @brief 指定したアンカーを基準にテクスチャを描画します。
		/// @param anchor 指定座標に合わせる画像上の基準位置
		/// @param pos アンカーの座標
		/// @param topColor 描画時に上側の頂点に乗算する色
		/// @param bottomColor 描画時に下側の頂点に乗算する色
		/// @return テクスチャが描画された領域
		RectF draw(Anchor anchor, const Vec2& pos, Arg::top_<ColorF> topColor, Arg::bottom_<ColorF> bottomColor) const;

		/// @brief 指定したアンカーを基準にテクスチャを描画します。
		/// @param anchor 指定座標に合わせる画像上の基準位置
		/// @param x アンカーの X 座標
		/// @param y アンカーの Y 座標
		/// @param leftColor 描画時に左側の頂点に乗算する色
		/// @param rightColor 描画時に右側の頂点に乗算する色
		/// @return テクスチャが描画された領域
		RectF draw(Anchor anchor, double x, double y, Arg::left_<ColorF> leftColor, Arg::right_<ColorF> rightColor) const;

		/// @brief 指定したアンカーを基準にテクスチャを描画します。
		/// @param anchor 指定座標に合わせる画像上の基準位置
		/// @param pos アンカーの座標
		/// @param leftColor 描画時に左側の頂点に乗算する色
		/// @param rightColor 描画時に右側の頂点に乗算する色
		/// @return テクスチャが描画された領域
		RectF draw(Anchor anchor, const Vec2& pos, Arg::left_<ColorF> leftColor, Arg::right_<ColorF> rightColor) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した位置を中心にテクスチャを描画します。
		/// @param x テクスチャの中心を配置する X 座標
		/// @param y テクスチャの中心を配置する Y 座標
		/// @param diffuse 描画時に乗算する色
		/// @return テクスチャが描画された領域
		RectF drawAt(double x, double y, const ColorF& diffuse = Palette::White) const;

		/// @brief 指定した位置を中心にテクスチャを描画します。
		/// @param x テクスチャの中心を配置する X 座標
		/// @param y テクスチャの中心を配置する Y 座標
		/// @param topLeftColor 描画時に左上の頂点に乗算する色
		/// @param topRightColor 描画時に右上の頂点に乗算する色
		/// @param bottomRightColor 描画時に右下の頂点に乗算する色
		/// @param bottomLeftColor 描画時に左下の頂点に乗算する色
		/// @return テクスチャが描画された領域
		RectF drawAt(double x, double y, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const;

		/// @brief 指定した位置を中心にテクスチャを描画します。
		/// @param x テクスチャの中心を配置する X 座標
		/// @param y テクスチャの中心を配置する Y 座標
		/// @param topColor 描画時に上側の頂点に乗算する色
		/// @param bottomColor 描画時に下側の頂点に乗算する色
		/// @return テクスチャが描画された領域
		RectF drawAt(double x, double y, Arg::top_<ColorF> topColor, Arg::bottom_<ColorF> bottomColor) const;

		/// @brief 指定した位置を中心にテクスチャを描画します。
		/// @param x テクスチャの中心を配置する X 座標
		/// @param y テクスチャの中心を配置する Y 座標
		/// @param leftColor 描画時に左側の頂点に乗算する色
		/// @param rightColor 描画時に右側の頂点に乗算する色
		/// @return テクスチャが描画された領域
		RectF drawAt(double x, double y, Arg::left_<ColorF> leftColor, Arg::right_<ColorF> rightColor) const;

		/// @brief 指定した位置を中心にテクスチャを描画します。
		/// @param pos テクスチャの中心を配置する座標
		/// @param diffuse 描画時に乗算する色
		/// @return テクスチャが描画された領域
		RectF drawAt(const Vec2& pos, const ColorF& diffuse = Palette::White) const;

		/// @brief 指定した位置を中心にテクスチャを描画します。
		/// @param pos テクスチャの中心を配置する座標
		/// @param topLeftColor 描画時に左上の頂点に乗算する色
		/// @param topRightColor 描画時に右上の頂点に乗算する色
		/// @param bottomRightColor 描画時に右下の頂点に乗算する色
		/// @param bottomLeftColor 描画時に左下の頂点に乗算する色
		/// @return テクスチャが描画された領域
		RectF drawAt(const Vec2& pos, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const;

		/// @brief 指定した位置を中心にテクスチャを描画します。
		/// @param pos テクスチャの中心を配置する座標
		/// @param topColor 描画時に上側の頂点に乗算する色
		/// @param bottomColor 描画時に下側の頂点に乗算する色
		/// @return テクスチャが描画された領域
		RectF drawAt(const Vec2& pos, Arg::top_<ColorF> topColor, Arg::bottom_<ColorF> bottomColor) const;

		/// @brief 指定した位置を中心にテクスチャを描画します。
		/// @param pos テクスチャの中心を配置する座標
		/// @param leftColor 描画時に左側の頂点に乗算する色
		/// @param rightColor 描画時に右側の頂点に乗算する色
		/// @return テクスチャが描画された領域
		RectF drawAt(const Vec2& pos, Arg::left_<ColorF> leftColor, Arg::right_<ColorF> rightColor) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawCover
		//
		////////////////////////////////////////////////////////////////

		/// @anchor texture_draw_cover
		/// @brief 縦横比を保って矩形全体を覆うように拡大縮小し、中央を残して描画します。
		/// @param rect 描画先の矩形
		/// @param diffuse 描画時に乗算する色
		/// @return rect。描画しない場合は rect.pos を左上とする幅・高さ 0 の矩形
		/// @remark はみ出す部分は切り落とします。rect は draw() と同じ変換前の座標系で指定し、切り抜き後の矩形に描画時の座標変換が適用されます。
		/// @remark 描画元の幅または高さが 0、または rect の幅または高さが 0 以下の場合は描画しません。
		/// @see fitted()
		RectF drawCover(const RectF& rect, const ColorF& diffuse = Palette::White) const;

		/// @brief 縦横比を保って矩形全体を覆うように拡大縮小し、指定した基準位置を残して描画します。
		/// @param rect 描画先の矩形
		/// @param anchor 切り抜き後の画像で残す基準位置。TopCenter は上端中央、Center は中央、BottomRight は右下を揃えます。
		/// @param diffuse 描画時に乗算する色
		/// @return rect。描画しない場合は rect.pos を左上とする幅・高さ 0 の矩形
		/// @see @ref texture_draw_cover "座標系と空の領域の扱い"
		RectF drawCover(const RectF& rect, Anchor anchor, const ColorF& diffuse = Palette::White) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawClipped
		//
		////////////////////////////////////////////////////////////////

		/// @anchor texture_draw_clipped
		/// @brief 指定した位置にテクスチャを描画し、指定矩形の外側を切り落とします。
		/// @remark 描画位置と clipRect は draw() と同じ、描画変換前の座標系です。クリップ後の領域に描画時の座標変換が適用されます。
		/// @remark 描画幅または高さが 0、clipRect の幅または高さが 0 以下、または交差部分に面積がない場合は描画しません。
		/// @param x テクスチャの左上を配置する X 座標
		/// @param y テクスチャの左上を配置する Y 座標
		/// @param clipRect 描画を残す矩形
		/// @param diffuse 描画時に乗算する色
		/// @return 変換前のクリップ後の領域。幅と高さは非負で、描画領域がない場合はともに 0
		RectF drawClipped(double x, double y, const RectF& clipRect, const ColorF& diffuse = Palette::White) const;

		/// @brief 指定した位置にテクスチャを描画し、指定矩形の外側を切り落とします。
		/// @param pos テクスチャの左上を配置する座標
		/// @param clipRect 描画を残す矩形
		/// @param diffuse 描画時に乗算する色
		/// @return 変換前のクリップ後の領域
		/// @see @ref texture_draw_clipped "座標系と空の領域の扱い"
		RectF drawClipped(const Vec2& pos, const RectF& clipRect, const ColorF& diffuse = Palette::White) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawAtClipped
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した位置を中心にテクスチャを描画し、指定矩形の外側を切り落とします。
		/// @param x テクスチャの中心を配置する X 座標
		/// @param y テクスチャの中心を配置する Y 座標
		/// @param clipRect 描画を残す矩形
		/// @param diffuse 描画時に乗算する色
		/// @return 変換前のクリップ後の領域
		/// @see @ref texture_draw_clipped "座標系と空の領域の扱い"
		RectF drawAtClipped(double x, double y, const RectF& clipRect, const ColorF& diffuse = Palette::White) const;

		/// @brief 指定した位置を中心にテクスチャを描画し、指定矩形の外側を切り落とします。
		/// @param pos テクスチャの中心を配置する座標
		/// @param clipRect 描画を残す矩形
		/// @param diffuse 描画時に乗算する色
		/// @return 変換前のクリップ後の領域
		/// @see @ref texture_draw_clipped "座標系と空の領域の扱い"
		RectF drawAtClipped(const Vec2& pos, const RectF& clipRect, const ColorF& diffuse = Palette::White) const;

		////////////////////////////////////////////////////////////////
		//
		//	operator ()
		//
		////////////////////////////////////////////////////////////////

		/// @brief 元画像のピクセル座標で正方形を切り出します。
		/// @param x 範囲の左上の X 座標
		/// @param y 範囲の左上の Y 座標
		/// @param size 正方形の一辺の長さ（ピクセル）
		/// @return 指定した幅と高さを描画サイズとする部分テクスチャ
		/// @see @ref texture_crop "切り出しの座標系と範囲"
		[[nodiscard]]
		TextureRegion operator ()(double x, double y, double size) const;

		/// @brief 元画像のピクセル座標で矩形を切り出します。
		/// @anchor texture_crop
		/// @param x 範囲の左上の X 座標
		/// @param y 範囲の左上の Y 座標
		/// @param w 範囲の幅（ピクセル）
		/// @param h 範囲の高さ（ピクセル）
		/// @return 指定した幅と高さを描画サイズとする部分テクスチャ
		/// @remark 元画像の左上が `(0, 0)` です。範囲を画像内に制限しないため、画像の外側の見え方は描画時のサンプラ設定に従います。
		/// 例えば `texture(32, 0, 32, 32)` は横に並んだ 32×32 のコマの左から 2 番目を切り出します。
		/// @see uv()
		[[nodiscard]]
		TextureRegion operator ()(double x, double y, double w, double h) const;

		/// @brief 元画像のピクセル座標で矩形を切り出します。
		/// @param xy 範囲の左上の座標
		/// @param w 範囲の幅（ピクセル）
		/// @param h 範囲の高さ（ピクセル）
		/// @return 指定した幅と高さを描画サイズとする部分テクスチャ
		/// @see @ref texture_crop "切り出しの座標系と範囲"
		[[nodiscard]]
		TextureRegion operator ()(const Vec2& xy, double w, double h) const;

		/// @brief 元画像のピクセル座標で矩形を切り出します。
		/// @param x 範囲の左上の X 座標
		/// @param y 範囲の左上の Y 座標
		/// @param size 範囲の幅と高さ（ピクセル）
		/// @return 指定した幅と高さを描画サイズとする部分テクスチャ
		/// @see @ref texture_crop "切り出しの座標系と範囲"
		[[nodiscard]]
		TextureRegion operator ()(double x, double y, const SizeF& size) const;

		/// @brief 元画像のピクセル座標で正方形を切り出します。
		/// @param xy 範囲の左上の座標
		/// @param size 正方形の一辺の長さ（ピクセル）
		/// @return 指定した幅と高さを描画サイズとする部分テクスチャ
		/// @see @ref texture_crop "切り出しの座標系と範囲"
		[[nodiscard]]
		TextureRegion operator ()(const Vec2& xy, double size) const;

		/// @brief 元画像のピクセル座標で矩形を切り出します。
		/// @param xy 範囲の左上の座標
		/// @param size 範囲の幅と高さ（ピクセル）
		/// @return 指定した幅と高さを描画サイズとする部分テクスチャ
		/// @see @ref texture_crop "切り出しの座標系と範囲"
		[[nodiscard]]
		TextureRegion operator ()(const Vec2& xy, const SizeF& size) const;

		/// @brief 元画像のピクセル座標で矩形を切り出します。
		/// @param rect 切り出す矩形（ピクセル）
		/// @return 指定した幅と高さを描画サイズとする部分テクスチャ
		/// @see @ref texture_crop "切り出しの座標系と範囲"
		[[nodiscard]]
		TextureRegion operator ()(const RectF& rect) const;

		////////////////////////////////////////////////////////////////
		//
		//	uv
		//
		////////////////////////////////////////////////////////////////

		/// @brief UV 座標でテクスチャの一部を切り出します。
		/// @anchor texture_uv
		/// @param u 始点の U 座標
		/// @param v 始点の V 座標
		/// @param w 元画像の幅に対する割合
		/// @param h 元画像の高さに対する割合
		/// @return 描画サイズが `(width() * w, height() * h)` の部分テクスチャ
		/// @remark 元画像の左上が `(0, 0)`、右下が `(1, 1)` です。終点は `(u + w, v + h)` です。
		/// 例えば `texture.uv(0.5, 0, 0.5, 1)` は画像の右半分を切り出します。
		/// @see @ref texture_crop "ピクセル座標での切り出し"
		[[nodiscard]]
		TextureRegion uv(double u, double v, double w, double h) const;

		/// @brief 幅と高さに同じ割合を指定して切り出します。
		/// @param u 始点の U 座標
		/// @param v 始点の V 座標
		/// @param uvSize 元画像の幅と高さに対する割合
		/// @return 元画像と同じ縦横比の部分テクスチャ
		/// @see @ref texture_uv "UV 座標と描画サイズ"
		[[nodiscard]]
		TextureRegion uv(double u, double v, double uvSize) const;

		/// @brief UV 座標の矩形を切り出します。
		/// @param rect 始点と幅・高さを UV 座標で表した矩形
		/// @return 指定範囲に対応する描画サイズの部分テクスチャ
		/// @see @ref texture_uv "UV 座標と描画サイズ"
		[[nodiscard]]
		TextureRegion uv(const RectF& rect) const;

		////////////////////////////////////////////////////////////////
		//
		//	mirrored
		//
		////////////////////////////////////////////////////////////////

		/// @brief テクスチャを左右反転した部分テクスチャを作成します。
		/// @return 左右反転した部分テクスチャ
		[[nodiscard]]
		TextureRegion mirrored() const;

		/// @brief テクスチャを左右反転した部分テクスチャを作成します。
		/// @param doMirror `true` で左右反転
		/// @return 左右反転またはそのままの部分テクスチャ
		[[nodiscard]]
		TextureRegion mirrored(bool doMirror) const;

		////////////////////////////////////////////////////////////////
		//
		//	flipped
		//
		////////////////////////////////////////////////////////////////

		/// @brief テクスチャを上下反転した部分テクスチャを作成します。
		/// @return 上下反転した部分テクスチャ
		[[nodiscard]]
		TextureRegion flipped() const;

		/// @brief テクスチャを上下反転した部分テクスチャを作成します。
		/// @param doFlip `true` で上下反転
		/// @return 上下反転またはそのままの部分テクスチャ
		[[nodiscard]]
		TextureRegion flipped(bool doFlip) const;

		////////////////////////////////////////////////////////////////
		//
		//	scaled
		//
		////////////////////////////////////////////////////////////////

		/// @brief 元画像のサイズを基準に縦横を同じ倍率で拡縮します。
		/// @param s 縦横共通の倍率
		/// @return 参照範囲を保ち、描画サイズに倍率を掛けた部分テクスチャ
		[[nodiscard]]
		TextureRegion scaled(double s) const;

		/// @brief 元画像のサイズを基準に縦横を別々の倍率で拡縮します。
		/// @param xs 横方向の倍率
		/// @param ys 縦方向の倍率
		/// @return 参照範囲を保ち、描画サイズに倍率を掛けた部分テクスチャ
		[[nodiscard]]
		TextureRegion scaled(double xs, double ys) const;

		/// @brief 元画像のサイズを基準に縦横を別々の倍率で拡縮します。
		/// @param s 横方向と縦方向の倍率
		/// @return 参照範囲を保ち、描画サイズに倍率を掛けた部分テクスチャ
		[[nodiscard]]
		TextureRegion scaled(SizeF s) const;

		////////////////////////////////////////////////////////////////
		//
		//	resized
		//
		////////////////////////////////////////////////////////////////

		/// @brief 縦横比を保ち、長辺が指定した長さになるように拡縮します。
		/// @param size 長辺の長さ（ピクセル）。負の値を指定すると両軸を反転します。
		/// @return 拡縮後の部分テクスチャ。例えば元画像が 200×100 なら `resized(80)` で 80×40 になります。
		/// @remark 正方形にするには `resized(80, 80)` を使います。
		[[nodiscard]]
		TextureRegion resized(double size) const;

		/// @brief 描画する幅と高さを指定します。
		/// @param width 描画する幅（ピクセル）
		/// @param height 描画する高さ（ピクセル）
		/// @return 参照範囲を保ち、指定サイズに変えた部分テクスチャ
		[[nodiscard]]
		TextureRegion resized(double width, double height) const;

		/// @brief 描画するサイズを指定します。
		/// @param size 描画する幅と高さ（ピクセル）
		/// @return 参照範囲を保ち、指定サイズに変えた部分テクスチャ
		[[nodiscard]]
		TextureRegion resized(SizeF size) const;

		////////////////////////////////////////////////////////////////
		//
		//	repeated
		//
		////////////////////////////////////////////////////////////////

		/// @brief 縦横に同じ回数だけ繰り返す範囲を作成します。
		/// @param repeat 縦横共通の繰り返し回数。小数も指定できます。
		/// @return 幅と高さが元画像の `repeat` 倍の部分テクスチャ
		/// @see @ref texture_tiling "繰り返し描画のサンプラ設定"
		[[nodiscard]]
		TextureRegion repeated(double repeat) const;

		/// @brief 横と縦の繰り返し回数を指定します。
		/// @anchor texture_tiling
		/// @param xRepeat 横方向の繰り返し回数
		/// @param yRepeat 縦方向の繰り返し回数
		/// @return 描画サイズが `(width() * xRepeat, height() * yRepeat)` の部分テクスチャ
		/// @remark 同じ画像を隙間なく敷き詰める場合は `repeated()` や `mapped()` を使うと、1 つの長方形として描けます。
		/// どちらもサンプラ設定を変えないため、描画時に `SamplerState::RepeatLinear` などを指定してください。
		/// @code
		/// const ScopedRenderStates2D sampler{ SamplerState::RepeatLinear };
		/// texture.repeated(2.5, 1).draw(); // 横に 2 枚と右端に半枚
		/// @endcode
		[[nodiscard]]
		TextureRegion repeated(double xRepeat, double yRepeat) const;

		/// @brief 横と縦の繰り返し回数を指定します。
		/// @param repeat 横方向と縦方向の繰り返し回数
		/// @return 元画像の幅と高さにそれぞれの回数を掛けた描画サイズの部分テクスチャ
		/// @see @ref texture_tiling "繰り返し描画のサンプラ設定"
		[[nodiscard]]
		TextureRegion repeated(SizeF repeat) const;

		////////////////////////////////////////////////////////////////
		//
		//	mapped
		//
		////////////////////////////////////////////////////////////////

		/// @brief 元画像を等倍で敷き詰める正方形のサイズを指定します。
		/// @param size 正方形の一辺の長さ（ピクセル）
		/// @return 元画像の左上から指定サイズ分を参照する部分テクスチャ
		/// @see @ref texture_tiling "繰り返し描画のサンプラ設定"
		[[nodiscard]]
		TextureRegion mapped(double size) const;

		/// @brief 元画像を等倍で敷き詰める矩形のサイズを指定します。
		/// @param width 描画する幅（ピクセル）
		/// @param height 描画する高さ（ピクセル）
		/// @return 元画像の左上から指定サイズ分を参照する部分テクスチャ
		/// @remark 例えば 200×100 の画像に `mapped(300, 100)` を使うと、`repeated(1.5, 1)` と同じ範囲になります。
		/// @see @ref texture_tiling "繰り返し描画のサンプラ設定"
		[[nodiscard]]
		TextureRegion mapped(double width, double height) const;

		/// @brief 元画像を等倍で敷き詰める矩形のサイズを指定します。
		/// @param size 描画する幅と高さ（ピクセル）
		/// @return 元画像の左上から指定サイズ分を参照する部分テクスチャ
		/// @see @ref texture_tiling "繰り返し描画のサンプラ設定"
		[[nodiscard]]
		TextureRegion mapped(SizeF size) const;

		////////////////////////////////////////////////////////////////
		//
		//	fitted
		//
		////////////////////////////////////////////////////////////////

		/// @brief 元画像の縦横比を保ち、正方形の枠内に全体を収めます。
		/// @param size 枠の一辺の長さ（ピクセル）
		/// @param allowUpscaling 拡大を許可するか。`AllowUpscaling::No` で拡大を防げます。
		/// @return 指定した条件で枠内に収まる最大の部分テクスチャ
		[[nodiscard]]
		TextureRegion fitted(double size, AllowUpscaling allowUpscaling = AllowUpscaling::Yes) const;

		/// @brief 元画像の縦横比を保ち、指定サイズの枠内に全体を収めます。
		/// @param width 枠の幅（ピクセル）
		/// @param height 枠の高さ（ピクセル）
		/// @param allowUpscaling 拡大を許可するか。`AllowUpscaling::No` で拡大を防げます。
		/// @return 指定した条件で枠内に収まる最大の部分テクスチャ
		/// @see @ref texture_draw_cover "枠全体を覆うように描画する場合"
		[[nodiscard]]
		TextureRegion fitted(double width, double height, AllowUpscaling allowUpscaling = AllowUpscaling::Yes) const;

		/// @brief 元画像の縦横比を保ち、指定サイズの枠内に全体を収めます。
		/// @param size 枠の幅と高さ（ピクセル）
		/// @param allowUpscaling 拡大を許可するか。`AllowUpscaling::No` で拡大を防げます。
		/// @return 指定した条件で枠内に収まる最大の部分テクスチャ
		[[nodiscard]]
		TextureRegion fitted(const SizeF& size, AllowUpscaling allowUpscaling = AllowUpscaling::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	rotated
		//
		////////////////////////////////////////////////////////////////

		/// @brief 描画領域の中心を軸に回転した四角形を返します。
		/// @param angle 時計回りの回転角度（ラジアン）
		/// @return 回転後のテクスチャ付き四角形
		[[nodiscard]]
		TexturedQuad rotated(double angle) const;

		////////////////////////////////////////////////////////////////
		//
		//	rotatedAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した点を軸に回転した四角形を返します。
		/// @param x 回転中心の X 座標
		/// @param y 回転中心の Y 座標
		/// @param angle 時計回りの回転角度（ラジアン）
		/// @return 回転後のテクスチャ付き四角形。`drawAt()` で回転中心の配置先を指定できます。
		/// @remark 回転中心は元画像の左上を原点とするピクセル座標で指定します。
		[[nodiscard]]
		TexturedQuad rotatedAt(double x, double y, double angle) const;

		/// @brief 指定した点を軸に回転した四角形を返します。
		/// @param pos 回転中心の座標
		/// @param angle 時計回りの回転角度（ラジアン）
		/// @return 回転後のテクスチャ付き四角形。`drawAt()` で回転中心の配置先を指定できます。
		/// @remark 回転中心は元画像の左上を原点とするピクセル座標で指定します。
		[[nodiscard]]
		TexturedQuad rotatedAt(const Vec2& pos, double angle) const;

		////////////////////////////////////////////////////////////////
		//
		//	rounded
		//
		////////////////////////////////////////////////////////////////

		/// @brief テクスチャ全体の角を丸めます。
		/// @param r 角の半径（ピクセル）。絶対値を使い、短辺の半分を上限とします。
		/// @return 元画像と同じサイズのテクスチャ付き角丸長方形
		[[nodiscard]]
		TexturedRoundRect rounded(double r) const;

		/// @brief 元画像をピクセル座標で切り出し、その角を丸めます。
		/// @param x 切り出す範囲の左上の X 座標
		/// @param y 切り出す範囲の左上の Y 座標
		/// @param w 切り出す幅（ピクセル）
		/// @param h 切り出す高さ（ピクセル）
		/// @param r 角の半径（ピクセル）。絶対値を使い、短辺の半分を上限とします。
		/// @return 切り出したサイズのテクスチャ付き角丸長方形。描画起点は `(0, 0)`
		/// @remark 幅と高さの符号を保ち、半径の上限はそれぞれの絶対値から求めます。
		[[nodiscard]]
		TexturedRoundRect rounded(double x, double y, double w, double h, double r) const;

		////////////////////////////////////////////////////////////////
		//
		//	getD3D11Texture2D
		//
		////////////////////////////////////////////////////////////////

	# if SIV3D_PLATFORM(WINDOWS)

		/// @brief Direct3D 11 のテクスチャを取得します。
		/// @return テクスチャへの借用ポインタ。Direct3D 11 を使用していない場合は `nullptr`
		/// @remark 参照カウントは増えません。元のリソースを保持している間に使用し、返されたポインタに対して `Release()` を呼ばないでください。
		[[nodiscard]]
		ID3D11Texture2D* getD3D11Texture2D();

	# endif

		////////////////////////////////////////////////////////////////
		//
		//	swap
		//
		////////////////////////////////////////////////////////////////

		/// @brief 2 つの Texture を入れ替えます。
		/// @param lhs 一方の Texture
		/// @param rhs もう一方の Texture
		friend void swap(Texture& lhs, Texture& rhs) noexcept
		{
			lhs.swap(rhs);
		}

		////////////////////////////////////////////////////////////////
		//
		//	CreateR8_Unorm
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した色で塗りつぶした `R8_Unorm` 形式のテクスチャを作成します。
		/// @param size 幅と高さ（各 1～16384 ピクセル）
		/// @param color R 成分を使う塗りつぶし色
		/// @param desc ミップマップなどの設定
		/// @return 作成したテクスチャ。GPU リソースの作成に失敗した場合は空のテクスチャ
		[[nodiscard]]
		static Texture CreateR8_Unorm(const Size& size, const ColorF& color, TextureDesc desc = TextureDesc::Default2D);

		/// @brief 各要素を 1 画素として `R8_Unorm` 形式のテクスチャを作成します。
		/// @param image 各画素の R 成分（0～255 が 0～1 に対応）
		/// @param desc ミップマップなどの設定
		/// @return 作成したテクスチャ。入力が空の場合や GPU リソースの作成に失敗した場合は空のテクスチャ
		[[nodiscard]]
		static Texture CreateR8_Unorm(const Grid<uint8>& image, TextureDesc desc = TextureDesc::Default2D);

		////////////////////////////////////////////////////////////////
		//
		//	CreateR8G8_Unorm
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した色で塗りつぶした `R8G8_Unorm` 形式のテクスチャを作成します。
		/// @param size 幅と高さ（各 1～16384 ピクセル）
		/// @param color RG 成分を使う塗りつぶし色
		/// @param desc ミップマップなどの設定
		/// @return 作成したテクスチャ。GPU リソースの作成に失敗した場合は空のテクスチャ
		[[nodiscard]]
		static Texture CreateR8G8_Unorm(const Size& size, const ColorF& color, TextureDesc desc = TextureDesc::Default2D);

		/// @brief 各要素を 1 画素として `R8G8_Unorm` 形式のテクスチャを作成します。
		/// @param image 1 画素ごとに下位から R、G の順に各 8 ビット格納したデータ
		/// @param desc ミップマップなどの設定
		/// @return 作成したテクスチャ。入力が空の場合や GPU リソースの作成に失敗した場合は空のテクスチャ
		/// @see ColorF::toR8G8_Unorm()
		[[nodiscard]]
		static Texture CreateR8G8_Unorm(const Grid<uint16>& image, TextureDesc desc = TextureDesc::Default2D);

		////////////////////////////////////////////////////////////////
		//
		//	CreateR16_Float
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した色で塗りつぶした `R16_Float` 形式のテクスチャを作成します。
		/// @param size 幅と高さ（各 1～16384 ピクセル）
		/// @param color R 成分を使う塗りつぶし色
		/// @param desc ミップマップなどの設定
		/// @return 作成したテクスチャ。GPU リソースの作成に失敗した場合は空のテクスチャ
		[[nodiscard]]
		static Texture CreateR16_Float(const Size& size, const ColorF& color, TextureDesc desc = TextureDesc::Default2D);

		/// @brief 各要素を 1 画素として `R16_Float` 形式のテクスチャを作成します。
		/// @param image 各画素の R 成分（半精度浮動小数点数）
		/// @param desc ミップマップなどの設定
		/// @return 作成したテクスチャ。入力が空の場合や GPU リソースの作成に失敗した場合は空のテクスチャ
		[[nodiscard]]
		static Texture CreateR16_Float(const Grid<HalfFloat>& image, TextureDesc desc = TextureDesc::Default2D);

		////////////////////////////////////////////////////////////////
		//
		//	CreateR8G8B8A8_Unorm
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した色で塗りつぶした `R8G8B8A8_Unorm` 形式のテクスチャを作成します。
		/// @param size 幅と高さ（各 1～16384 ピクセル）
		/// @param color RGBA 成分を使う塗りつぶし色
		/// @param desc ミップマップなどの設定。`sRGB` の値にかかわらず画素形式は固定です。
		/// @return 作成したテクスチャ。GPU リソースの作成に失敗した場合は空のテクスチャ
		[[nodiscard]]
		static Texture CreateR8G8B8A8_Unorm(const Size& size, const ColorF& color, TextureDesc desc = TextureDesc::Default2D);
		
		/// @brief 各要素を 1 画素として `R8G8B8A8_Unorm` 形式のテクスチャを作成します。
		/// @param image 各画素の色（RGBA 各 8 ビット）
		/// @param desc ミップマップなどの設定。`sRGB` の値にかかわらず画素形式は固定です。
		/// @return 作成したテクスチャ。入力が空の場合や GPU リソースの作成に失敗した場合は空のテクスチャ
		[[nodiscard]]
		static Texture CreateR8G8B8A8_Unorm(const Grid<Color>& image, TextureDesc desc = TextureDesc::Default2D);

		////////////////////////////////////////////////////////////////
		//
		//	CreateR8G8B8A8_Unorm_SRGB
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した色で塗りつぶした `R8G8B8A8_Unorm_SRGB` 形式のテクスチャを作成します。
		/// @param size 幅と高さ（各 1～16384 ピクセル）
		/// @param color 塗りつぶし色。RGB は sRGB 値を指定してください。リニアからの変換は行いません。
		/// @param desc ミップマップなどの設定。`sRGB` の値にかかわらず画素形式は固定です。
		/// @return 作成したテクスチャ。GPU リソースの作成に失敗した場合は空のテクスチャ
		[[nodiscard]]
		static Texture CreateR8G8B8A8_Unorm_SRGB(const Size& size, const ColorF& color, TextureDesc desc = TextureDesc::MipmapSRGB);

		/// @brief 各要素を 1 画素として `R8G8B8A8_Unorm_SRGB` 形式のテクスチャを作成します。
		/// @param image 各画素の色（RGBA 各 8 ビット）。RGB は sRGB 値を使います。
		/// @param desc ミップマップなどの設定。`sRGB` の値にかかわらず画素形式は固定です。
		/// @return 作成したテクスチャ。入力が空の場合や GPU リソースの作成に失敗した場合は空のテクスチャ
		[[nodiscard]]
		static Texture CreateR8G8B8A8_Unorm_SRGB(const Grid<Color>& image, TextureDesc desc = TextureDesc::MipmapSRGB);

		////////////////////////////////////////////////////////////////
		//
		//	CreateR16G16_Unorm
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した色で塗りつぶした `R16G16_Unorm` 形式のテクスチャを作成します。
		/// @param size 幅と高さ（各 1～16384 ピクセル）
		/// @param color RG 成分を使う塗りつぶし色
		/// @param desc ミップマップなどの設定
		/// @return 作成したテクスチャ。GPU リソースの作成に失敗した場合は空のテクスチャ
		[[nodiscard]]
		static Texture CreateR16G16_Unorm(const Size& size, const ColorF& color, TextureDesc desc = TextureDesc::Default2D);
		
		/// @brief 各要素を 1 画素として `R16G16_Unorm` 形式のテクスチャを作成します。
		/// @param image 1 画素ごとに下位から R、G の順に各 16 ビット格納したデータ
		/// @param desc ミップマップなどの設定
		/// @return 作成したテクスチャ。入力が空の場合や GPU リソースの作成に失敗した場合は空のテクスチャ
		/// @see ColorF::toR16G16_Unorm()
		[[nodiscard]]
		static Texture CreateR16G16_Unorm(const Grid<uint32>& image, TextureDesc desc = TextureDesc::Default2D);

		////////////////////////////////////////////////////////////////
		//
		//	CreateR16G16_Float
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した色で塗りつぶした `R16G16_Float` 形式のテクスチャを作成します。
		/// @param size 幅と高さ（各 1～16384 ピクセル）
		/// @param color RG 成分を使う塗りつぶし色
		/// @param desc ミップマップなどの設定
		/// @return 作成したテクスチャ。GPU リソースの作成に失敗した場合は空のテクスチャ
		[[nodiscard]]
		static Texture CreateR16G16_Float(const Size& size, const ColorF& color, TextureDesc desc = TextureDesc::Default2D);
		
		/// @brief 各要素を 1 画素として `R16G16_Float` 形式のテクスチャを作成します。
		/// @param image 1 画素ごとに下位から R、G の順に半精度浮動小数点数を 2 個格納したデータ
		/// @param desc ミップマップなどの設定
		/// @return 作成したテクスチャ。入力が空の場合や GPU リソースの作成に失敗した場合は空のテクスチャ
		/// @see ColorF::toR16G16_Float()
		[[nodiscard]]
		static Texture CreateR16G16_Float(const Grid<uint32>& image, TextureDesc desc = TextureDesc::Default2D);

		////////////////////////////////////////////////////////////////
		//
		//	CreateR32_Float
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した色で塗りつぶした `R32_Float` 形式のテクスチャを作成します。
		/// @param size 幅と高さ（各 1～16384 ピクセル）
		/// @param color R 成分を使う塗りつぶし色
		/// @param desc ミップマップなどの設定
		/// @return 作成したテクスチャ。GPU リソースの作成に失敗した場合は空のテクスチャ
		[[nodiscard]]
		static Texture CreateR32_Float(const Size& size, const ColorF& color, TextureDesc desc = TextureDesc::Default2D);
		
		/// @brief 各要素を 1 画素として `R32_Float` 形式のテクスチャを作成します。
		/// @param image 各画素の R 成分（単精度浮動小数点数）
		/// @param desc ミップマップなどの設定
		/// @return 作成したテクスチャ。入力が空の場合や GPU リソースの作成に失敗した場合は空のテクスチャ
		[[nodiscard]]
		static Texture CreateR32_Float(const Grid<float>& image, TextureDesc desc = TextureDesc::Default2D);

		////////////////////////////////////////////////////////////////
		//
		//	CreateR10G10B10A2_Unorm
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した色で塗りつぶした `R10G10B10A2_Unorm` 形式のテクスチャを作成します。
		/// @param size 幅と高さ（各 1～16384 ピクセル）
		/// @param color RGBA 成分を使う塗りつぶし色
		/// @param desc ミップマップなどの設定
		/// @return 作成したテクスチャ。GPU リソースの作成に失敗した場合は空のテクスチャ
		[[nodiscard]]
		static Texture CreateR10G10B10A2_Unorm(const Size& size, const ColorF& color, TextureDesc desc = TextureDesc::Default2D);
		
		/// @brief 各要素を 1 画素として `R10G10B10A2_Unorm` 形式のテクスチャを作成します。
		/// @param image 1 画素ごとに下位から R、G、B、A の順に 10、10、10、2 ビット格納したデータ
		/// @param desc ミップマップなどの設定
		/// @return 作成したテクスチャ。入力が空の場合や GPU リソースの作成に失敗した場合は空のテクスチャ
		/// @see ColorF::toR10G10B10A2_Unorm()
		[[nodiscard]]
		static Texture CreateR10G10B10A2_Unorm(const Grid<uint32>& image, TextureDesc desc = TextureDesc::Default2D);

		////////////////////////////////////////////////////////////////
		//
		//	CreateR11G11B10_UFloat
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した色で塗りつぶした `R11G11B10_UFloat` 形式のテクスチャを作成します。
		/// @param size 幅と高さ（各 1～16384 ピクセル）
		/// @param color RGB 成分を使う塗りつぶし色
		/// @param desc ミップマップなどの設定
		/// @return 作成したテクスチャ。GPU リソースの作成に失敗した場合は空のテクスチャ
		[[nodiscard]]
		static Texture CreateR11G11B10_UFloat(const Size& size, const ColorF& color, TextureDesc desc = TextureDesc::Default2D);

		/// @brief 各要素を 1 画素として `R11G11B10_UFloat` 形式のテクスチャを作成します。
		/// @param image 1 画素ごとに下位から R、G、B の順に符号なし浮動小数点数を 11、11、10 ビット格納したデータ
		/// @param desc ミップマップなどの設定
		/// @return 作成したテクスチャ。入力が空の場合や GPU リソースの作成に失敗した場合は空のテクスチャ
		/// @see ColorF::toR11G11B10_UFloat()
		[[nodiscard]]
		static Texture CreateR11G11B10_UFloat(const Grid<uint32>& image, TextureDesc desc = TextureDesc::Default2D);

		////////////////////////////////////////////////////////////////
		//
		//	CreateR16G16B16A16_Float
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した色で塗りつぶした `R16G16B16A16_Float` 形式のテクスチャを作成します。
		/// @param size 幅と高さ（各 1～16384 ピクセル）
		/// @param color RGBA 成分を使う塗りつぶし色
		/// @param desc ミップマップなどの設定
		/// @return 作成したテクスチャ。GPU リソースの作成に失敗した場合は空のテクスチャ
		[[nodiscard]]
		static Texture CreateR16G16B16A16_Float(const Size& size, const ColorF& color, TextureDesc desc = TextureDesc::Default2D);

		/// @brief 各要素を 1 画素として `R16G16B16A16_Float` 形式のテクスチャを作成します。
		/// @param image 1 画素ごとに下位から R、G、B、A の順に半精度浮動小数点数を 4 個格納したデータ
		/// @param desc ミップマップなどの設定
		/// @return 作成したテクスチャ。入力が空の場合や GPU リソースの作成に失敗した場合は空のテクスチャ
		/// @see ColorF::toR16G16B16A16_Float()
		[[nodiscard]]
		static Texture CreateR16G16B16A16_Float(const Grid<uint64>& image, TextureDesc desc = TextureDesc::Default2D);

		////////////////////////////////////////////////////////////////
		//
		//	CreateR32G32_Float
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した色で塗りつぶした `R32G32_Float` 形式のテクスチャを作成します。
		/// @param size 幅と高さ（各 1～16384 ピクセル）
		/// @param color RG 成分を使う塗りつぶし色
		/// @param desc ミップマップなどの設定
		/// @return 作成したテクスチャ。GPU リソースの作成に失敗した場合は空のテクスチャ
		[[nodiscard]]
		static Texture CreateR32G32_Float(const Size& size, const ColorF& color, TextureDesc desc = TextureDesc::Default2D);

		/// @brief 各要素を 1 画素として `R32G32_Float` 形式のテクスチャを作成します。
		/// @param image 画素ごとのベクトル。`x`、`y` をそれぞれ R、G 成分に使います。
		/// @param desc ミップマップなどの設定
		/// @return 作成したテクスチャ。入力が空の場合や GPU リソースの作成に失敗した場合は空のテクスチャ
		[[nodiscard]]
		static Texture CreateR32G32_Float(const Grid<Float2>& image, TextureDesc desc = TextureDesc::Default2D);

		////////////////////////////////////////////////////////////////
		//
		//	CreateR32G32B32A32_Float
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した色で塗りつぶした `R32G32B32A32_Float` 形式のテクスチャを作成します。
		/// @param size 幅と高さ（各 1～16384 ピクセル）
		/// @param color RGBA 成分を使う塗りつぶし色
		/// @param desc ミップマップなどの設定
		/// @return 作成したテクスチャ。GPU リソースの作成に失敗した場合は空のテクスチャ
		[[nodiscard]]
		static Texture CreateR32G32B32A32_Float(const Size& size, const ColorF& color, TextureDesc desc = TextureDesc::Default2D);
		
		/// @brief 各要素を 1 画素として `R32G32B32A32_Float` 形式のテクスチャを作成します。
		/// @param image 画素ごとのベクトル。`x`、`y`、`z`、`w` をそれぞれ R、G、B、A 成分に使います。
		/// @param desc ミップマップなどの設定
		/// @return 作成したテクスチャ。入力が空の場合や GPU リソースの作成に失敗した場合は空のテクスチャ
		[[nodiscard]]
		static Texture CreateR32G32B32A32_Float(const Grid<Float4>& image, TextureDesc desc = TextureDesc::Default2D);

	protected:

		struct Dynamic {};

		struct Render {};

		[[nodiscard]]
		Texture(Render, const Size& size, std::span<const Byte> data, const TextureFormat& format, TextureDesc desc);

		[[nodiscard]]
		Texture(Render, const Size& size, const ColorF& color, const TextureFormat& format, TextureDesc desc);

		struct MSRender {};

		[[nodiscard]]
		Texture(MSRender, const Size& size, const ColorF& color, const TextureFormat& format, TextureDesc desc, uint32 sampleCount);

		[[nodiscard]]
		Texture(const Size& size, std::span<const Byte> data, const TextureFormat& format, TextureDesc desc);

		[[nodiscard]]
		Texture(Dynamic, const Size& size, std::span<const Byte> data, const TextureFormat& format, TextureDesc desc);

		[[nodiscard]]
		Texture(Dynamic, const Size& size, const ColorF& color, const TextureFormat& format, TextureDesc desc);
	};
}

# include "detail/Texture.ipp"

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
# include "Image.hpp"
# include "Grid.hpp"
# include "HalfFloat.hpp"
# include "TextureDesc.hpp"
# include "TextureFormat.hpp"
# include "AssetHandle.hpp"
# include "2DShapesFwd.hpp"

# if SIV3D_PLATFORM(WINDOWS)

	struct ID3D11Texture2D;

# endif

namespace s3d
{
	struct TextureRegion;
	struct TexturedQuad;
	struct TexturedRoundRect;
	struct BCnData;

	////////////////////////////////////////////////////////////////
	//
	//	Texture
	//
	////////////////////////////////////////////////////////////////

	/// @brief テクスチャ
	/// @remark 同じ画像を繰り返し描く場合は、テクスチャを再利用すると、毎回の画像の読み込みや GPU への転送を省けます。
	/// 同じサイズ・形式の画像で頻繁に内容を更新する場合は DynamicTexture が適しています。
	/// @remark 同じ画像を隙間なく敷き詰める場合は、ScopedRenderStates2D で SamplerState::RepeatLinear などを設定し、
	/// repeated() で繰り返し回数、または mapped() で描画サイズを指定すると、1 つの長方形として描けます。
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

		/// @brief 画像からテクスチャを作成します。
		/// @param image 画像
		/// @param desc テクスチャの設定
		[[nodiscard]]
		explicit Texture(const Image& image, TextureDesc desc = TextureDesc::Default2D);

		/// @brief 画像とミップマップからテクスチャを作成します。
		/// @param image レベル 0 の画像。空の場合は空のテクスチャになります。
		/// @param mipmaps レベル 1 から順に並べた画像。各辺は前段の半分（端数切り捨て、最小 1）で、途中の段まで指定できます。
		/// @param desc テクスチャの設定。ミップマップが無効の場合は基本画像だけを使います。
		/// @remark ミップマップが有効なとき、規定のサイズに合わない画像や 1×1 より後の画像があれば、警告を 1 回出し、その直前の段までを使います。
		[[nodiscard]]
		Texture(const Image& image, const Array<Image>& mipmaps, TextureDesc desc = TextureDesc::Default2D);

		/// @brief 画像ファイルを読み込んでテクスチャを作成します。
		/// @param path 画像ファイルのパス
		/// @param desc テクスチャの設定
		[[nodiscard]]
		explicit Texture(FilePathView path, TextureDesc desc = TextureDesc::Default2D);

		/// @brief Reader から画像ファイルを読み込んでテクスチャを作成します。
		/// @param reader Reader オブジェクト
		/// @param desc テクスチャの設定
		[[nodiscard]]
		explicit Texture(std::unique_ptr<IReader> reader, TextureDesc desc = TextureDesc::Default2D);

		template <ReaderObject Reader>
		[[nodiscard]]
		explicit Texture(Reader&& reader, TextureDesc desc = TextureDesc::Default2D);

		/// @brief 一方の画像ファイルから RGB チャンネルを、もう一方の画像ファイルからアルファチャンネルを読み込んでテクスチャを作成します。
		/// @param rgb RGB チャンネルの画像ファイルのパス
		/// @param alpha アルファチャンネルの画像ファイルのパス（R 成分がアルファチャンネルとして使用されます）
		/// @param desc テクスチャの設定
		[[nodiscard]]
		Texture(FilePathView rgb, FilePathView alpha, TextureDesc desc = TextureDesc::Default2D);

		/// @brief 指定した色を RGB チャンネルに、指定した画像ファイルの内容をアルファチャンネルに使用してテクスチャを作成します。
		/// @param rgb RGB チャンネルの色
		/// @param alpha アルファチャンネルの画像ファイルのパス（R 成分がアルファチャンネルとして使用されます）
		/// @param desc テクスチャの設定
		[[nodiscard]]
		Texture(const Color& rgb, FilePathView alpha, TextureDesc desc = TextureDesc::Default2D);

		/// @brief 絵文字からテクスチャを作成します。
		/// @param emoji 絵文字
		/// @remark テクスチャのサイズは `Emoji::ImageSize` です。
		/// @param desc テクスチャの設定
		[[nodiscard]]
		explicit Texture(const Emoji& emoji, TextureDesc desc = TextureDesc::Default2D);

		/// @brief 絵文字からテクスチャを作成します。
		/// @param emoji 絵文字
		/// @param size テクスチャのサイズ
		/// @param desc テクスチャの設定
		[[nodiscard]]
		explicit Texture(const Emoji& emoji, int32 size, TextureDesc desc = TextureDesc::Default2D);

		/// @brief アイコンからテクスチャを作成します。
		/// @param icon アイコン
		/// @param size アイコンのサイズ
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

		[[nodiscard]]
		explicit Texture(const Grid<uint8>& image, TextureDesc desc = TextureDesc::Default2D);

		[[nodiscard]]
		explicit Texture(const Grid<HalfFloat>& image, TextureDesc desc = TextureDesc::Default2D);

		[[nodiscard]]
		explicit Texture(const Grid<Color>& image, TextureDesc desc = TextureDesc::Default2D);

		[[nodiscard]]
		explicit Texture(const Grid<float>& image, TextureDesc desc = TextureDesc::Default2D);

		[[nodiscard]]
		explicit Texture(const Grid<Float2>& image, TextureDesc desc = TextureDesc::Default2D);

		[[nodiscard]]
		explicit Texture(const Grid<Float4>& image, TextureDesc desc = TextureDesc::Default2D);

		/// @brief BCn 圧縮データからテクスチャを作成します。
		/// @param bcnData レベル 0 から順に並べた BCn 圧縮データ。基底の幅・高さは各 4～16384 の 4 の倍数で、ミップは途中の段まで指定できます。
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
		/// @return  テクスチャの幅（ピクセル）
		[[nodiscard]]
		int32 width() const;

		/// @brief テクスチャの高さ（ピクセル）を返します。
		/// @return  テクスチャの高さ（ピクセル）
		[[nodiscard]]
		int32 height() const;

		////////////////////////////////////////////////////////////////
		//
		//	size
		//
		////////////////////////////////////////////////////////////////

		/// @brief テクスチャの幅と高さ（ピクセル）を返します。
		/// @return  テクスチャの幅と高さ（ピクセル）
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
		/// @return テクスチャの設定
		[[nodiscard]]
		TextureDesc getDesc() const;

		////////////////////////////////////////////////////////////////
		//
		//	getDesc
		//
		////////////////////////////////////////////////////////////////

		/// @brief テクスチャがミップマップを持つかを返します。
		/// @return テクスチャがミップマップを持つ場合 true, それ以外の場合は false
		[[nodiscard]]
		bool hasMipmaps() const;

		////////////////////////////////////////////////////////////////
		//
		//	isSRGB
		//
		////////////////////////////////////////////////////////////////

		/// @brief シェーダでのサンプリング時に sRGB → Linear への変換が行われるかを返します。
		/// @return シェーダでのサンプリング時に sRGB → Linear への変換が行われる場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isSRGB() const;

		////////////////////////////////////////////////////////////////
		//
		//	isSDF
		//
		////////////////////////////////////////////////////////////////

		/// @brief テクスチャが SDF (Signed Distance Field) であるかを返します。
		/// @return テクスチャが SDF (Signed Distance Field) である場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isSDF() const;

		////////////////////////////////////////////////////////////////
		//
		//	mipLevels
		//
		////////////////////////////////////////////////////////////////

		/// @brief テクスチャのミップマップレベル数を返します。
		/// @return テクスチャのミップマップレベル数。ミップマップを持たない場合は 1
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
		/// @return テクスチャが深度バッファを持つ場合 true, それ以外の場合は false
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
		/// @param anchor アンカーの種類
		/// @param x アンカーの X 座標
		/// @param y アンカーの Y 座標
		/// @param diffuse 描画時に乗算する色
		/// @return テクスチャが描画された領域
		RectF draw(Anchor anchor, double x, double y, const ColorF& diffuse = Palette::White) const;

		/// @brief 指定したアンカーを基準にテクスチャを描画します。
		/// @param anchor アンカーの種類
		/// @param pos アンカーの座標
		/// @param diffuse 描画時に乗算する色
		/// @return テクスチャが描画された領域
		RectF draw(Anchor anchor, const Vec2& pos, const ColorF& diffuse = Palette::White) const;

		/// @brief 指定したアンカーを基準にテクスチャを描画します。
		/// @param anchor アンカーの種類
		/// @param x アンカーの X 座標
		/// @param y アンカーの Y 座標
		/// @param topLeftColor 描画時に左上の頂点に乗算する色
		/// @param topRightColor 描画時に右上の頂点に乗算する色
		/// @param bottomRightColor 描画時に右下の頂点に乗算する色
		/// @param bottomLeftColor 描画時に左下の頂点に乗算する色
		/// @return テクスチャが描画された領域
		RectF draw(Anchor anchor, double x, double y, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const;

		/// @brief 指定したアンカーを基準にテクスチャを描画します。
		/// @param anchor アンカーの種類
		/// @param pos アンカーの座標
		/// @param topLeftColor 描画時に左上の頂点に乗算する色
		/// @param topRightColor 描画時に右上の頂点に乗算する色
		/// @param bottomRightColor 描画時に右下の頂点に乗算する色
		/// @param bottomLeftColor 描画時に左下の頂点に乗算する色
		/// @return テクスチャが描画された領域
		RectF draw(Anchor anchor, const Vec2& pos, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const;

		/// @brief 指定したアンカーを基準にテクスチャを描画します。
		/// @param anchor アンカーの種類
		/// @param x アンカーの X 座標
		/// @param y アンカーの Y 座標
		/// @param topColor 描画時に上側の頂点に乗算する色
		/// @param bottomColor 描画時に下側の頂点に乗算する色
		/// @return テクスチャが描画された領域
		RectF draw(Anchor anchor, double x, double y, Arg::top_<ColorF> topColor, Arg::bottom_<ColorF> bottomColor) const;

		/// @brief 指定したアンカーを基準にテクスチャを描画します。
		/// @param anchor アンカーの種類
		/// @param pos アンカーの座標
		/// @param topColor 描画時に上側の頂点に乗算する色
		/// @param bottomColor 描画時に下側の頂点に乗算する色
		/// @return テクスチャが描画された領域
		RectF draw(Anchor anchor, const Vec2& pos, Arg::top_<ColorF> topColor, Arg::bottom_<ColorF> bottomColor) const;

		/// @brief 指定したアンカーを基準にテクスチャを描画します。
		/// @param anchor アンカーの種類
		/// @param x アンカーの X 座標
		/// @param y アンカーの Y 座標
		/// @param leftColor 描画時に左側の頂点に乗算する色
		/// @param rightColor 描画時に右側の頂点に乗算する色
		/// @return テクスチャが描画された領域
		RectF draw(Anchor anchor, double x, double y, Arg::left_<ColorF> leftColor, Arg::right_<ColorF> rightColor) const;

		/// @brief 指定したアンカーを基準にテクスチャを描画します。
		/// @param anchor アンカーの種類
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

		/// @brief 部分テクスチャを作成します。
		/// @param x 範囲の左上の X 座標
		/// @param y 範囲の左上の Y 座標
		/// @param size 範囲の幅と高さ（ピクセル）
		/// @return 部分テクスチャ
		[[nodiscard]]
		TextureRegion operator ()(double x, double y, double size) const;

		/// @brief 部分テクスチャを作成します。
		/// @param x 範囲の左上の X 座標
		/// @param y 範囲の左上の Y 座標
		/// @param w 範囲の幅（ピクセル）
		/// @param h 範囲の高さ（ピクセル）
		/// @return 部分テクスチャ
		[[nodiscard]]
		TextureRegion operator ()(double x, double y, double w, double h) const;

		/// @brief 部分テクスチャを作成します。
		/// @param xy 範囲の左上の座標
		/// @param w 範囲の幅（ピクセル）
		/// @param h 範囲の高さ（ピクセル）
		/// @return 部分テクスチャ
		[[nodiscard]]
		TextureRegion operator ()(const Vec2& xy, double w, double h) const;

		/// @brief 部分テクスチャを作成します。
		/// @param x 範囲の左上の X 座標
		/// @param y 範囲の左上の Y 座標
		/// @param size 範囲の幅と高さ（ピクセル）
		/// @return 部分テクスチャ
		[[nodiscard]]
		TextureRegion operator ()(double x, double y, const SizeF& size) const;

		/// @brief 部分テクスチャを作成します。
		/// @param xy 範囲の左上の座標
		/// @param size 範囲の幅と高さ（ピクセル）
		/// @return 部分テクスチャ
		[[nodiscard]]
		TextureRegion operator ()(const Vec2& xy, double size) const;

		/// @brief 部分テクスチャを作成します。
		/// @param xy 範囲の左上の座標
		/// @param size 範囲の幅と高さ（ピクセル）
		/// @return 部分テクスチャ
		[[nodiscard]]
		TextureRegion operator ()(const Vec2& xy, const SizeF& size) const;

		/// @brief 部分テクスチャを作成します。
		/// @param rect 範囲
		/// @return 部分テクスチャ
		[[nodiscard]]
		TextureRegion operator ()(const RectF& rect) const;

		////////////////////////////////////////////////////////////////
		//
		//	uv
		//
		////////////////////////////////////////////////////////////////

		/// @brief 部分テクスチャを作成します。
		/// @param u 範囲の左上の U 座標
		/// @param v 範囲の左上の V 座標
		/// @param w 範囲の幅（UV 座標）
		/// @param h 範囲の高さ（UV 座標）
		/// @return 部分テクスチャ
		[[nodiscard]]
		TextureRegion uv(double u, double v, double w, double h) const;

		/// @brief 部分テクスチャを作成します。
		/// @param u 範囲の左上の U 座標
		/// @param v 範囲の左上の V 座標
		/// @param uvSize 範囲の幅と高さ（UV 座標）
		/// @return 部分テクスチャ
		[[nodiscard]]
		TextureRegion uv(double u, double v, double uvSize) const;

		/// @brief 部分テクスチャを作成します。
		/// @param rect 範囲（UV 座標）
		/// @return 部分テクスチャ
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
		/// @param doMirror 左右反転する場合 true, それ以外の場合は false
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
		/// @param doFlip 上下反転する場合 true, それ以外の場合は false
		/// @return 上下反転またはそのままの部分テクスチャ
		[[nodiscard]]
		TextureRegion flipped(bool doFlip) const;

		////////////////////////////////////////////////////////////////
		//
		//	scaled
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		TextureRegion scaled(double s) const;

		[[nodiscard]]
		TextureRegion scaled(double xs, double ys) const;

		[[nodiscard]]
		TextureRegion scaled(SizeF s) const;

		////////////////////////////////////////////////////////////////
		//
		//	resized
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		TextureRegion resized(double size) const;

		[[nodiscard]]
		TextureRegion resized(double width, double height) const;

		[[nodiscard]]
		TextureRegion resized(SizeF size) const;

		////////////////////////////////////////////////////////////////
		//
		//	repeated
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		TextureRegion repeated(double repeat) const;

		[[nodiscard]]
		TextureRegion repeated(double xRepeat, double yRepeat) const;

		[[nodiscard]]
		TextureRegion repeated(SizeF repeat) const;

		////////////////////////////////////////////////////////////////
		//
		//	mapped
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		TextureRegion mapped(double size) const;

		[[nodiscard]]
		TextureRegion mapped(double width, double height) const;

		[[nodiscard]]
		TextureRegion mapped(SizeF size) const;

		////////////////////////////////////////////////////////////////
		//
		//	fitted
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		TextureRegion fitted(double size, AllowUpscaling allowUpscaling = AllowUpscaling::Yes) const;

		[[nodiscard]]
		TextureRegion fitted(double width, double height, AllowUpscaling allowUpscaling = AllowUpscaling::Yes) const;

		[[nodiscard]]
		TextureRegion fitted(const SizeF& size, AllowUpscaling allowUpscaling = AllowUpscaling::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	rotated
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		TexturedQuad rotated(double angle) const;

		////////////////////////////////////////////////////////////////
		//
		//	rotatedAt
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		TexturedQuad rotatedAt(double x, double y, double angle) const;

		[[nodiscard]]
		TexturedQuad rotatedAt(const Vec2& pos, double angle) const;

		////////////////////////////////////////////////////////////////
		//
		//	rounded
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		TexturedRoundRect rounded(double r) const;

		[[nodiscard]]
		TexturedRoundRect rounded(double x, double y, double w, double h, double r) const;

		////////////////////////////////////////////////////////////////
		//
		//	getD3D11Texture2D
		//
		////////////////////////////////////////////////////////////////

	# if SIV3D_PLATFORM(WINDOWS)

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

		[[nodiscard]]
		static Texture CreateR8_Unorm(const Size& size, const ColorF& color, TextureDesc desc = TextureDesc::Default2D);

		[[nodiscard]]
		static Texture CreateR8_Unorm(const Grid<uint8>& image, TextureDesc desc = TextureDesc::Default2D);

		////////////////////////////////////////////////////////////////
		//
		//	CreateR8G8_Unorm
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		static Texture CreateR8G8_Unorm(const Size& size, const ColorF& color, TextureDesc desc = TextureDesc::Default2D);

		[[nodiscard]]
		static Texture CreateR8G8_Unorm(const Grid<uint16>& image, TextureDesc desc = TextureDesc::Default2D);

		////////////////////////////////////////////////////////////////
		//
		//	CreateR16_Float
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		static Texture CreateR16_Float(const Size& size, const ColorF& color, TextureDesc desc = TextureDesc::Default2D);

		[[nodiscard]]
		static Texture CreateR16_Float(const Grid<HalfFloat>& image, TextureDesc desc = TextureDesc::Default2D);

		////////////////////////////////////////////////////////////////
		//
		//	CreateR8G8B8A8_Unorm
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		static Texture CreateR8G8B8A8_Unorm(const Size& size, const ColorF& color, TextureDesc desc = TextureDesc::Default2D);
		
		[[nodiscard]]
		static Texture CreateR8G8B8A8_Unorm(const Grid<Color>& image, TextureDesc desc = TextureDesc::Default2D);

		////////////////////////////////////////////////////////////////
		//
		//	CreateR8G8B8A8_Unorm_SRGB
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		static Texture CreateR8G8B8A8_Unorm_SRGB(const Size& size, const ColorF& color, TextureDesc desc = TextureDesc::Default2D);

		[[nodiscard]]
		static Texture CreateR8G8B8A8_Unorm_SRGB(const Grid<Color>& image, TextureDesc desc = TextureDesc::Default2D);

		////////////////////////////////////////////////////////////////
		//
		//	CreateR16G16_Unorm
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		static Texture CreateR16G16_Unorm(const Size& size, const ColorF& color, TextureDesc desc = TextureDesc::Default2D);
		
		[[nodiscard]]
		static Texture CreateR16G16_Unorm(const Grid<uint32>& image, TextureDesc desc = TextureDesc::Default2D);

		////////////////////////////////////////////////////////////////
		//
		//	CreateR16G16_Float
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		static Texture CreateR16G16_Float(const Size& size, const ColorF& color, TextureDesc desc = TextureDesc::Default2D);
		
		[[nodiscard]]
		static Texture CreateR16G16_Float(const Grid<uint32>& image, TextureDesc desc = TextureDesc::Default2D);

		////////////////////////////////////////////////////////////////
		//
		//	CreateR32_Float
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		static Texture CreateR32_Float(const Size& size, const ColorF& color, TextureDesc desc = TextureDesc::Default2D);
		
		[[nodiscard]]
		static Texture CreateR32_Float(const Grid<float>& image, TextureDesc desc = TextureDesc::Default2D);

		////////////////////////////////////////////////////////////////
		//
		//	CreateR10G10B10A2_Unorm
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		static Texture CreateR10G10B10A2_Unorm(const Size& size, const ColorF& color, TextureDesc desc = TextureDesc::Default2D);
		
		[[nodiscard]]
		static Texture CreateR10G10B10A2_Unorm(const Grid<uint32>& image, TextureDesc desc = TextureDesc::Default2D);

		////////////////////////////////////////////////////////////////
		//
		//	CreateR11G11B10_UFloat
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		static Texture CreateR11G11B10_UFloat(const Size& size, const ColorF& color, TextureDesc desc = TextureDesc::Default2D);

		[[nodiscard]]
		static Texture CreateR11G11B10_UFloat(const Grid<uint32>& image, TextureDesc desc = TextureDesc::Default2D);

		////////////////////////////////////////////////////////////////
		//
		//	CreateR16G16B16A16_Float
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		static Texture CreateR16G16B16A16_Float(const Size& size, const ColorF& color, TextureDesc desc = TextureDesc::Default2D);

		[[nodiscard]]
		static Texture CreateR16G16B16A16_Float(const Grid<uint64>& image, TextureDesc desc = TextureDesc::Default2D);

		////////////////////////////////////////////////////////////////
		//
		//	CreateR32G32_Float
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		static Texture CreateR32G32_Float(const Size& size, const ColorF& color, TextureDesc desc = TextureDesc::Default2D);

		[[nodiscard]]
		static Texture CreateR32G32_Float(const Grid<Float2>& image, TextureDesc desc = TextureDesc::Default2D);

		////////////////////////////////////////////////////////////////
		//
		//	CreateR32G32B32A32_Float
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		static Texture CreateR32G32B32A32_Float(const Size& size, const ColorF& color, TextureDesc desc = TextureDesc::Default2D);
		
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

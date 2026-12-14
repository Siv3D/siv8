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
# include "Texture.hpp"
# include "FloatRect.hpp"

namespace s3d
{
	/// @brief 部分テクスチャ（テクスチャ内の長方形領域と、その描画サイズの情報）
	/// @remark 透明な余白が広い画像は、Texture::operator() で必要な部分だけを指定すると描画面積を減らせます。
	/// 元のテクスチャを共有するため、切り出した画像の作成や転送は不要です。
	struct TextureRegion
	{
		/// @brief 基本テクスチャ
		Texture texture;

		/// @brief 領域の UV 座標
		FloatRect uvRect{ 0.0f, 0.0f, 0.0f, 0.0f };

		/// @brief 描画サイズ（ピクセル）
		Float2 size{ 0.0f, 0.0f };

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デフォルトコンストラクタ。空の部分テクスチャを作成します。
		[[nodiscard]]
		TextureRegion() = default;

		[[nodiscard]]
		TextureRegion(const Texture& _texture);

		[[nodiscard]]
		TextureRegion(const Texture& _texture, double width, double height);

		[[nodiscard]]
		TextureRegion(const Texture& _texture, const SizeF& _size);

		[[nodiscard]]
		TextureRegion(const Texture& _texture, float l, float t, float r, float b, double width, double height);

		[[nodiscard]]
		TextureRegion(const Texture& _texture, float l, float t, float r, float b, const SizeF& _size);

		[[nodiscard]]
		TextureRegion(const Texture& _texture, const FloatRect& _uvRect, double width, double height);

		[[nodiscard]]
		TextureRegion(const Texture& _texture, const FloatRect& _uvRect, const SizeF& _size);

		////////////////////////////////////////////////////////////////
		//
		//	swap
		//
		////////////////////////////////////////////////////////////////

		/// @brief 別の TextureRegion と内容を交換します。
		/// @param other 別の TextureRegion
		void swap(TextureRegion& other) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	region
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		RectF region(double x, double y) const noexcept;

		[[nodiscard]]
		RectF region(Vec2 pos = Vec2{ 0, 0 }) const noexcept;

		[[nodiscard]]
		RectF regionAt(double x, double y) const noexcept;

		[[nodiscard]]
		RectF regionAt(Vec2 pos) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	stretched
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		TextureRegion stretched(double x, double y) const;

		[[nodiscard]]
		TextureRegion stretched(Vec2 _size) const;

		[[nodiscard]]
		TextureRegion stretched(double top, double right, double bottom, double left) const;

		////////////////////////////////////////////////////////////////
		//
		//	draw
		//
		////////////////////////////////////////////////////////////////

		/// @brief 位置 (0, 0) に部分テクスチャを描画します。
		/// @param diffuse 描画時に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(const ColorF& diffuse = Palette::White) const;

		/// @brief 位置 (0, 0) に部分テクスチャを描画します。
		/// @param topLeftColor 描画時に左上の頂点に乗算する色
		/// @param topRightColor 描画時に右上の頂点に乗算する色
		/// @param bottomRightColor 描画時に右下の頂点に乗算する色
		/// @param bottomLeftColor 描画時に左下の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const;

		/// @brief 位置 (0, 0) に部分テクスチャを描画します。
		/// @param topColor 描画時に上側の頂点に乗算する色
		/// @param bottomColor 描画時に下側の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(Arg::top_<ColorF> topColor, Arg::bottom_<ColorF> bottomColor) const;

		/// @brief 位置 (0, 0) に部分テクスチャを描画します。
		/// @param leftColor 描画時に左側の頂点に乗算する色
		/// @param rightColor 描画時に右側の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(Arg::left_<ColorF> leftColor, Arg::right_<ColorF> rightColor) const;

		/// @brief 指定した位置に部分テクスチャを描画します。
		/// @param x 部分テクスチャの左上を配置する X 座標
		/// @param y 部分テクスチャの左上を配置する Y 座標
		/// @param diffuse 描画時に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(double x, double y, const ColorF& diffuse = Palette::White) const;

		/// @brief 指定した位置に部分テクスチャを描画します。
		/// @param x 部分テクスチャの左上を配置する X 座標
		/// @param y 部分テクスチャの左上を配置する Y 座標
		/// @param topLeftColor 描画時に左上の頂点に乗算する色
		/// @param topRightColor 描画時に右上の頂点に乗算する色
		/// @param bottomRightColor 描画時に右下の頂点に乗算する色
		/// @param bottomLeftColor 描画時に左下の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(double x, double y, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const;

		/// @brief 指定した位置に部分テクスチャを描画します。
		/// @param x 部分テクスチャの左上を配置する X 座標
		/// @param y 部分テクスチャの左上を配置する Y 座標
		/// @param topColor 描画時に上側の頂点に乗算する色
		/// @param bottomColor 描画時に下側の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(double x, double y, Arg::top_<ColorF> topColor, Arg::bottom_<ColorF> bottomColor) const;

		/// @brief 指定した位置に部分テクスチャを描画します。
		/// @param x 部分テクスチャの左上を配置する X 座標
		/// @param y 部分テクスチャの左上を配置する Y 座標
		/// @param leftColor 描画時に左側の頂点に乗算する色
		/// @param rightColor 描画時に右側の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(double x, double y, Arg::left_<ColorF> leftColor, Arg::right_<ColorF> rightColor) const;

		/// @brief 指定した位置に部分テクスチャを描画します。
		/// @param pos 部分テクスチャの左上を配置する座標
		/// @param diffuse 描画時に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(const Vec2& pos, const ColorF& diffuse = Palette::White) const;

		/// @brief 指定した位置に部分テクスチャを描画します。
		/// @param pos 部分テクスチャの左上を配置する座標
		/// @param topLeftColor 描画時に左上の頂点に乗算する色
		/// @param topRightColor 描画時に右上の頂点に乗算する色
		/// @param bottomRightColor 描画時に右下の頂点に乗算する色
		/// @param bottomLeftColor 描画時に左下の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(const Vec2& pos, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const;

		/// @brief 指定した位置に部分テクスチャを描画します。
		/// @param pos 部分テクスチャの左上を配置する座標
		/// @param topColor 描画時に上側の頂点に乗算する色
		/// @param bottomColor 描画時に下側の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(const Vec2& pos, Arg::top_<ColorF> topColor, Arg::bottom_<ColorF> bottomColor) const;

		/// @brief 指定した位置に部分テクスチャを描画します。
		/// @param pos 部分テクスチャの左上を配置する座標
		/// @param leftColor 描画時に左側の頂点に乗算する色
		/// @param rightColor 描画時に右側の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(const Vec2& pos, Arg::left_<ColorF> leftColor, Arg::right_<ColorF> rightColor) const;

		/// @brief 指定したアンカーを基準に部分テクスチャを描画します。
		/// @param anchor アンカーの種類
		/// @param x アンカーの X 座標
		/// @param y アンカーの Y 座標
		/// @param diffuse 描画時に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(Anchor anchor, double x, double y, const ColorF& diffuse = Palette::White) const;

		/// @brief 指定したアンカーを基準に部分テクスチャを描画します。
		/// @param anchor アンカーの種類
		/// @param pos アンカーの座標
		/// @param diffuse 描画時に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(Anchor anchor, const Vec2& pos, const ColorF& diffuse = Palette::White) const;

		/// @brief 指定したアンカーを基準に部分テクスチャを描画します。
		/// @param anchor アンカーの種類
		/// @param x アンカーの X 座標
		/// @param y アンカーの Y 座標
		/// @param topLeftColor 描画時に左上の頂点に乗算する色
		/// @param topRightColor 描画時に右上の頂点に乗算する色
		/// @param bottomRightColor 描画時に右下の頂点に乗算する色
		/// @param bottomLeftColor 描画時に左下の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(Anchor anchor, double x, double y, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const;

		/// @brief 指定したアンカーを基準に部分テクスチャを描画します。
		/// @param anchor アンカーの種類
		/// @param pos アンカーの座標
		/// @param topLeftColor 描画時に左上の頂点に乗算する色
		/// @param topRightColor 描画時に右上の頂点に乗算する色
		/// @param bottomRightColor 描画時に右下の頂点に乗算する色
		/// @param bottomLeftColor 描画時に左下の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(Anchor anchor, const Vec2& pos, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const;

		/// @brief 指定したアンカーを基準に部分テクスチャを描画します。
		/// @param anchor アンカーの種類
		/// @param x アンカーの X 座標
		/// @param y アンカーの Y 座標
		/// @param topColor 描画時に上側の頂点に乗算する色
		/// @param bottomColor 描画時に下側の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(Anchor anchor, double x, double y, Arg::top_<ColorF> topColor, Arg::bottom_<ColorF> bottomColor) const;

		/// @brief 指定したアンカーを基準に部分テクスチャを描画します。
		/// @param anchor アンカーの種類
		/// @param pos アンカーの座標
		/// @param topColor 描画時に上側の頂点に乗算する色
		/// @param bottomColor 描画時に下側の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(Anchor anchor, const Vec2& pos, Arg::top_<ColorF> topColor, Arg::bottom_<ColorF> bottomColor) const;

		/// @brief 指定したアンカーを基準に部分テクスチャを描画します。
		/// @param anchor アンカーの種類
		/// @param x アンカーの X 座標
		/// @param y アンカーの Y 座標
		/// @param leftColor 描画時に左側の頂点に乗算する色
		/// @param rightColor 描画時に右側の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(Anchor anchor, double x, double y, Arg::left_<ColorF> leftColor, Arg::right_<ColorF> rightColor) const;

		/// @brief 指定したアンカーを基準に部分テクスチャを描画します。
		/// @param anchor アンカーの種類
		/// @param pos アンカーの座標
		/// @param leftColor 描画時に左側の頂点に乗算する色
		/// @param rightColor 描画時に右側の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(Anchor anchor, const Vec2& pos, Arg::left_<ColorF> leftColor, Arg::right_<ColorF> rightColor) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した位置を中心に部分テクスチャを描画します。
		/// @param x 部分テクスチャの中心を配置する X 座標
		/// @param y 部分テクスチャの中心を配置する Y 座標
		/// @param diffuse 描画時に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF drawAt(double x, double y, const ColorF& diffuse = Palette::White) const;

		/// @brief 指定した位置を中心に部分テクスチャを描画します。
		/// @param x 部分テクスチャの中心を配置する X 座標
		/// @param y 部分テクスチャの中心を配置する Y 座標
		/// @param topLeftColor 描画時に左上の頂点に乗算する色
		/// @param topRightColor 描画時に右上の頂点に乗算する色
		/// @param bottomRightColor 描画時に右下の頂点に乗算する色
		/// @param bottomLeftColor 描画時に左下の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF drawAt(double x, double y, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const;

		/// @brief 指定した位置を中心に部分テクスチャを描画します。
		/// @param x 部分テクスチャの中心を配置する X 座標
		/// @param y 部分テクスチャの中心を配置する Y 座標
		/// @param topColor 描画時に上側の頂点に乗算する色
		/// @param bottomColor 描画時に下側の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF drawAt(double x, double y, Arg::top_<ColorF> topColor, Arg::bottom_<ColorF> bottomColor) const;

		/// @brief 指定した位置を中心に部分テクスチャを描画します。
		/// @param x 部分テクスチャの中心を配置する X 座標
		/// @param y 部分テクスチャの中心を配置する Y 座標
		/// @param leftColor 描画時に左側の頂点に乗算する色
		/// @param rightColor 描画時に右側の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF drawAt(double x, double y, Arg::left_<ColorF> leftColor, Arg::right_<ColorF> rightColor) const;

		/// @brief 指定した位置を中心に部分テクスチャを描画します。
		/// @param pos 部分テクスチャの中心を配置する座標
		/// @param diffuse 描画時に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF drawAt(const Vec2& pos, const ColorF& diffuse = Palette::White) const;

		/// @brief 指定した位置を中心に部分テクスチャを描画します。
		/// @param pos 部分テクスチャの中心を配置する座標
		/// @param topLeftColor 描画時に左上の頂点に乗算する色
		/// @param topRightColor 描画時に右上の頂点に乗算する色
		/// @param bottomRightColor 描画時に右下の頂点に乗算する色
		/// @param bottomLeftColor 描画時に左下の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF drawAt(const Vec2& pos, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const;

		/// @brief 指定した位置を中心に部分テクスチャを描画します。
		/// @param pos 部分テクスチャの中心を配置する座標
		/// @param topColor 描画時に上側の頂点に乗算する色
		/// @param bottomColor 描画時に下側の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF drawAt(const Vec2& pos, Arg::top_<ColorF> topColor, Arg::bottom_<ColorF> bottomColor) const;

		/// @brief 指定した位置を中心に部分テクスチャを描画します。
		/// @param pos 部分テクスチャの中心を配置する座標
		/// @param leftColor 描画時に左側の頂点に乗算する色
		/// @param rightColor 描画時に右側の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF drawAt(const Vec2& pos, Arg::left_<ColorF> leftColor, Arg::right_<ColorF> rightColor) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawCover
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在の描画サイズの縦横比を保って矩形全体を覆うように拡大縮小し、中央を残して描画します。
		/// @param rect 描画先の矩形
		/// @param diffuse 描画時に乗算する色
		/// @return rect。描画しない場合は rect.pos を左上とする幅・高さ 0 の矩形
		/// @remark 縦横比は size の絶対値を基準とします。UV の反転と負の描画サイズによる反転を維持します。
		/// @see @ref texture_draw_cover "切り抜き、座標系、空の領域の扱い"
		RectF drawCover(const RectF& rect, const ColorF& diffuse = Palette::White) const;

		/// @brief 現在の描画サイズの縦横比を保って矩形全体を覆うように拡大縮小し、指定した基準位置を残して描画します。
		/// @param rect 描画先の矩形
		/// @param anchor 反転を適用した画像で残す基準位置。指定した側の画像端と rect の辺を揃えます。
		/// @param diffuse 描画時に乗算する色
		/// @return rect。描画しない場合は rect.pos を左上とする幅・高さ 0 の矩形
		/// @see drawCover(const RectF&, const ColorF&) const
		/// @see @ref texture_draw_cover "切り抜き、座標系、空の領域の扱い"
		RectF drawCover(const RectF& rect, Anchor anchor, const ColorF& diffuse = Palette::White) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawClipped
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した位置に部分テクスチャを描画し、指定矩形の外側を切り落とします。
		/// @remark 負の描画サイズは draw() と同じ向きで描画します。
		/// @param x 部分テクスチャの描画起点の X 座標
		/// @param y 部分テクスチャの描画起点の Y 座標
		/// @param clipRect 描画を残す矩形
		/// @param diffuse 描画時に乗算する色
		/// @return 変換前のクリップ後の領域
		/// @see @ref texture_draw_clipped "座標系と空の領域の扱い"
		RectF drawClipped(double x, double y, const RectF& clipRect, const ColorF& diffuse = Palette::White) const;

		/// @brief 指定した位置に部分テクスチャを描画し、指定矩形の外側を切り落とします。
		/// @param pos 部分テクスチャの描画起点の座標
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

		/// @brief 指定した位置を中心に部分テクスチャを描画し、指定矩形の外側を切り落とします。
		/// @param x 部分テクスチャの中心を配置する X 座標
		/// @param y 部分テクスチャの中心を配置する Y 座標
		/// @param clipRect 描画を残す矩形
		/// @param diffuse 描画時に乗算する色
		/// @return 変換前のクリップ後の領域
		/// @see @ref texture_draw_clipped "座標系と空の領域の扱い"
		RectF drawAtClipped(double x, double y, const RectF& clipRect, const ColorF& diffuse = Palette::White) const;

		/// @brief 指定した位置を中心に部分テクスチャを描画し、指定矩形の外側を切り落とします。
		/// @param pos 部分テクスチャの中心を配置する座標
		/// @param clipRect 描画を残す矩形
		/// @param diffuse 描画時に乗算する色
		/// @return 変換前のクリップ後の領域
		/// @see @ref texture_draw_clipped "座標系と空の領域の扱い"
		RectF drawAtClipped(const Vec2& pos, const RectF& clipRect, const ColorF& diffuse = Palette::White) const;

		////////////////////////////////////////////////////////////////
		//
		//	mirrored
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		TextureRegion mirrored() const;

		[[nodiscard]]
		TextureRegion mirrored(bool doMirror) const;

		////////////////////////////////////////////////////////////////
		//
		//	flipped
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		TextureRegion flipped() const;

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
		TextureRegion scaled(double sx, double sy) const;

		[[nodiscard]]
		TextureRegion scaled(SizeF s) const;

		////////////////////////////////////////////////////////////////
		//
		//	resized
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		TextureRegion resized(double _size) const;

		[[nodiscard]]
		TextureRegion resized(double width, double height) const;

		[[nodiscard]]
		TextureRegion resized(SizeF _size) const;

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
		//	operator ()
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		TextureRegion operator ()(double x, double y, double _size) const;

		[[nodiscard]]
		TextureRegion operator ()(double x, double y, double w, double h) const;

		[[nodiscard]]
		TextureRegion operator ()(const Vec2& xy, double w, double h) const;

		[[nodiscard]]
		TextureRegion operator ()(double x, double y, const SizeF& _size) const;

		[[nodiscard]]
		TextureRegion operator ()(const Vec2& xy, double _size) const;

		[[nodiscard]]
		TextureRegion operator ()(const Vec2& xy, const SizeF& _size) const;

		[[nodiscard]]
		TextureRegion operator ()(const RectF& rect) const;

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

		////////////////////////////////////////////////////////////////
		//
		//	swap
		//
		////////////////////////////////////////////////////////////////

		/// @brief 2 つの TextureRegion を入れ替えます。
		/// @param lhs 一方の TextureRegion
		/// @param rhs もう一方の TextureRegion
		friend void swap(TextureRegion& lhs, TextureRegion& rhs) noexcept
		{
			lhs.swap(rhs);
		}
	};
}

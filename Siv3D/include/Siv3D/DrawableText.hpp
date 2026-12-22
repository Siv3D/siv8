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
# include "String.hpp"
# include "Font.hpp"
# include "TextDrawOptions.hpp"
# include "TextDrawResult.hpp"
# include "Format.hpp"
# include "ReadingDirection.hpp"
# include "TextLayoutResult.hpp"

namespace s3d
{
	struct TextStyle;
	struct ITextEffect;

	namespace detail
	{
		struct LabelLayout;
	}
	
	////////////////////////////////////////////////////////////////
	//
	//	DrawableText
	//
	////////////////////////////////////////////////////////////////

	/// @brief `font(U"文字列")` などで作成し、配置領域の計算や描画に使うテキストです。
	/// @remark 固定のラベルはループの外で `const auto label = font(U"SCORE");` のように作成すると、
	/// 位置指定ではサイズや色を変えても、矩形指定では枠の位置や色を変えても、グリフの解決結果を再利用できます。
	/// 位置指定では初めて計測・描画するときに字形を決め、矩形指定では初めて使う枠に合わせて段落を配置します。
	/// 両方を使うと両方の結果を保持します。原文や書体の設定を変えた場合はラベルを作り直してください。
	/// @remark コピーしたラベルは原文と位置指定用のグリフを共有します。
	/// text() や resolvedGlyphs() の参照は、再代入・移動・内容の取り出し後に取得し直してください。
	/// `ITextEffect` の中でラベルに別のテキストを代入しても、進行中の描画には開始時の内容を使います。
	///
	/// @anchor drawable_text_layout
	/// @par 配置領域と基準点
	/// `region` 系は描画せずに配置領域を計算し、位置を指定する `draw` 系は描画して配置領域を返します。
	/// 横書きでは次の点を指定座標に合わせます。複数行の場合もテキスト全体をまとめて配置します。
	/// - `region()` / `draw()` は左上。`Anchor` を指定すると、例えば `Anchor::TopRight` で右上になります。
	/// - `regionAt()` / `drawAt()` は領域の中心。
	/// - `regionBase()` / `drawBase()` は先頭行のベースラインの左端。異なるサイズの文字を同じベースラインにそろえられます。
	///   `Arg::center` や `Arg::right` で、テキスト全体の幅を基準に中央や右端を指定できます。
	/// - `regionBaseAt()` / `drawBaseAt()` は水平方向が領域の中央、垂直方向が先頭行のベースラインです。
	///
	/// @remark `size` は描画時のフォントサイズです。省略すると `font.baseSize()` を使います。
	/// 例えば `label.draw(40, 60)` は基本サイズで座標 (40, 60) に、`label.draw(32, 40, 60)` はサイズ 32 で同じ位置に描画します。
	/// @remark 配置領域には `TextStyle` の `lineHeightScale` と `characterSpacing` が反映されます。
	/// 字間はクラスタの間に加えます。同じクラスタ内のグリフや行末・列末には加えません。
	/// 輪郭や影、`ITextEffect` による移動・変形は反映されないため、描画が領域からはみ出すことがあります。
	/// @remark 横書きの幅は末尾の空白を含む送り幅です。空の文字列と末尾の改行に続く空行にも 1 行分の高さがあります。
	/// 計測だけではグリフ画像を生成しません。描画時に画像を準備できなかった場合、幅と高さが 0 の領域を返します。
	/// @remark `color` は文字色です。カラーグリフにはアルファ値だけを適用します。
	/// `color` の代わりに `ITextEffect` を渡すと、グリフごとに描画を制御できます。
	/// @remark 縦書きでは先頭列の上端から下に進み、改行すると左の列に移ります。
	/// 高さは末尾の空白も含む最長列の送りです。空文字列と末尾の改行に続く空列にも 1 列分の幅があります。
	/// `region()` / `draw()` では、アンカーを省略すると先頭列の上端を、指定すると全列を含む配置領域のアンカーを指定座標に合わせます。
	/// `Anchor::Center` を指定すると `regionAt()` / `drawAt()` と同じく全体を中央に配置できます。
	/// 縦書きの `regionBase()` / `drawBase()` も先頭列の上端が起点です。`Arg::left`、`Arg::center`、`Arg::right` は
	/// 全列を含む領域の上辺を基準にします。`regionBaseAt()` / `drawBaseAt()` は `Arg::center` と同じです。
	///
	/// @par 同じ文字列で基準点を比較する
	/// オレンジの点が指定座標、水色の枠が戻り値の `RectF` です。
	/// @code
	/// # include <Siv3D.hpp>
	///
	/// void Main()
	/// {
	/// 	const Font font{ FontMethod::MSDF, 48, Typeface::Bold };
	/// 	const auto label = font(U"Playing");
	/// 	const auto names = { font(U"draw"), font(U"drawAt"), font(U"drawBase"), font(U"drawBaseAt") };
	///
	/// 	while (System::Update())
	/// 	{
	/// 		label.draw(64, 440, 60).drawFrame(1, Palette::Skyblue);
	/// 		label.drawAt(64, 440, 220).drawFrame(1, Palette::Skyblue);
	/// 		label.drawBase(64, 440, 380).drawFrame(1, Palette::Skyblue);
	/// 		label.drawBaseAt(64, 440, 540).drawFrame(1, Palette::Skyblue);
	///
	/// 		int32 y = 60;
	/// 		for (const auto& name : names)
	/// 		{
	/// 			name.draw(24, Anchor::MiddleLeft, 40, y);
	/// 			Circle{ 440, y, 5 }.draw(Palette::Orange);
	/// 			y += 160;
	/// 		}
	/// 	}
	/// }
	/// @endcode
	struct DrawableText
	{
		/// @brief 主書体を返します。
		[[nodiscard]]
		const Font& font() const& noexcept SIV3D_LIFETIMEBOUND;

		[[nodiscard]]
		Font font() && noexcept;

		const Font& font() const&& = delete;

		/// @brief 原文を返します。
		[[nodiscard]]
		const String& text() const& noexcept SIV3D_LIFETIMEBOUND;

		/// @brief 原文を取り出し、ラベルの文字列を空にします。原文を共有している場合はコピーを返します。
		[[nodiscard]]
		String text() &&;

		const String& text() const&& = delete;

		/// @brief 位置指定の描画で使用する、折り返し前のグリフを表示順に返します。
		/// @remark 初回に全文のグリフを解決します。矩形内の行ごとの字形や位置を調べるには TextLayout を使用してください。
		/// 各要素 `g` の原文範囲は `g.source()`、担当書体は `label.font().getGlyphFont(g)` で取得できます。
		/// @see Font::getResolvedGlyphs()
		[[nodiscard]]
		const Array<ResolvedGlyph>& resolvedGlyphs() const& SIV3D_LIFETIMEBOUND;

		/// @brief 位置指定用のグリフを取り出します。原文は残り、グリフを共有している場合はコピーを返します。
		[[nodiscard]]
		Array<ResolvedGlyph> resolvedGlyphs() &&;

		const Array<ResolvedGlyph>& resolvedGlyphs() const&& = delete;

		/// @brief 読み方向を返します。
		[[nodiscard]]
		ReadingDirection readingDirection() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 空のテキストを作成します。
		[[nodiscard]]
		DrawableText() = default;

		/// @brief 文字列をコピーし、左から右への横書きラベルを作成します。
		/// @param _font 使用するフォント
		/// @param _text テキスト
		/// @param enableLigatures 任意合字を有効にするか
		[[nodiscard]]
		DrawableText(const Font& _font, const String& _text, EnableLigatures enableLigatures = EnableLigatures::Yes);

		/// @brief 文字列をムーブし、左から右への横書きラベルを作成します。
		/// @param _font 使用するフォント
		/// @param _text テキスト
		/// @param enableLigatures 任意合字を有効にするか
		[[nodiscard]]
		DrawableText(const Font& _font, String&& _text, EnableLigatures enableLigatures = EnableLigatures::Yes);

		/// @brief 文字列をコピーし、指定した読み方向のラベルを作成します。
		/// @param _font 使用するフォント
		/// @param _text テキスト
		/// @param _readingDirection 読み方向
		/// @param enableLigatures 任意合字を有効にするか
		[[nodiscard]]
		DrawableText(const Font& _font, const String& _text, ReadingDirection _readingDirection, EnableLigatures enableLigatures = EnableLigatures::Yes);

		/// @brief 文字列をムーブし、指定した読み方向のラベルを作成します。
		/// @param _font 使用するフォント
		/// @param _text テキスト
		/// @param _readingDirection 読み方向
		/// @param enableLigatures 任意合字を有効にするか
		[[nodiscard]]
		DrawableText(const Font& _font, String&& _text, ReadingDirection _readingDirection, EnableLigatures enableLigatures = EnableLigatures::Yes);

		////////////////////////////////////////////////////////////////
		//
		//	getXAdvances
		//
		////////////////////////////////////////////////////////////////

		/// @brief 基本サイズで各グリフの横方向の送り幅を取得します。
		/// @return `resolvedGlyphs()` の順に並ぶ送り幅
		/// @remark 合字などにより、要素数は文字列の長さと異なることがあります。
		/// タブの幅は次のタブ位置まで、その他の制御文字の幅は 0 です。改行 (`\n`) で行頭に戻ります。
		/// 横書きではカーニングを反映します。タブ幅を 0 にしてもタブの前後は別々に字形を決めます。
		/// 縦書きでは各字形の横方向の送りを返します。列の高さには `region().h` を使ってください。
		/// @remark 送り幅の合計と配置領域の幅は異なることがあります。全体の幅を調べるには `region().w` を使ってください。
		[[nodiscard]]
		Array<double> getXAdvances() const;

		/// @brief 指定サイズで各グリフの横方向の送り幅を取得します。
		/// @param fontSize フォントサイズ
		/// @return `resolvedGlyphs()` の順に並ぶ送り幅
		/// @see getXAdvances()
		[[nodiscard]]
		Array<double> getXAdvances(double fontSize) const;

		////////////////////////////////////////////////////////////////
		//
		//	region
		//
		////////////////////////////////////////////////////////////////

		/// @brief `(x, y)` を起点とする領域を計算します。
		/// @param x 描画の起点の X 座標
		/// @param y 描画の起点の Y 座標
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF region(double x, double y) const;

		/// @brief `pos` を起点とする領域を計算します。
		/// @param pos 描画の起点。横書きでは配置領域の左上です。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF region(Vec2 pos = Vec2{ 0, 0 }) const;

		/// @brief `anchor` の位置を `(x, y)` に合わせたときの領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF region(Anchor anchor, double x, double y) const;

		/// @brief `anchor` の位置を `pos` に合わせたときの領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF region(Anchor anchor, Vec2 pos) const;

		/// @brief 指定のサイズで、`(x, y)` を起点とする領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF region(double size, double x, double y) const;

		/// @brief 指定のサイズで、`pos` を起点とする領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF region(double size, Vec2 pos = Vec2{ 0, 0 }) const;

		/// @brief 指定のサイズで、`anchor` の位置を `(x, y)` に合わせたときの領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF region(double size, Anchor anchor, double x, double y) const;

		/// @brief 指定のサイズで、`anchor` の位置を `pos` に合わせたときの領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF region(double size, Anchor anchor, Vec2 pos) const;

		/// @brief 指定のスタイルとサイズで、`(x, y)` を起点とする領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF region(const TextStyle& textStyle, double size, double x, double y) const;

		/// @brief 指定のスタイルとサイズで、`pos` を起点とする領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF region(const TextStyle& textStyle, double size, Vec2 pos = Vec2{ 0, 0 }) const;

		/// @brief 指定のスタイルとサイズで、`anchor` の位置を `(x, y)` に合わせたときの領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF region(const TextStyle& textStyle, double size, Anchor anchor, double x, double y) const;

		/// @brief 指定のスタイルとサイズで、`anchor` の位置を `pos` に合わせたときの領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF region(const TextStyle& textStyle, double size, Anchor anchor, Vec2 pos) const;

		////////////////////////////////////////////////////////////////
		//
		//	regionBase
		//
		////////////////////////////////////////////////////////////////

		/// @brief ベースラインの左端を `(x, y)` に合わせたときの領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF regionBase(double x, double y) const;

		/// @brief ベースラインの左端を `pos` に合わせたときの領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF regionBase(Vec2 pos = Vec2{ 0, 0 }) const;

		/// @brief ベースラインの左端を `left` に合わせたときの領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF regionBase(Arg::left_<Vec2> left) const;

		/// @brief ベースラインの中央を `center` に合わせたときの領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF regionBase(Arg::center_<Vec2> center) const;

		/// @brief ベースラインの右端を `right` に合わせたときの領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF regionBase(Arg::right_<Vec2> right) const;

		/// @brief 指定のサイズで、ベースラインの左端を `(x, y)` に合わせたときの領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF regionBase(double size, double x, double y) const;

		/// @brief 指定のサイズで、ベースラインの左端を `pos` に合わせたときの領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF regionBase(double size, Vec2 pos = Vec2{ 0, 0 }) const;

		/// @brief 指定のサイズで、ベースラインの左端を `left` に合わせたときの領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF regionBase(double size, Arg::left_<Vec2> left) const;

		/// @brief 指定のサイズで、ベースラインの中央を `center` に合わせたときの領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF regionBase(double size, Arg::center_<Vec2> center) const;

		/// @brief 指定のサイズで、ベースラインの右端を `right` に合わせたときの領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF regionBase(double size, Arg::right_<Vec2> right) const;

		/// @brief 指定のスタイルとサイズで、ベースラインの左端を `(x, y)` に合わせたときの領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF regionBase(const TextStyle& textStyle, double size, double x, double y) const; 

		/// @brief 指定のスタイルとサイズで、ベースラインの左端を `pos` に合わせたときの領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF regionBase(const TextStyle& textStyle, double size, Vec2 pos = Vec2{ 0, 0 }) const;

		/// @brief 指定のスタイルとサイズで、ベースラインの左端を `left` に合わせたときの領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF regionBase(const TextStyle& textStyle, double size, Arg::left_<Vec2> left) const;

		/// @brief 指定のスタイルとサイズで、ベースラインの中央を `center` に合わせたときの領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF regionBase(const TextStyle& textStyle, double size, Arg::center_<Vec2> center) const;

		/// @brief 指定のスタイルとサイズで、ベースラインの右端を `right` に合わせたときの領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF regionBase(const TextStyle& textStyle, double size, Arg::right_<Vec2> right) const;

		////////////////////////////////////////////////////////////////
		//
		//	regionAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 配置領域の中心を `(x, y)` に合わせたときの領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF regionAt(double x, double y) const;

		/// @brief 配置領域の中心を `pos` に合わせたときの領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF regionAt(Vec2 pos = Vec2{ 0, 0 }) const;

		/// @brief 指定のサイズで、配置領域の中心を `(x, y)` に合わせたときの領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF regionAt(double size, double x, double y) const;

		/// @brief 指定のサイズで、配置領域の中心を `pos` に合わせたときの領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF regionAt(double size, Vec2 pos = Vec2{ 0, 0 }) const;

		/// @brief 指定のスタイルとサイズで、配置領域の中心を `(x, y)` に合わせたときの領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF regionAt(const TextStyle& textStyle, double size, double x, double y) const;

		/// @brief 指定のスタイルとサイズで、配置領域の中心を `pos` に合わせたときの領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF regionAt(const TextStyle& textStyle, double size, Vec2 pos = Vec2{ 0, 0 }) const;

		////////////////////////////////////////////////////////////////
		//
		//	regionBaseAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief ベースラインの中央を `(x, y)` に合わせたときの領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF regionBaseAt(double x, double y) const;
		
		/// @brief ベースラインの中央を `pos` に合わせたときの領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF regionBaseAt(Vec2 pos = Vec2{ 0, 0 }) const;
		
		/// @brief 指定のサイズで、ベースラインの中央を `(x, y)` に合わせたときの領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF regionBaseAt(double size, double x, double y) const;
		
		/// @brief 指定のサイズで、ベースラインの中央を `pos` に合わせたときの領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF regionBaseAt(double size, Vec2 pos = Vec2{ 0, 0 }) const;
		
		/// @brief 指定のスタイルとサイズで、ベースラインの中央を `(x, y)` に合わせたときの領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF regionBaseAt(const TextStyle& textStyle, double size, double x, double y) const;
		
		/// @brief 指定のスタイルとサイズで、ベースラインの中央を `pos` に合わせたときの領域を計算します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		[[nodiscard]]
		RectF regionBaseAt(const TextStyle& textStyle, double size, Vec2 pos = Vec2{ 0, 0 }) const;

		////////////////////////////////////////////////////////////////
		//
		//	draw
		//
		////////////////////////////////////////////////////////////////

		/// @brief `(x, y)` を起点に描画します。
		/// @param x 描画の起点の X 座標
		/// @param y 描画の起点の Y 座標
		/// @param color 文字色
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF draw(double x, double y, const ColorF& color = Palette::White) const;

		/// @brief `pos` を起点に描画します。
		/// @param pos 描画の起点。横書きでは配置領域の左上です。
		/// @param color 文字色
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF draw(const Vec2& pos = Vec2{ 0, 0 }, const ColorF& color = Palette::White) const;

		/// @brief `anchor` の位置を `(x, y)` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF draw(Anchor anchor, double x, double y, const ColorF& color = Palette::White) const;

		/// @brief `anchor` の位置を `pos` に合わせて描画します。
		/// @param anchor 配置領域で基準にする点
		/// @param pos 基準点を合わせる座標
		/// @param color 文字色
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF draw(Anchor anchor, const Vec2& pos, const ColorF& color = Palette::White) const;

		/// @anchor drawable_text_area
		/// @brief 矩形内で折り返して描きます。既定では日本語の禁則処理を使い、収まらない末尾を省略します。
		/// @param area 配置する矩形。横書きは左上から右へ、縦書きは右上から下へ進みます。
		/// @param color 文字色
		/// @return 描画結果、配置領域、省略した原文の範囲。負の幅・高さ、無効な書体、RightToLeft、配置・描画の失敗時は Status::Failed
		/// @remark 横書きは幅で折り返して下の行へ、縦書きは高さで折り返して左の列へ移ります。
		/// 1 行分の高さや 1 列分の幅がなければ何も描かず、起点に大きさ 0 の配置領域を返します。枠外の画素は切り抜きません。
		/// 同じラベルの直近の配置を再利用し、枠の大きさだけが変わったときは行や列を組み直します。
		/// @code
		/// const auto result = font(U"扉の向こうに灯りが見える。").draw(area, Palette::Black);
		/// result.region.drawFrame(1, result.fits() ? Palette::Skyblue : Palette::Orange);
		/// @endcode
		TextDrawResult draw(const RectF& area, const ColorF& color = Palette::White) const;

		/// @brief 文字サイズや折り返しの規則を指定して矩形に文章を描きます。
		/// @param area 配置する矩形
		/// @param options 配置の設定。ラベルの作成時に任意合字を無効にした場合は無効のままです。
		/// @param color 文字色
		/// @return @ref drawable_text_area "折り返しと省略を考慮した描画結果"
		/// @code
		/// font(text).draw(area, { .size = 24, .wrap = TextWrap::Phrase, .maxLines = 3 });
		/// font(ReadingDirection::TopToBottom, text).draw(area, { .wrap = TextWrap::JapaneseStrict });
		/// @endcode
		TextDrawResult draw(const RectF& area, const TextDrawOptions& options, const ColorF& color = Palette::White) const;

		/// @brief 指定のサイズで、`(x, y)` を起点に描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF draw(double size, double x, double y, const ColorF& color = Palette::White) const;

		/// @brief 指定のサイズで、`pos` を起点に描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF draw(double size, const Vec2& pos, const ColorF& color = Palette::White) const;

		/// @brief 指定のサイズで、`anchor` の位置を `(x, y)` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF draw(double size, Anchor anchor, double x, double y, const ColorF& color = Palette::White) const;

		/// @brief 指定のサイズで、`anchor` の位置を `pos` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF draw(double size, Anchor anchor, const Vec2& pos, const ColorF& color = Palette::White) const;

		/// @brief 指定のサイズで矩形内に折り返して描画します。
		/// @return @ref drawable_text_area "折り返しと省略を考慮した配置結果"
		TextDrawResult draw(double size, const RectF& area, const ColorF& color = Palette::White) const;

		/// @brief 指定のスタイルで、`(x, y)` を起点に描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF draw(const TextStyle& textStyle, double x, double y, const ColorF& color = Palette::White) const;

		/// @brief 指定のスタイルで、`pos` を起点に描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF draw(const TextStyle& textStyle, const Vec2& pos = Vec2{ 0, 0 }, const ColorF& color = Palette::White) const;

		/// @brief 指定のスタイルで、`anchor` の位置を `(x, y)` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF draw(const TextStyle& textStyle, Anchor anchor, double x, double y, const ColorF& color = Palette::White) const;

		/// @brief 指定のスタイルで、`anchor` の位置を `pos` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF draw(const TextStyle& textStyle, Anchor anchor, const Vec2& pos, const ColorF& color = Palette::White) const;

		/// @anchor drawable_text_effect_area
		/// @par スタイルや文字効果を指定する矩形版
		/// @ref drawable_text_area "矩形内での折り返しと省略" と同じ規則で配置します。
		/// TextStyle の字間と行高倍率（縦書きでは列幅の倍率）は配置に反映されます。輪郭や影、文字効果による移動は配置領域に含みません。
		/// 事前の計測には同じスタイルと配置条件で fits() を呼びます。
		/// 文字効果には配置したグリフを順に渡し、添字と個数は省略記号を含む表示分のグリフ列を基準にします。
		/// @brief 指定のスタイルで矩形内に折り返して描画します。
		/// @return @ref drawable_text_effect_area "折り返しと省略を考慮した配置結果"
		TextDrawResult draw(const TextStyle& textStyle, const RectF& area, const ColorF& color = Palette::White) const;

		/// @brief スタイルと矩形内の配置条件を指定して描画します。
		/// @param textStyle 文字の装飾、字間、行高倍率
		/// @param area 配置する矩形
		/// @param options 配置の設定。行間や列間は倍率を適用した後に加えます。
		/// @param color 文字色
		/// @return @ref drawable_text_effect_area "描画結果"
		TextDrawResult draw(const TextStyle& textStyle, const RectF& area, const TextDrawOptions& options, const ColorF& color = Palette::White) const;

		/// @brief 指定のスタイルとサイズで、`(x, y)` を起点に描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF draw(const TextStyle& textStyle, double size, double x, double y, const ColorF& color = Palette::White) const;

		/// @brief 指定のスタイルとサイズで、`pos` を起点に描画します。
		/// @param textStyle テキストのスタイル
		/// @param size 描画時のフォントサイズ
		/// @param pos 描画の起点
		/// @param color 文字色
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF draw(const TextStyle& textStyle, double size, const Vec2& pos, const ColorF& color = Palette::White) const;

		/// @brief 指定のスタイルとサイズで、`anchor` の位置を `(x, y)` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF draw(const TextStyle& textStyle, double size, Anchor anchor, double x, double y, const ColorF& color = Palette::White) const;

		/// @brief 指定のスタイルとサイズで、`anchor` の位置を `pos` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF draw(const TextStyle& textStyle, double size, Anchor anchor, const Vec2& pos, const ColorF& color = Palette::White) const;

		/// @brief 指定のスタイルとサイズで矩形内に折り返して描画します。
		/// @return @ref drawable_text_effect_area "折り返しと省略を考慮した配置結果"
		TextDrawResult draw(const TextStyle& textStyle, double size, const RectF& area, const ColorF& color = Palette::White) const;

		/// @brief `(x, y)` を起点に、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF draw(double x, double y, const ITextEffect& textEffect) const;

		/// @brief `pos` を起点に、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF draw(const Vec2& pos, const ITextEffect& textEffect) const;

		/// @brief `anchor` の位置を `(x, y)` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF draw(Anchor anchor, double x, double y, const ITextEffect& textEffect) const;

		/// @brief `anchor` の位置を `pos` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF draw(Anchor anchor, const Vec2& pos, const ITextEffect& textEffect) const;

		/// @brief 矩形内で折り返し、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_effect_area "折り返しと省略を考慮した配置結果"
		TextDrawResult draw(const RectF& area, const ITextEffect& textEffect) const;

		/// @brief 矩形内の配置条件を指定し、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_effect_area "描画結果"
		TextDrawResult draw(const RectF& area, const TextDrawOptions& options, const ITextEffect& textEffect) const;

		/// @brief 指定のサイズで、`(x, y)` を起点に、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF draw(double size, double x, double y, const ITextEffect& textEffect) const;

		/// @brief 指定のサイズで、`pos` を起点に、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF draw(double size, const Vec2& pos, const ITextEffect& textEffect) const;

		/// @brief 指定のサイズで、`anchor` の位置を `(x, y)` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF draw(double size, Anchor anchor, double x, double y, const ITextEffect& textEffect) const;

		/// @brief 指定のサイズで、`anchor` の位置を `pos` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF draw(double size, Anchor anchor, const Vec2& pos, const ITextEffect& textEffect) const;

		/// @brief 指定のサイズで矩形内に折り返し、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_effect_area "折り返しと省略を考慮した配置結果"
		TextDrawResult draw(double size, const RectF& area, const ITextEffect& textEffect) const;

		/// @brief 指定のスタイルで、`(x, y)` を起点に、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF draw(const TextStyle& textStyle, double x, double y, const ITextEffect& textEffect) const;

		/// @brief 指定のスタイルで、`pos` を起点に、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF draw(const TextStyle& textStyle, const Vec2& pos, const ITextEffect& textEffect) const;

		/// @brief 指定のスタイルで、`anchor` の位置を `(x, y)` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF draw(const TextStyle& textStyle, Anchor anchor, double x, double y, const ITextEffect& textEffect) const;

		/// @brief 指定のスタイルで、`anchor` の位置を `pos` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF draw(const TextStyle& textStyle, Anchor anchor, const Vec2& pos, const ITextEffect& textEffect) const;

		/// @brief 指定のスタイルで矩形内に折り返し、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_effect_area "折り返しと省略を考慮した配置結果"
		TextDrawResult draw(const TextStyle& textStyle, const RectF& area, const ITextEffect& textEffect) const;

		/// @brief スタイルと矩形内の配置条件を指定し、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_effect_area "描画結果"
		TextDrawResult draw(const TextStyle& textStyle, const RectF& area, const TextDrawOptions& options, const ITextEffect& textEffect) const;

		/// @brief 指定のスタイルとサイズで、`(x, y)` を起点に、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF draw(const TextStyle& textStyle, double size, double x, double y, const ITextEffect& textEffect) const;

		/// @brief 指定のスタイルとサイズで、`pos` を起点に、グリフごとに効果を付けて描画します。
		/// @param textStyle テキストのスタイル
		/// @param size 描画時のフォントサイズ
		/// @param pos 描画の起点
		/// @param textEffect グリフごとの描画を行うエフェクト
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF draw(const TextStyle& textStyle, double size, const Vec2& pos, const ITextEffect& textEffect) const;

		/// @brief 指定のスタイルとサイズで、`anchor` の位置を `(x, y)` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF draw(const TextStyle& textStyle, double size, Anchor anchor, double x, double y, const ITextEffect& textEffect) const;

		/// @brief 指定のスタイルとサイズで、`anchor` の位置を `pos` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF draw(const TextStyle& textStyle, double size, Anchor anchor, const Vec2& pos, const ITextEffect& textEffect) const;

		/// @brief 指定のスタイルとサイズで矩形内に折り返し、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_effect_area "折り返しと省略を考慮した配置結果"
		TextDrawResult draw(const TextStyle& textStyle, double size, const RectF& area, const ITextEffect& textEffect) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawBase
		//
		////////////////////////////////////////////////////////////////

		/// @brief ベースラインの左端を `(x, y)` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(double x, double y, const ColorF& color = Palette::White) const;

		/// @brief ベースラインの左端を `pos` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(const Vec2& pos = Vec2{ 0, 0 }, const ColorF& color = Palette::White) const;

		/// @brief ベースラインの左端を `left` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(Arg::left_<Vec2> left, const ColorF& color = Palette::White) const;

		/// @brief ベースラインの中央を `center` に合わせて描画します。
		/// @remark `label.drawBase(Arg::center = p)` は `label.drawBaseAt(p)` と同じ位置に描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(Arg::center_<Vec2> center, const ColorF& color = Palette::White) const;

		/// @brief ベースラインの右端を `right` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(Arg::right_<Vec2> right, const ColorF& color = Palette::White) const;

		/// @brief 指定のサイズで、ベースラインの左端を `(x, y)` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(double size, double x, double y, const ColorF& color = Palette::White) const;

		/// @brief 指定のサイズで、ベースラインの左端を `pos` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(double size, const Vec2& pos, const ColorF& color = Palette::White) const;

		/// @brief 指定のサイズで、ベースラインの左端を `left` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(double size, Arg::left_<Vec2> left, const ColorF& color = Palette::White) const;

		/// @brief 指定のサイズで、ベースラインの中央を `center` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(double size, Arg::center_<Vec2> center, const ColorF& color = Palette::White) const;

		/// @brief 指定のサイズで、ベースラインの右端を `right` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(double size, Arg::right_<Vec2> right, const ColorF& color = Palette::White) const;

		/// @brief 指定のスタイルで、ベースラインの左端を `(x, y)` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(const TextStyle& textStyle, double x, double y, const ColorF& color = Palette::White) const;

		/// @brief 指定のスタイルで、ベースラインの左端を `pos` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(const TextStyle& textStyle, const Vec2& pos = Vec2{ 0, 0 }, const ColorF& color = Palette::White) const;

		/// @brief 指定のスタイルで、ベースラインの左端を `left` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(const TextStyle& textStyle, Arg::left_<Vec2> left, const ColorF& color = Palette::White) const;

		/// @brief 指定のスタイルで、ベースラインの中央を `center` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(const TextStyle& textStyle, Arg::center_<Vec2> center, const ColorF& color = Palette::White) const;

		/// @brief 指定のスタイルで、ベースラインの右端を `right` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(const TextStyle& textStyle, Arg::right_<Vec2> right, const ColorF& color = Palette::White) const;

		/// @brief 指定のスタイルとサイズで、ベースラインの左端を `(x, y)` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(const TextStyle& textStyle, double size, double x, double y, const ColorF& color = Palette::White) const;

		/// @brief 指定のスタイルとサイズで、ベースラインの左端を `pos` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(const TextStyle& textStyle, double size, const Vec2& pos, const ColorF& color = Palette::White) const;

		/// @brief 指定のスタイルとサイズで、ベースラインの左端を `left` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(const TextStyle& textStyle, double size, Arg::left_<Vec2> left, const ColorF& color = Palette::White) const;

		/// @brief 指定のスタイルとサイズで、ベースラインの中央を `center` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(const TextStyle& textStyle, double size, Arg::center_<Vec2> center, const ColorF& color = Palette::White) const;

		/// @brief 指定のスタイルとサイズで、ベースラインの右端を `right` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(const TextStyle& textStyle, double size, Arg::right_<Vec2> right, const ColorF& color = Palette::White) const;

		/// @brief ベースラインの左端を `(x, y)` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(double x, double y, const ITextEffect& textEffect) const;

		/// @brief ベースラインの左端を `pos` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(const Vec2& pos, const ITextEffect& textEffect) const;

		/// @brief ベースラインの左端を `left` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(Arg::left_<Vec2> left, const ITextEffect& textEffect) const;

		/// @brief ベースラインの中央を `center` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(Arg::center_<Vec2> center, const ITextEffect& textEffect) const;

		/// @brief ベースラインの右端を `right` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(Arg::right_<Vec2> right, const ITextEffect& textEffect) const;

		/// @brief 指定のサイズで、ベースラインの左端を `(x, y)` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(double size, double x, double y, const ITextEffect& textEffect) const;

		/// @brief 指定のサイズで、ベースラインの左端を `pos` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(double size, const Vec2& pos, const ITextEffect& textEffect) const;

		/// @brief 指定のサイズで、ベースラインの左端を `left` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(double size, Arg::left_<Vec2> left, const ITextEffect& textEffect) const;

		/// @brief 指定のサイズで、ベースラインの中央を `center` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(double size, Arg::center_<Vec2> center, const ITextEffect& textEffect) const;

		/// @brief 指定のサイズで、ベースラインの右端を `right` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(double size, Arg::right_<Vec2> right, const ITextEffect& textEffect) const;

		/// @brief 指定のスタイルで、ベースラインの左端を `(x, y)` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(const TextStyle& textStyle, double x, double y, const ITextEffect& textEffect) const;

		/// @brief 指定のスタイルで、ベースラインの左端を `pos` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(const TextStyle& textStyle, const Vec2& pos, const ITextEffect& textEffect) const;

		/// @brief 指定のスタイルで、ベースラインの左端を `left` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(const TextStyle& textStyle, Arg::left_<Vec2> left, const ITextEffect& textEffect) const;

		/// @brief 指定のスタイルで、ベースラインの中央を `center` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(const TextStyle& textStyle, Arg::center_<Vec2> center, const ITextEffect& textEffect) const;

		/// @brief 指定のスタイルで、ベースラインの右端を `right` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(const TextStyle& textStyle, Arg::right_<Vec2> right, const ITextEffect& textEffect) const;

		/// @brief 指定のスタイルとサイズで、ベースラインの左端を `(x, y)` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(const TextStyle& textStyle, double size, double x, double y, const ITextEffect& textEffect) const;

		/// @brief 指定のスタイルとサイズで、ベースラインの左端を `pos` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(const TextStyle& textStyle, double size, const Vec2& pos, const ITextEffect& textEffect) const;

		/// @brief 指定のスタイルとサイズで、ベースラインの左端を `left` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(const TextStyle& textStyle, double size, Arg::left_<Vec2> left, const ITextEffect& textEffect) const;

		/// @brief 指定のスタイルとサイズで、ベースラインの中央を `center` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(const TextStyle& textStyle, double size, Arg::center_<Vec2> center, const ITextEffect& textEffect) const;

		/// @brief 指定のスタイルとサイズで、ベースラインの右端を `right` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBase(const TextStyle& textStyle, double size, Arg::right_<Vec2> right, const ITextEffect& textEffect) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 配置領域の中心を `(x, y)` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawAt(double x, double y, const ColorF& color = Palette::White) const;

		/// @brief 配置領域の中心を `pos` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawAt(const Vec2& pos = Vec2{ 0, 0 }, const ColorF& color = Palette::White) const;

		/// @brief 指定のサイズで、配置領域の中心を `(x, y)` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawAt(double size, double x, double y, const ColorF& color = Palette::White) const;

		/// @brief 指定のサイズで、配置領域の中心を `pos` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawAt(double size, const Vec2& pos = Vec2{ 0, 0 }, const ColorF& color = Palette::White) const;

		/// @brief 指定のスタイルで、配置領域の中心を `(x, y)` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawAt(const TextStyle& textStyle, double x, double y, const ColorF& color = Palette::White) const;

		/// @brief 指定のスタイルで、配置領域の中心を `pos` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawAt(const TextStyle& textStyle, const Vec2& pos = Vec2{ 0, 0 }, const ColorF& color = Palette::White) const;

		/// @brief 指定のスタイルとサイズで、配置領域の中心を `(x, y)` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawAt(const TextStyle& textStyle, double size, double x, double y, const ColorF& color = Palette::White) const;

		/// @brief 指定のスタイルとサイズで、配置領域の中心を `pos` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawAt(const TextStyle& textStyle, double size, const Vec2& pos = Vec2{ 0, 0 }, const ColorF& color = Palette::White) const;

		/// @brief 配置領域の中心を `(x, y)` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawAt(double x, double y, const ITextEffect& textEffect) const;

		/// @brief 配置領域の中心を `pos` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawAt(const Vec2& pos, const ITextEffect& textEffect) const;

		/// @brief 指定のサイズで、配置領域の中心を `(x, y)` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawAt(double size, double x, double y, const ITextEffect& textEffect) const;

		/// @brief 指定のサイズで、配置領域の中心を `pos` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawAt(double size, const Vec2& pos, const ITextEffect& textEffect) const;

		/// @brief 指定のスタイルで、配置領域の中心を `(x, y)` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawAt(const TextStyle& textStyle, double x, double y, const ITextEffect& textEffect) const;

		/// @brief 指定のスタイルで、配置領域の中心を `pos` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawAt(const TextStyle& textStyle, const Vec2& pos, const ITextEffect& textEffect) const;

		/// @brief 指定のスタイルとサイズで、配置領域の中心を `(x, y)` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawAt(const TextStyle& textStyle, double size, double x, double y, const ITextEffect& textEffect) const;

		/// @brief 指定のスタイルとサイズで、配置領域の中心を `pos` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawAt(const TextStyle& textStyle, double size, const Vec2& pos, const ITextEffect& textEffect) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawBaseAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief ベースラインの中央を `(x, y)` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBaseAt(double x, double y, const ColorF& color = Palette::White) const;

		/// @brief ベースラインの中央を `pos` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBaseAt(const Vec2& pos = Vec2{ 0, 0 }, const ColorF& color = Palette::White) const;

		/// @brief 指定のサイズで、ベースラインの中央を `(x, y)` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBaseAt(double size, double x, double y, const ColorF& color = Palette::White) const;

		/// @brief 指定のサイズで、ベースラインの中央を `pos` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBaseAt(double size, const Vec2& pos = Vec2{ 0, 0 }, const ColorF& color = Palette::White) const;

		/// @brief 指定のスタイルで、ベースラインの中央を `(x, y)` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBaseAt(const TextStyle& textStyle, double x, double y, const ColorF& color = Palette::White) const;

		/// @brief 指定のスタイルで、ベースラインの中央を `pos` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBaseAt(const TextStyle& textStyle, const Vec2& pos = Vec2{ 0, 0 }, const ColorF& color = Palette::White) const;

		/// @brief 指定のスタイルとサイズで、ベースラインの中央を `(x, y)` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBaseAt(const TextStyle& textStyle, double size, double x, double y, const ColorF& color = Palette::White) const;

		/// @brief 指定のスタイルとサイズで、ベースラインの中央を `pos` に合わせて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBaseAt(const TextStyle& textStyle, double size, const Vec2& pos = Vec2{ 0, 0 }, const ColorF& color = Palette::White) const;

		/// @brief ベースラインの中央を `(x, y)` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBaseAt(double x, double y, const ITextEffect& textEffect) const;

		/// @brief ベースラインの中央を `pos` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBaseAt(const Vec2& pos, const ITextEffect& textEffect) const;

		/// @brief 指定のサイズで、ベースラインの中央を `(x, y)` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBaseAt(double size, double x, double y, const ITextEffect& textEffect) const;

		/// @brief 指定のサイズで、ベースラインの中央を `pos` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBaseAt(double size, const Vec2& pos, const ITextEffect& textEffect) const;

		/// @brief 指定のスタイルで、ベースラインの中央を `(x, y)` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBaseAt(const TextStyle& textStyle, double x, double y, const ITextEffect& textEffect) const;

		/// @brief 指定のスタイルで、ベースラインの中央を `pos` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBaseAt(const TextStyle& textStyle, const Vec2& pos, const ITextEffect& textEffect) const;

		/// @brief 指定のスタイルとサイズで、ベースラインの中央を `(x, y)` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBaseAt(const TextStyle& textStyle, double size, double x, double y, const ITextEffect& textEffect) const;

		/// @brief 指定のスタイルとサイズで、ベースラインの中央を `pos` に合わせ、グリフごとに効果を付けて描画します。
		/// @return @ref drawable_text_layout "テキストの配置領域"
		RectF drawBaseAt(const TextStyle& textStyle, double size, const Vec2& pos, const ITextEffect& textEffect) const;

		////////////////////////////////////////////////////////////////
		//
		//	fits
		//
		////////////////////////////////////////////////////////////////

		/// @brief 描画せずに、矩形に全文を配置できるかを調べます。
		/// @param area テキストを配置する矩形
		/// @param options 配置の設定
		/// @return 全文の収まりと配置領域。RightToLeft や配置失敗時は空の結果
		/// @remark @ref drawable_text_area "矩形内での折り返しと省略" と同じ規則で配置します。
		/// 末尾を省略せずに描画したいときは、`if (label.fits(area))` のように事前に判定できます。
		TextLayoutResult fits(const RectF& area, const TextDrawOptions& options = {}) const;

		/// @brief 指定のサイズで、描画せずに矩形に全文を配置できるかを調べます。
		/// @return 全文の収まりと配置領域
		TextLayoutResult fits(double size, const RectF& area) const;

		/// @brief 指定のスタイルで、描画せずに矩形に全文を配置できるかを調べます。
		/// @return @ref drawable_text_effect_area "折り返しと省略を考慮した配置結果"
		TextLayoutResult fits(const TextStyle& textStyle, const RectF& area, const TextDrawOptions& options = {}) const;

		/// @brief 指定のスタイルとサイズで、描画せずに矩形に全文を配置できるかを調べます。
		/// @return @ref drawable_text_effect_area "折り返しと省略を考慮した配置結果"
		TextLayoutResult fits(const TextStyle& textStyle, double size, const RectF& area) const;

		////////////////////////////////////////////////////////////////
		//
		//	renderOutlines
		//
		////////////////////////////////////////////////////////////////

		/// @anchor drawable_text_shapes
		/// @brief 先頭行の左上を `pos` に合わせてグリフごとの輪郭線を生成します。
		/// @param pos 先頭行の左上の座標
		/// @param closeRing `CloseRing::Yes` なら各輪郭線の末尾に始点を追加します。
		/// @return 改行を除くグリフごとの輪郭線の配列。1 つのグリフが複数の輪郭線を持つことがあります。
		/// @remark `renderOutlines` 系と `renderPolygons` 系は画面に描画しません。
		/// 外側の配列は `resolvedGlyphs()` の順で、改行 (`\n`) は行を進めるだけです。
		/// 空白など、図形のないグリフには空の要素が入ります。
		/// @remark `At` 付きの関数は `region()` で求めた配置領域の中心を `pos` に合わせます。
		/// 生成した図形の外接矩形の中心とは異なることがあります。
		/// @remark 図形は横書きで生成します。代替フォントの字形も指定サイズに拡縮し、主フォントのベースラインに揃えます。
		/// タブは主フォントの設定に従って位置を進め、空の要素を返します。
		Array<Array<LineString>> renderOutlines(const Vec2& pos = Vec2{ 0, 0 }, CloseRing closeRing = CloseRing::No) const;

		/// @brief 指定のサイズで、先頭行の左上を `pos` に合わせて輪郭線を生成します。
		/// @param size フォントサイズ
		/// @param pos 先頭行の左上の座標
		/// @param closeRing 各輪郭線の末尾に始点を追加するか
		/// @return 改行を除くグリフごとの輪郭線の配列
		/// @see @ref drawable_text_shapes "図形の配置とグリフの対応"
		Array<Array<LineString>> renderOutlines(double size, const Vec2& pos = Vec2{ 0, 0 }, CloseRing closeRing = CloseRing::No) const;

		////////////////////////////////////////////////////////////////
		//
		//	renderOutlinesAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 配置領域の中心を `pos` に合わせて輪郭線を生成します。
		/// @param pos 配置領域の中心
		/// @param closeRing 各輪郭線の末尾に始点を追加するか
		/// @return 改行を除くグリフごとの輪郭線の配列
		/// @see @ref drawable_text_shapes "図形の配置とグリフの対応"
		Array<Array<LineString>> renderOutlinesAt(const Vec2& pos = Vec2{ 0, 0 }, CloseRing closeRing = CloseRing::No) const;

		/// @brief 指定のサイズで、配置領域の中心を `pos` に合わせて輪郭線を生成します。
		/// @param size フォントサイズ
		/// @param pos 配置領域の中心
		/// @param closeRing 各輪郭線の末尾に始点を追加するか
		/// @return 改行を除くグリフごとの輪郭線の配列
		/// @see @ref drawable_text_shapes "図形の配置とグリフの対応"
		Array<Array<LineString>> renderOutlinesAt(double size, const Vec2& pos = Vec2{ 0, 0 }, CloseRing closeRing = CloseRing::No) const;

		////////////////////////////////////////////////////////////////
		//
		//	renderPolygons
		//
		////////////////////////////////////////////////////////////////

		/// @brief 先頭行の左上を `pos` に合わせてポリゴンを生成します。
		/// @param pos 先頭行の左上の座標
		/// @return 改行を除くグリフごとの `MultiPolygon`
		/// @see @ref drawable_text_shapes "図形の配置とグリフの対応"
		Array<MultiPolygon> renderPolygons(const Vec2& pos = Vec2{ 0, 0 }) const;

		/// @brief 指定のサイズで、先頭行の左上を `pos` に合わせてポリゴンを生成します。
		/// @param size フォントサイズ
		/// @param pos 先頭行の左上の座標
		/// @return 改行を除くグリフごとの `MultiPolygon`
		/// @see @ref drawable_text_shapes "図形の配置とグリフの対応"
		Array<MultiPolygon> renderPolygons(double size, const Vec2& pos = Vec2{ 0, 0 }) const;

		////////////////////////////////////////////////////////////////
		//
		//	renderPolygonsAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 配置領域の中心を `pos` に合わせてポリゴンを生成します。
		/// @param pos 配置領域の中心
		/// @return 改行を除くグリフごとの `MultiPolygon`
		/// @see @ref drawable_text_shapes "図形の配置とグリフの対応"
		Array<MultiPolygon> renderPolygonsAt(const Vec2& pos = Vec2{ 0, 0 }) const;

		/// @brief 指定のサイズで、配置領域の中心を `pos` に合わせてポリゴンを生成します。
		/// @param size フォントサイズ
		/// @param pos 配置領域の中心
		/// @return 改行を除くグリフごとの `MultiPolygon`
		/// @see @ref drawable_text_shapes "図形の配置とグリフの対応"
		Array<MultiPolygon> renderPolygonsAt(double size, const Vec2& pos = Vec2{ 0, 0 }) const;
	private:

		friend class CFont;
		friend class DrawableTextLayout;
		friend struct detail::LabelLayout;

		// 字形形成結果。主書体の基本サイズにそろえて保持する。
		struct GlyphPosition
		{
			Vec2 advance;
			Vec2 offset;
		};

		struct Source
		{
			String text;
			Array<ResolvedGlyph> glyphs;
			Array<GlyphPosition> positions;
			bool resolved = false;
		};

		[[nodiscard]]
		const Source& resolvedSource() const;

		Font m_font;
		std::shared_ptr<Source> m_source;
		mutable std::shared_ptr<detail::LabelLayout> m_layout;
		ReadingDirection m_readingDirection = ReadingDirection::LeftToRight;
		EnableLigatures m_ligatures = EnableLigatures::Yes;
	};
}

# include "detail/DrawableText.ipp"

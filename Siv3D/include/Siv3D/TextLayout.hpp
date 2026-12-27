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
# include "TextDrawOptions.hpp"
# include "TextLine.hpp"

namespace s3d
{
	namespace detail
	{
		struct LabelLayout;
	}

	class PlacedTextLayout;

	/// @brief 行末を決定した理由
	enum class TextLineBreak : uint8
	{
		/// @brief 原文の末尾
		EndOfText,

		/// @brief 明示的な改行
		Mandatory,

		/// @brief 通常の改行候補
		Allowed,

		/// @brief 優先された文節境界、またはその境界を含む分割禁止区間の直前
		Preferred,

		/// @brief 長い単語内の書記素境界
		Emergency,

		/// @brief 以降を省略した最終行
		Truncated,
	};

	/// @brief 原文や書式を変えずに変更できる配置の上限。省略した項目は制限しません。
	struct TextLayoutConstraints
	{
		/// @brief 幅の上限（ピクセル）。横書きではこの幅で折り返し、縦書きでは列間を含めてこの幅に収めます。
		Optional<double> width;

		/// @brief 高さの上限（ピクセル）。縦書きではこの高さで折り返し、横書きでは行間を含めてこの高さに収めます。
		Optional<double> height;

		/// @brief 行数（縦書きでは列数）の上限。0 のときは何も表示しません。
		Optional<size_t> maxLines;

		[[nodiscard]]
		friend bool operator ==(const TextLayoutConstraints&, const TextLayoutConstraints&) = default;
	};

	/// @brief テキストを配置する条件。折り返し方向の上限を省略すると明示的な改行だけで区切ります。
	struct TextLayoutOptions
	{
		/// @brief 既定の文字サイズ（ピクセル）。省略すると主書体の基本サイズを使用します。
		Optional<double> size;

		/// @brief 幅の上限（ピクセル）。横書きではこの幅で折り返し、縦書きでは列間を含めてこの幅に収めます。
		Optional<double> width;

		/// @brief 高さの上限（ピクセル）。縦書きではこの高さで折り返し、横書きでは行間を含めてこの高さに収めます。
		Optional<double> height;

		/// @brief 折り返し位置の選び方。BudouX のモデルがない環境では対応する日本語の規則を使用します。
		TextWrap wrap = TextWrap::Japanese;

		/// @brief 行数（縦書きでは列数）の上限。省略すると行数を制限しません。
		Optional<size_t> maxLines;

		/// @brief 枠に収まらない場合の扱い
		TextOverflow overflow = TextOverflow::Ellipsis;

		/// @brief 行間または列間に加える空き（ピクセル）。0 以上を指定します。
		double lineGap = 0.0;

		/// @brief 欧文の fi などの任意合字を有効にするか
		EnableLigatures ligatures = EnableLigatures::Yes;

		/// @brief 既定の BCP 47 言語タグ。空なら描画環境の既定言語を使用します。
		String language;

		/// @brief 隣接するクラスタの間に加える字間（ピクセル）。負の値でも次の開始位置は前の開始位置より手前になりません。
		double characterSpacing = 0.0;

		/// @brief ベースラインの位置を保って行高または列幅に掛ける正の倍率。行間の加算はその後に行います。
		double lineHeightScale = 1.0;

		/// @brief LeftToRight で左から右への横書き、TopToBottom で上から下へ、右の列から左の列への縦書き。RightToLeft は指定できません。
		ReadingDirection direction = ReadingDirection::LeftToRight;
	};

	/// @brief 配置された 1 行（縦書きでは 1 列）の情報
	struct TextLayoutLine
	{
		/// @brief 表示する原文の範囲。改行文字と生成した省略記号を含みません。
		TextRange source;

		/// @brief 行末を決定した理由
		TextLineBreak lineBreak;

		/// @brief 配置領域の左上を原点としたベースラインの始点。横書きでは行の左端、縦書きでは列の上端です。
		Vec2 baseline;

		/// @brief 行の幅（ピクセル）。横書きでは末尾空白や省略記号を含む送り幅、縦書きでは列幅です。
		double width;

		/// @brief ベースラインから行の上端（縦書きでは列の右端）までの距離（ピクセル）
		double ascender;

		/// @brief ベースラインから行の下端（縦書きでは列の左端）までの符号付き距離（ピクセル）。倍率を小さくすると負になることがあります。
		double descender;

		/// @brief TextLayout::runs() 内の最初の区間の位置
		size_t firstRun;

		/// @brief 区間の数
		size_t runCount;

		/// @brief 末尾に省略記号を付けたか
		bool ellipsis;

		/// @brief 行の高さ（ピクセル）。縦書きでは末尾空白や省略記号を含む送りの長さです。
		double height = 0.0;
	};

	/// @brief 同じ原文位置に複数の表示位置があるとき、どちらの書記素にキャレットを寄せるか
	enum class TextAffinity : uint8
	{
		/// @brief 直前の書記素の後ろ。自動改行では前の行の末尾
		Upstream,

		/// @brief 直後の書記素の前。自動改行では次の行の先頭
		Downstream,
	};

	/// @brief 原文の書記素境界に置くキャレットの位置
	struct TextPosition
	{
		/// @brief UTF-32 要素単位の原文位置
		size_t index = 0;

		/// @brief 同じ原文位置でのキャレットの選択
		TextAffinity affinity = TextAffinity::Downstream;

		[[nodiscard]]
		friend constexpr bool operator ==(const TextPosition&, const TextPosition&) = default;
	};

	/// @brief テキスト上の点に対応する位置と要素
	struct TextHit
	{
		/// @brief 最も近いキャレット位置。省略記号上では本文の切断位置
		TextPosition position;

		/// @brief TextLayout::lines() 内の行番号
		size_t lineIndex = 0;

		/// @brief 点が行または列の内側にあるか。空白と省略記号を含み、行間は含みません。
		bool inside = false;

		/// @brief 点にある書記素または画像の原文範囲。対応する要素がなければキャレット位置の空範囲
		/// @remark 行外や省略記号上では空範囲です。負の字間で前の文字が最後の文字や省略記号の送りの終端を越えた部分も空範囲です。
		TextRange source;

		/// @brief 書記素の先頭または画像に対応する TextLayout::spans() の添字。source が空範囲なら none
		Optional<size_t> spanIndex;

		/// @brief 点が生成された省略記号の配置領域内にあるか
		bool ellipsis = false;
	};

	/// @brief 書式や画像を含む横書きまたは縦書きのテキストを、折り返して配置します。
	/// @remark 原文、書式、書体を保持します。幅・高さ・行数の上限を変える場合は字形と改行候補を再利用できます。
	/// 繰り返し描くときや、原文・書式・書記素・行・区間・字形を参照するときは配置を変数に保持してください。
	/// @code
	/// TextLayout layout{ font, message, { .width = 360, .wrap = TextWrap::Phrase, .maxLines = 3 } };
	/// layout.draw(Vec2{ 40, 60 });
	/// TextLayout vertical{ font, message, { .height = 360, .maxLines = 3, .direction = ReadingDirection::TopToBottom } };
	/// vertical.draw(Vec2{ 600 - vertical.width(), 60 });
	/// @endcode
	class TextLayout
	{
	public:

		[[nodiscard]]
		TextLayout() = default;

		/// @brief 文字列を配置します。空文字列と末尾改行の後にも 1 行分の高さ（縦書きでは 1 列分の幅）が必要です。
		/// @param font 主書体
		/// @param text 原文
		/// @param options 配置の条件
		/// @remark 空の書体、0 以下の文字サイズ・行高倍率、負の幅・高さ・行間、未対応の読み方向、字形形成の失敗時は無効です。
		/// 枠や行数の上限で 1 行も入らないときは有効な 0 行の配置になります。
		[[nodiscard]]
		TextLayout(const Font& font, StringView text, const TextLayoutOptions& options = {});

		/// @brief 書式と画像を含むテキストを配置します。
		/// @param font 主書体
		/// @param text 原文と書式
		/// @param options 配置の条件
		/// @see TextLayout(const Font&, StringView, const TextLayoutOptions&)
		[[nodiscard]]
		TextLayout(const Font& font, const RichText& text, const TextLayoutOptions& options = {});

		/// @brief 配置が有効かを返します。全文の表示は fits() で確認できます。
		[[nodiscard]]
		explicit operator bool() const noexcept;

		/// @brief 構築時の読み方向を返します。無効な配置では LeftToRight を返します。
		[[nodiscard]]
		ReadingDirection readingDirection() const noexcept;

		/// @brief 現在指定している上限を返します。配置後の実寸は width() と height() で取得できます。
		[[nodiscard]]
		TextLayoutConstraints constraints() const noexcept;

		/// @brief 高さと行数の上限を保ったまま幅の上限を変更します。
		/// @param width 幅の上限（ピクセル）。none で幅の制限を解除します。
		/// @return reflow() と同じ成否
		/// @see reflow()
		bool setWidthLimit(Optional<double> width);

		/// @brief 幅・高さ・行数の上限をまとめて置き換え、同じ原文を再配置します。
		/// @param limits 省略した上限は解除します。すべて解除するには `reflow({})` を使います。
		/// @return 有効な配置が得られた場合は true。全文が収まったかは fits() で確認できます。
		/// @remark 無効な配置や負の幅・高さには変更せず false を返します。字形の再形成に失敗すると配置は無効になり false を返します。
		/// 同じ上限なら再配置を省きます。上限を変更した後は行・描画区間・字形の要素への参照を取得し直してください。
		/// @code
		/// layout.setWidthLimit(320);
		/// layout.reflow({ .width = 480, .maxLines = 3 });
		/// @endcode
		bool reflow(const TextLayoutConstraints& limits);

		/// @brief 非表示部分を含む原文を返します。
		[[nodiscard]]
		const String& text() const& noexcept SIV3D_LIFETIMEBOUND;

		const String& text() const&& = delete;

		/// @brief 非表示部分を含む元の書式区間を原文順で返します。
		[[nodiscard]]
		const Array<TextSpan>& spans() const& noexcept SIV3D_LIFETIMEBOUND;

		const Array<TextSpan>& spans() const&& = delete;

		/// @brief 原文全体の拡張書記素の範囲を返します。挿入画像は独立した 1 要素です。
		[[nodiscard]]
		const Array<TextRange>& graphemes() const& noexcept SIV3D_LIFETIMEBOUND;

		const Array<TextRange>& graphemes() const&& = delete;

		/// @brief 表示する行を読み順に返します。横書きでは上から下、縦書きでは右から左の順です。
		[[nodiscard]]
		const Array<TextLayoutLine>& lines() const& noexcept SIV3D_LIFETIMEBOUND;

		const Array<TextLayoutLine>& lines() const&& = delete;

		/// @brief 表示する区間を行の読み順、行内では描画順に返します。各行のペン位置はその行のベースラインが基準です。
		/// @remark 省略記号の原文範囲は表示した本文の直後の空範囲です。
		[[nodiscard]]
		const Array<TextLineRun>& runs() const& noexcept SIV3D_LIFETIMEBOUND;

		const Array<TextLineRun>& runs() const&& = delete;

		/// @brief 表示する字形を区間の描画順に返します。位置と省略記号の扱いは runs() と同じです。
		[[nodiscard]]
		const Array<TextLineGlyph>& glyphs() const& noexcept SIV3D_LIFETIMEBOUND;

		const Array<TextLineGlyph>& glyphs() const&& = delete;

		/// @brief 本文や空行が省略されたかを返します。
		[[nodiscard]]
		bool isTruncated() const noexcept;

		/// @brief 有効な配置で、全文が幅・高さ・行数の上限内に収まったかを返します。
		[[nodiscard]]
		bool fits() const noexcept;

		/// @brief 省略した原文の範囲を返します。全文を表示した場合は原文末尾の空範囲です。
		[[nodiscard]]
		TextRange omittedRange() const noexcept;

		/// @brief 配置領域の幅（ピクセル）を返します。縦書きでは列間を含みます。
		[[nodiscard]]
		double width() const noexcept;

		/// @brief 配置領域の高さ（ピクセル）を返します。横書きでは行間を含みます。
		[[nodiscard]]
		double height() const noexcept;

		/// @brief 配置領域を返します。字形のはみ出しは含みません。
		/// @param pos 配置領域の左上
		[[nodiscard]]
		RectF region(Vec2 pos = Vec2{ 0, 0 }) const noexcept;

		/// @brief 指定位置での描画と位置判定に使うビューを返します。
		/// @param origin 配置領域の左上
		/// @return 元の配置を参照する PlacedTextLayout。配置の複製や再計算は行いません。
		/// @remark 元の TextLayout が存続する間だけ使えます。再配置後は新しい配置を参照します。
		/// @code
		/// const auto placed = layout(Vec2{ 40, 60 });
		/// const auto hit = placed.hitTest(Cursor::PosF());
		/// placed.draw();
		/// @endcode
		[[nodiscard]]
		PlacedTextLayout operator ()(Vec2 origin) const& noexcept SIV3D_LIFETIMEBOUND;

		PlacedTextLayout operator ()(Vec2 origin) const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	原文位置と書記素数 / hitTest / caretRect
		//
		////////////////////////////////////////////////////////////////

		/// @brief 原文の先頭から指定した個数の書記素を進んだ位置を返します。
		/// @param count 挿入画像と CRLF をそれぞれ 1 個と数え、非表示部分も含む書記素数
		/// @return 0 なら原文先頭、それ以外は最後に数えた書記素の直後。原文末尾を超えません。
		[[nodiscard]]
		TextPosition positionAfterGraphemes(size_t count) const noexcept;

		/// @brief 指定位置までに終わる書記素の個数を返します。
		/// @param position 原文上の位置。書記素の途中ならその直前の境界、末尾を超えた場合は末尾として扱います。
		/// @remark 例えば `U"か\u3099X"` の原文位置 2 では 1 です。
		[[nodiscard]]
		size_t graphemeCountBefore(TextPosition position) const noexcept;

		/// @brief 点に近いキャレット位置と、点にある書記素や画像を調べます。
		/// @param pos 配置領域の左上を原点とする点
		/// @return 表示行がある場合は枠外でも最寄りの行の結果。それ以外は none
		/// @remark 行間では近い行を選びます。書記素の先頭側なら Downstream、末尾側なら Upstream を返します。
		/// 等距離なら末尾側を選びます。折り返し位置が変わっても、選んだ書記素の側にキャレットが残ります。
		/// 合字内の書記素境界は書体のキャレット位置を使い、利用できない場合は送り幅を等分します。
		/// 描画位置を反映した点を渡すには `layout(origin).hitTest(Cursor::PosF())` を使います。
		[[nodiscard]]
		Optional<TextHit> hitTest(Vec2 pos) const;

		/// @brief drawUntil() で表示する部分に限って点を調べます。
		/// @param pos 配置領域の左上を原点とする点
		/// @param until drawUntil() に渡す原文上の位置
		/// @return hitTest(pos) と同じ形式の結果。まだ表示していない部分は行外として扱い、spanIndex は none です。
		/// @code
		/// const auto end = layout.positionAfterGraphemes(count);
		/// const auto placed = layout(origin);
		/// placed.drawUntil(end);
		/// const auto hit = placed.hitTest(Cursor::PosF(), end);
		/// @endcode
		[[nodiscard]]
		Optional<TextHit> hitTest(Vec2 pos, TextPosition until) const;

		/// @brief 書記素境界に置くキャレットの矩形を返します。
		/// @param position 原文上の位置。自動改行の前後は TextPosition::affinity で選びます。
		/// @param width 境界から右（縦書きでは下）に伸ばす太さ（ピクセル）
		/// @return 配置領域の左上を原点とした行高（縦書きでは列幅）にわたる矩形。表示中の境界に対応しない場合または幅が 0 以下なら none
		/// @remark 省略された本文の先頭には省略記号の手前の位置が対応します。
		[[nodiscard]]
		Optional<RectF> caretRect(TextPosition position, double width = 1.0) const;

		////////////////////////////////////////////////////////////////
		//
		//	selectionRects / selectedText
		//
		////////////////////////////////////////////////////////////////

		/// @brief 選択範囲のうち表示された部分を覆う矩形を読み順に返します。
		/// @param range 原文上の範囲。逆順も指定できます。
		/// @return 配置領域の左上を原点とする矩形の配列。送りが 0 の部分、改行、生成した省略記号は含みません。
		/// @remark 範囲の両端を原文の長さに収め、空でなければ外側の書記素境界まで広げます。
		/// リサイズ後も原文上の範囲を保持して矩形を取り直せます。
		[[nodiscard]]
		Array<RectF> selectionRects(TextRange range) const;

		/// @brief 選択範囲の矩形で出力先を上書きします。
		/// @param range 原文上の範囲
		/// @param dst 矩形の格納先
		/// @see selectionRects(TextRange)
		void selectionRects(TextRange range, Array<RectF>& dst) const;

		/// @brief 選択した原文をコピー用の文字列に変換します。挿入した画像は代替文に置き換えます。
		/// @param range 原文上の範囲。selectionRects() と同じ規則で書記素境界にそろえます。
		/// @return 明示的な改行と非表示部分を含む原文上の文字列。自動改行と生成した省略記号は含みません。
		[[nodiscard]]
		String selectedText(TextRange range) const;

		////////////////////////////////////////////////////////////////
		//
		//	preload / draw / drawGraphemes / drawUntil
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在の配置を描くための字形画像を、代替書体と生成した省略記号も含めて準備します。
		/// @return 準備できた場合は true。無効な配置や画像生成・転送の失敗時は false
		/// @remark 初回描画の負荷を抑えたいときに使います。再配置で新たに必要になった字形は描画時にも準備されます。
		bool preload() const;

		/// @brief 配置した行を描画します。枠外の画素の切り抜きは行いません。
		/// @param pos 配置領域の左上
		/// @param color 本文色。アルファは全区間に乗算します。@ref text_span_color "区間の色指定"
		/// @return 描画できた場合は true。無効な配置や字形画像の準備に失敗した場合は false
		bool draw(Vec2 pos = Vec2{ 0, 0 }, const ColorF& color = Palette::White) const;

		/// @brief 配置を保って段落の文字全体に TextStyle を適用します。
		/// @param style 文字の描画効果。字間と行高倍率には構築時の TextLayoutOptions を使います。
		/// @param pos 配置領域の左上
		/// @param color 本文色。アルファは全区間に乗算します。
		/// @return draw() と同じ成否
		/// @see @ref prepared_text_style "配置済みの文字のスタイル"
		bool draw(const std::same_as<TextStyle> auto& style, Vec2 pos = Vec2{ 0, 0 }, const ColorF& color = Palette::White) const;

		/// @brief 配置と行末を保ったまま先頭から指定した書記素数までを描画します。
		/// @param graphemeCount 原文の先頭から数える書記素数。挿入画像と CRLF もそれぞれ 1 個です。
		/// @param pos 配置領域の左上
		/// @param color 本文色。アルファは全区間に乗算します。@ref text_span_color "区間の色指定"
		/// @return draw() と同じ成否
		/// @remark 合字は対応する最後の書記素に達したときにまとめて描きます。省略記号は省略部分に入ったときに描きます。
		/// 0 なら何も描かず、graphemes().size() 以上なら draw() と同じ表示になります。
		bool drawGraphemes(size_t graphemeCount, Vec2 pos = Vec2{ 0, 0 }, const ColorF& color = Palette::White) const;

		/// @brief 配置を保って指定した書記素数までの文字に TextStyle を適用して描画します。
		/// @see @ref prepared_text_style "配置済みの文字のスタイル"
		bool drawGraphemes(const std::same_as<TextStyle> auto& style, size_t graphemeCount, Vec2 pos = Vec2{ 0, 0 }, const ColorF& color = Palette::White) const;

		/// @brief 配置と行末を保ったまま先頭から原文の指定位置の手前までを描画します。
		/// @param until 原文上の位置。折り返し位置でのキャレットの向きは表示に影響しません。
		/// @param pos 配置領域の左上
		/// @param color 本文色。アルファは全区間に乗算します。@ref text_span_color "区間の色指定"
		/// @return draw() と同じ成否
		/// @remark `drawGraphemes(graphemeCountBefore(until), pos, color)` と同じ表示です。
		bool drawUntil(TextPosition until, Vec2 pos = Vec2{ 0, 0 }, const ColorF& color = Palette::White) const;

		/// @brief 配置を保って原文の until の手前までの文字に TextStyle を適用して描画します。
		/// @see @ref prepared_text_style "配置済みの文字のスタイル"
		bool drawUntil(const std::same_as<TextStyle> auto& style, TextPosition until, Vec2 pos = Vec2{ 0, 0 }, const ColorF& color = Palette::White) const;

	private:

		friend struct detail::LabelLayout;
		friend class PlacedTextLayout;

		struct Prepared;

		std::shared_ptr<const Prepared> m_prepared;

		Array<TextLayoutLine> m_lines;
		Array<TextLineRun> m_runs;
		Array<TextLineGlyph> m_glyphs;
		TextLayoutConstraints m_constraints;
		double m_width = 0;
		double m_height = 0;
		bool m_truncated = false;

		void init(const Font& font, StringView text, Array<TextSpan> spans, const TextLayoutOptions& options);

		bool arrange(const TextLayoutConstraints& limits);

		bool drawImpl(Vec2 pos, const ColorF& color, const TextStyle* style) const;

		bool drawGraphemesImpl(size_t graphemeCount, Vec2 pos, const ColorF& color, const TextStyle* style) const;

		void selectionRectsAt(TextRange range, Array<RectF>& dst, Vec2 origin) const;
	};

	/// @brief TextLayout の描画位置を指定し、同じ座標系で点の判定や矩形の取得を行うビュー
	/// @remark `layout(origin)` で作成します。描画位置や配置が変わったら、取得済みの矩形は取り直してください。
	/// 原文の範囲やキャレットの位置は元の TextLayout と共通です。
	class PlacedTextLayout
	{
	public:

		/// @brief 描画位置を反映した配置領域を返します。
		/// @see TextLayout::region()
		[[nodiscard]]
		RectF region() const noexcept;

		/// @brief 描画位置と同じ座標系の点に近いキャレット位置と、点にある要素を調べます。
		/// @see TextLayout::hitTest(Vec2)
		[[nodiscard]]
		Optional<TextHit> hitTest(Vec2 pos) const;

		/// @brief drawUntil() で表示する部分に限って、描画位置と同じ座標系の点を調べます。
		/// @see TextLayout::hitTest(Vec2, TextPosition)
		[[nodiscard]]
		Optional<TextHit> hitTest(Vec2 pos, TextPosition until) const;

		/// @brief 描画位置を反映したキャレットの矩形を返します。
		/// @see TextLayout::caretRect()
		[[nodiscard]]
		Optional<RectF> caretRect(TextPosition position, double width = 1.0) const;

		/// @brief 描画位置を反映した選択範囲の矩形を返します。
		/// @see TextLayout::selectionRects(TextRange)
		[[nodiscard]]
		Array<RectF> selectionRects(TextRange range) const;

		/// @brief 描画位置を反映した選択範囲の矩形で出力先を上書きします。
		/// @see TextLayout::selectionRects(TextRange, Array<RectF>&)
		void selectionRects(TextRange range, Array<RectF>& dst) const;

		/// @brief 指定位置に配置した行を描画します。
		/// @see TextLayout::draw()
		bool draw(const ColorF& color = Palette::White) const;

		/// @brief 指定位置で TextStyle を適用して描画します。
		/// @see TextLayout::draw()
		bool draw(const std::same_as<TextStyle> auto& style, const ColorF& color = Palette::White) const;

		/// @brief 指定位置で先頭から指定した書記素数までを描画します。
		/// @see TextLayout::drawGraphemes()
		bool drawGraphemes(size_t graphemeCount, const ColorF& color = Palette::White) const;

		/// @brief 指定位置で TextStyle を適用して描画します。
		/// @see TextLayout::drawGraphemes()
		bool drawGraphemes(const std::same_as<TextStyle> auto& style, size_t graphemeCount, const ColorF& color = Palette::White) const;

		/// @brief 指定位置で先頭から原文上の until の手前までを描画します。
		/// @see TextLayout::drawUntil()
		bool drawUntil(TextPosition until, const ColorF& color = Palette::White) const;

		/// @brief 指定位置で TextStyle を適用して描画します。
		/// @see TextLayout::drawUntil()
		bool drawUntil(const std::same_as<TextStyle> auto& style, TextPosition until, const ColorF& color = Palette::White) const;

	private:

		friend class TextLayout;

		PlacedTextLayout(const TextLayout& layout SIV3D_LIFETIMEBOUND, Vec2 origin) noexcept;

		const TextLayout* m_layout;

		Vec2 m_origin;
	};
}

# include "detail/TextLayout.ipp"

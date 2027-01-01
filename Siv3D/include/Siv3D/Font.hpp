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
# include "AssetHandle.hpp"
# include "FontMethod.hpp"
# include "FontOptions.hpp"
# include "ReadingDirection.hpp"
# include "GlyphIndex.hpp"
# include "GlyphInfo.hpp"
# include "Glyph.hpp"
# include "OutlineGlyph.hpp"
# include "PolygonGlyph.hpp"
# include "MeshGlyph.hpp"
# include "BitmapGlyph.hpp"
# include "MSDFGlyph.hpp"
# include "ResolvedGlyph.hpp"
# include "PredefinedYesNo.hpp"
# include "Typeface.hpp"
# include "TextStyle.hpp"

namespace s3d
{
	struct FontFaceProperties;
	struct DrawableText;
	class RichText;
	class DrawableRichText;
	class PixelShader;

	////////////////////////////////////////////////////////////////
	//
	//	GlyphOptions
	//
	////////////////////////////////////////////////////////////////

	/// @brief 文字列からグリフを取得する際の設定です。
	struct GlyphOptions
	{
		/// @brief テキストの読み方向
		ReadingDirection direction = ReadingDirection::LeftToRight;

		/// @brief 任意合字を使うか。無効にしても表記に必要な連結は維持します。
		EnableLigatures ligatures = EnableLigatures::Yes;
	};

	////////////////////////////////////////////////////////////////
	//
	//	Font
	//
	////////////////////////////////////////////////////////////////

	/// @brief フォント
	/// @remark 単体のグリフを取得・生成するときは代替書体を使いません。横書きの左から右への char32 指定は
	/// 文字に直接対応する字形を使います。合字や異体字セレクタを含む文字は StringView で指定します。
	/// @remark 欠字や単一のグリフにならない文字列はインデックス 0 の欠字用グリフになります。
	/// 空のフォントや範囲外のインデックスでは空のグリフを返します。描く部分のない空白でも送りは保持されます。
	/// @remark MSDF フォントの `bufferThickness` は、基本サイズで各グリフの周囲に確保する余白です（既定は各辺 2 ピクセル）。
	/// 太い輪郭や影、外光を描く場合は、外側の輪郭、影の移動量、ぼかしや外光の半径が収まる余白を作成時に指定します。
	/// 例えば基本サイズ 60、外側の輪郭 4%、下向きの影 5% なら、`Font{ FontMethod::MSDF, 60, 8 }` が目安です。
	/// @remark 余白を広げるとグリフの生成時間、キャッシュの使用量、文字ごとの描画面積が増えます。
	/// 見出し用と本文用のフォントを使い分ける場合は、太い輪郭を描く見出し用だけ余白を広げます。
	class Font : public AssetHandle<Font>
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デフォルトコンストラクタ
		[[nodiscard]]
		Font();

		/// @brief フォントを作成します。
		/// @param baseSize 基本サイズ
		/// @param typeface 標準同梱フォントの種類
		/// @param options フォントのオプション
		[[nodiscard]]
		explicit Font(int32 baseSize, Typeface typeface = Typeface::Regular, const FontOptions& options = {});

		/// @brief フォントを作成します。
		/// @param fontMethod フォントのレンダリング方式
		/// @param baseSize 基本サイズ
		/// @param typeface 標準同梱フォントの種類
		/// @param options フォントのオプション
		[[nodiscard]]
		Font(FontMethod fontMethod, int32 baseSize, Typeface typeface = Typeface::Regular, const FontOptions& options = {});

		/// @brief フォントを作成します。
		/// @param fontMethod フォントのレンダリング方式
		/// @param baseSize 基本サイズ
		/// @param bufferThickness 基本サイズでグリフの各辺に確保する余白（ピクセル）
		/// @param typeface 標準同梱フォントの種類
		/// @param options フォントのオプション
		[[nodiscard]]
		Font(FontMethod fontMethod, int32 baseSize, int32 bufferThickness, Typeface typeface = Typeface::Regular, const FontOptions& options = {});

		/// @brief フォントを作成します。
		/// @param baseSize 基本サイズ
		/// @param path フォントファイルのパス
		/// @param options フォントのオプション
		[[nodiscard]]
		Font(int32 baseSize, FilePathView path, const FontOptions& options = {});

		/// @brief フォントを作成します。
		/// @param fontMethod フォントのレンダリング方式
		/// @param baseSize 基本サイズ
		/// @param path フォントファイルのパス
		/// @param options フォントのオプション
		[[nodiscard]]
		Font(FontMethod fontMethod, int32 baseSize, FilePathView path, const FontOptions& options = {});

		/// @brief フォントを作成します。
		/// @param fontMethod フォントのレンダリング方式
		/// @param baseSize 基本サイズ
		/// @param bufferThickness 基本サイズでグリフの各辺に確保する余白（ピクセル）
		/// @param path フォントファイルのパス
		/// @param options フォントのオプション
		[[nodiscard]]
		Font(FontMethod fontMethod, int32 baseSize, int32 bufferThickness, FilePathView path, const FontOptions& options = {});

		/// @brief フォントを作成します。
		/// @param baseSize 基本サイズ
		/// @param reader Reader オブジェクト
		/// @param options フォントのオプション
		[[nodiscard]]
		Font(int32 baseSize, std::unique_ptr<IReader> reader, const FontOptions& options = {});

		/// @brief フォントを作成します。
		/// @param fontMethod フォントのレンダリング方式
		/// @param baseSize 基本サイズ
		/// @param reader Reader オブジェクト
		/// @param options フォントのオプション
		[[nodiscard]]
		Font(FontMethod fontMethod, int32 baseSize, std::unique_ptr<IReader> reader, const FontOptions& options = {});

		/// @brief フォントを作成します。
		/// @param fontMethod フォントのレンダリング方式
		/// @param baseSize 基本サイズ
		/// @param bufferThickness 基本サイズでグリフの各辺に確保する余白（ピクセル）
		/// @param reader Reader オブジェクト
		/// @param options フォントのオプション
		[[nodiscard]]
		Font(FontMethod fontMethod, int32 baseSize, int32 bufferThickness, std::unique_ptr<IReader> reader, const FontOptions& options = {});

		/// @brief フォントを作成します。
		/// @tparam Reader Reader オブジェクトの型
		/// @param baseSize 基本サイズ
		/// @param reader Reader オブジェクト
		/// @param options フォントのオプション
		template <ReaderObject Reader>
		[[nodiscard]]
		Font(int32 baseSize, Reader&& reader, const FontOptions& options = {});

		/// @brief フォントを作成します。
		/// @tparam Reader Reader オブジェクトの型
		/// @param fontMethod フォントのレンダリング方式
		/// @param baseSize 基本サイズ
		/// @param reader Reader オブジェクト
		/// @param options フォントのオプション
		template <ReaderObject Reader>
		[[nodiscard]]
		Font(FontMethod fontMethod, int32 baseSize, Reader&& reader, const FontOptions& options = {});

		/// @brief フォントを作成します。
		/// @tparam Reader Reader オブジェクトの型
		/// @param fontMethod フォントのレンダリング方式
		/// @param baseSize 基本サイズ
		/// @param bufferThickness 基本サイズでグリフの各辺に確保する余白（ピクセル）
		/// @param reader Reader オブジェクト
		/// @param options フォントのオプション
		template <ReaderObject Reader>
		[[nodiscard]]
		Font(FontMethod fontMethod, int32 baseSize, int32 bufferThickness, Reader&& reader, const FontOptions& options = {});

		////////////////////////////////////////////////////////////////
		//
		//	(destructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デストラクタ
		virtual ~Font();

		////////////////////////////////////////////////////////////////
		//
		//	addFallback
		//
		////////////////////////////////////////////////////////////////

		/// @brief フォールバックフォントを追加します。
		/// @param font フォールバックとして追加するフォント
		/// @return 追加した場合は true、いずれかが空、同じフォントを登録済み、または自身を含む循環が生じる場合は変更せず false
		/// @remark 同じフォントのコピーは登録内容を共有します。直接追加したフォントを保持し、文字列のグリフを解決するときに登録順に使用します。
		/// 追加したフォントのフォールバック先も使う場合は、そのフォントも直接追加してください。
		/// @see getResolvedGlyphs()
		bool addFallback(const Font& font) const;

		////////////////////////////////////////////////////////////////
		//
		//	baseSize
		//
		////////////////////////////////////////////////////////////////

		/// @brief フォトの基本サイズを返します。
		/// @return フォントの基本サイズ
		[[nodiscard]]
		int32 baseSize() const;

		////////////////////////////////////////////////////////////////
		//
		//	method
		//
		////////////////////////////////////////////////////////////////

		/// @brief フォントのレンダリング方式を返します。
		/// @return フォントのレンダリング方式
		[[nodiscard]]
		FontMethod method() const;

		////////////////////////////////////////////////////////////////
		//
		//	options
		//
		////////////////////////////////////////////////////////////////
		
		/// @brief フォントのオプションを返します。
		/// @return フォントのオプション
		[[nodiscard]]
		const FontOptions& options() const;

		////////////////////////////////////////////////////////////////
		//
		//	properties
		//
		////////////////////////////////////////////////////////////////

		/// @brief フォントのプロパティを返します。
		/// @return フォントのプロパティ
		[[nodiscard]]
		const FontFaceProperties& properties() const;

		////////////////////////////////////////////////////////////////
		//
		//	familyName
		//
		////////////////////////////////////////////////////////////////

		/// @brief フォントのファミリー名を返します。
		/// @return フォントのファミリー名
		[[nodiscard]]
		const String& familyName() const;

		////////////////////////////////////////////////////////////////
		//
		//	styleName
		//
		////////////////////////////////////////////////////////////////

		/// @brief フォントのスタイル名を返します。
		/// @return フォントのスタイル名
		[[nodiscard]]
		const String& styleName() const;

		////////////////////////////////////////////////////////////////
		//
		//	postscriptName
		//
		////////////////////////////////////////////////////////////////

		/// @brief フォントのポストスクリプト名を返します。
		/// @return フォントのポストスクリプト名
		[[nodiscard]]
		const String& postscriptName() const;

		////////////////////////////////////////////////////////////////
		//
		//	version
		//
		////////////////////////////////////////////////////////////////

		/// @brief フォントのバージョンを返します。
		/// @return フォントのバージョン
		[[nodiscard]]
		const String& version() const;

		////////////////////////////////////////////////////////////////
		//
		//	hasColor
		//
		////////////////////////////////////////////////////////////////

		/// @brief カラーグリフであるかを返します。
		/// @return カラーグリフである場合 true, それ以外の場合は false
		[[nodiscard]]
		bool hasColor() const;

		////////////////////////////////////////////////////////////////
		//
		//	hasGlyphNames
		//
		////////////////////////////////////////////////////////////////

		/// @brief グリフ名を持つかを返します。
		/// @return グリフ名を持つ場合 true, それ以外の場合は false
		[[nodiscard]]
		bool hasGlyphNames() const;

		////////////////////////////////////////////////////////////////
		//
		//	ascender
		//
		////////////////////////////////////////////////////////////////

		/// @brief アセンダーの高さ（ピクセル）を返します。
		/// @return アセンダーの高さ（ピクセル）
		[[nodiscard]]
		double ascender() const;

		////////////////////////////////////////////////////////////////
		//
		//	descender
		//
		////////////////////////////////////////////////////////////////

		/// @brief ディセンダーの高さ（ピクセル）を返します。
		/// @return ディセンダーの高さ（ピクセル）
		[[nodiscard]]
		double descender() const;

		////////////////////////////////////////////////////////////////
		//
		//	capHeight
		//
		////////////////////////////////////////////////////////////////

		/// @brief ベースラインから英大文字の上端までの基準の高さを返します。
		/// @return 基本サイズでの高さ（ピクセル）。取得できない場合は 0。
		/// @remark 書体の大文字高がない場合は同じ書体の H の上端を使います。縁取りや影は含みません。
		[[nodiscard]]
		double capHeight() const;

		/// @brief 指定したフォントサイズでの英大文字の高さを返します。
		/// @param size フォントサイズ
		/// @return capHeight() を指定サイズに比例させた高さ（ピクセル）
		/// @remark 大文字の中央を y に合わせるには、ベースラインを y + capHeight(size) / 2 に置きます。
		[[nodiscard]]
		double capHeight(double size) const;

		////////////////////////////////////////////////////////////////
		//
		//	height
		//
		////////////////////////////////////////////////////////////////

		/// @brief フォントの高さ（ピクセル）を返します。
		/// @remark `ascender() + descender()` と一致します。
		/// @return フォントの高さ（ピクセル）
		[[nodiscard]]
		double height() const;

		/// @brief 指定したフォントサイズでテキストを描画するときのフォントの高さ（ピクセル）を返します。
		/// @param size フォントサイズ
		/// @return フォントの高さ（ピクセル）
		[[nodiscard]]
		double height(double size) const;

		////////////////////////////////////////////////////////////////
		//
		//	spaceXAdvance
		//
		////////////////////////////////////////////////////////////////

		/// @brief 水平方向のスペースの幅を返します。
		/// @return 水平方向のスペースの幅
		[[nodiscard]]
		double spaceXAdvance() const;

		////////////////////////////////////////////////////////////////
		//
		//	spaceYAdvance
		//
		////////////////////////////////////////////////////////////////

		/// @brief 垂直方向のスペースの幅を返します。
		/// @return 垂直方向のスペースの幅
		[[nodiscard]]
		double spaceYAdvance() const;

		////////////////////////////////////////////////////////////////
		//
		//	tabSize
		//
		////////////////////////////////////////////////////////////////

		/// @brief タブ位置の間隔をスペースの個数で返します。
		/// @return 設定した個数（既定値は 8）
		/// @see setTabSize()
		[[nodiscard]]
		int32 tabSize() const;

		////////////////////////////////////////////////////////////////
		//
		//	setTabSize
		//
		////////////////////////////////////////////////////////////////

		/// @brief タブ位置の間隔をスペースの個数で設定します。
		/// @param tabSize スペースの個数。0 ～ 32767 の範囲に収めます。
		/// @return *this
		/// @remark タブ（`\t`）は行頭を基準に次のタブ位置まで進みます。0 に設定するとタブの送りは 0 になります。
		const Font& setTabSize(int32 tabSize) const;

		////////////////////////////////////////////////////////////////
		//
		//	getBufferThickness
		//
		////////////////////////////////////////////////////////////////

		/// @brief グリフの余白の設定を返します。
		/// @return 基本サイズでグリフの各辺に確保する余白（ピクセル）
		[[nodiscard]]
		int32 getBufferThickness() const;

		////////////////////////////////////////////////////////////////
		//
		//	setBufferThickness
		//
		////////////////////////////////////////////////////////////////

		/// @brief グリフの余白を設定します。
		/// @param thickness 基本サイズでグリフの各辺に確保する余白（ピクセル）。負の値は 0 として扱います。
		/// @return *this
		/// @remark すでにキャッシュされたグリフの余白は変わりません。
		const Font& setBufferThickness(int32 thickness) const;

		////////////////////////////////////////////////////////////////
		//
		//	glyphCount
		//
		////////////////////////////////////////////////////////////////

		/// @brief フォントが持つグリフの数を返します。
		/// @return フォントが持つグリフの数。
		[[nodiscard]]
		uint32 glyphCount() const;

		////////////////////////////////////////////////////////////////
		//
		//	hasGlyph
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した文字のグリフを持つかを返します。
		/// @param codePoint 文字
		/// @param readingDirection テキストの方向
		/// @return グリフを持つ場合 true, それ以外の場合は false
		[[nodiscard]]
		bool hasGlyph(char32 codePoint, ReadingDirection readingDirection = ReadingDirection::LeftToRight) const;

		/// @brief 指定した文字列がこのフォントの単一のグリフになるかを返します。
		/// @param ch 文字列
		/// @param readingDirection テキストの方向
		/// @return 代替書体を使わず、欠字でない 1 つのグリフになる場合 true
		/// @remark 画面上で 1 文字に見えても、複数のグリフで描く場合は false になります。
		/// 代替書体を含めたグリフの対応は getResolvedGlyphs() で調べられます。
		[[nodiscard]]
		bool hasGlyph(StringView ch, ReadingDirection readingDirection = ReadingDirection::LeftToRight) const;

		////////////////////////////////////////////////////////////////
		//
		//	getGlyphIndex
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した文字の、このフォント内でのグリフインデックスを返します。
		/// @param codePoint 文字
		/// @param readingDirection テキストの方向
		/// @return このフォント内でのグリフインデックス
		[[nodiscard]]
		GlyphIndex getGlyphIndex(char32 codePoint, ReadingDirection readingDirection = ReadingDirection::LeftToRight) const;

		/// @brief 指定した文字の、このフォント内でのグリフインデックスを返します。
		/// @param ch 文字
		/// @param readingDirection テキストの方向
		/// @return このフォント内でのグリフインデックス。欠字、空文字列、複数のグリフになる場合は 0
		[[nodiscard]]
		GlyphIndex getGlyphIndex(StringView ch, ReadingDirection readingDirection = ReadingDirection::LeftToRight) const;

		////////////////////////////////////////////////////////////////
		//
		//	getGlyphName
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した文字のグリフ名を返します。
		/// @param codePoint 文字
		/// @param readingDirection テキストの方向
		/// @return グリフ名
		[[nodiscard]]
		String getGlyphName(char32 codePoint, ReadingDirection readingDirection = ReadingDirection::LeftToRight) const;

		/// @brief 指定した文字のグリフ名を返します。
		/// @param ch 文字
		/// @param readingDirection テキストの方向
		/// @return グリフ名
		[[nodiscard]]
		String getGlyphName(StringView ch, ReadingDirection readingDirection = ReadingDirection::LeftToRight) const;

		////////////////////////////////////////////////////////////////
		//
		//	getGlyphNameByGlyphIndex
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したグリフのグリフ名を返します。
		/// @param glyphIndex グリフインデックス
		/// @return グリフ名
		[[nodiscard]]
		String getGlyphNameByGlyphIndex(GlyphIndex glyphIndex) const;

		////////////////////////////////////////////////////////////////
		//
		//	getXAdvance
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した文字のグリフの水平方向のアドバンス幅を返します。
		/// @param codePoint 文字
		/// @param readingDirection テキストの方向
		/// @return 水平方向のアドバンス幅
		[[nodiscard]]
		double getXAdvance(char32 codePoint, ReadingDirection readingDirection = ReadingDirection::LeftToRight) const;

		/// @brief 指定した文字のグリフの水平方向のアドバンス幅を返します。
		/// @param ch 文字
		/// @param readingDirection テキストの方向
		/// @return 水平方向のアドバンス幅。空文字列は 0、複数のグリフになる場合は欠字の送り
		[[nodiscard]]
		double getXAdvance(StringView ch, ReadingDirection readingDirection = ReadingDirection::LeftToRight) const;

		////////////////////////////////////////////////////////////////
		//
		//	getXAdvanceByGlyphIndex
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したグリフの水平方向のアドバンス幅を返します。
		/// @param glyphIndex グリフインデックス
		/// @return 水平方向のアドバンス幅
		[[nodiscard]]
		double getXAdvanceByGlyphIndex(GlyphIndex glyphIndex) const;

		////////////////////////////////////////////////////////////////
		//
		//	getYAdvance
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した文字のグリフの垂直方向のアドバンス幅を返します。
		/// @param codePoint 文字
		/// @return 垂直方向のアドバンス幅
		[[nodiscard]]
		double getYAdvance(char32 codePoint) const;

		/// @brief 指定した文字のグリフの垂直方向のアドバンス幅を返します。
		/// @param ch 文字
		/// @return 垂直方向のアドバンス幅。空文字列は 0、複数のグリフになる場合は欠字の送り
		[[nodiscard]]
		double getYAdvance(StringView ch) const;

		////////////////////////////////////////////////////////////////
		//
		//	getYAdvanceByGlyphIndex
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したグリフの垂直方向のアドバンス幅を返します。
		/// @param glyphIndex グリフインデックス
		/// @return 垂直方向のアドバンス幅
		[[nodiscard]]
		double getYAdvanceByGlyphIndex(GlyphIndex glyphIndex) const;

		////////////////////////////////////////////////////////////////
		//
		//	getResolvedGlyphs
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列を表示するグリフと、そのグリフを持つフォントを調べます。
		/// @param s 文字列
		/// @param options 読み方向と任意合字の設定
		/// @param enableFontFallback フォントのフォールバックを有効にするか
		/// @return 表示順のグリフと原文範囲の配列。空文字列または解決処理に失敗した場合は空の配列
		/// @remark 同じ設定の DrawableText::resolvedGlyphs() と同じ順です。右から左に読む場合も改行で区切った行の順序を保ちます。
		/// タブや改行などの制御文字には UTF-32 の要素ごとにグリフインデックス 0 の項目を割り当てます。
		/// @remark 同じ文字列を描画する場合、ラベルから resolvedGlyphs() を取得すれば解決結果を再利用できます。
		/// @remark フォールバックを有効にすると、結合文字など同じクラスタのグリフをまとめて代替します。
		/// 右から左に読むアラビア文字などで欠字があるときは、連結する範囲全体を描ける最初の候補を優先します。
		/// 全体を描ける候補がない場合も、欠字を含む複数のクラスタを代替先で 1 つの合字などにまとめられるときは、そのまとまりを優先します。
		/// 残りはクラスタ単位で代替し、解決できないクラスタは元のフォントの欠字を残します。
		[[nodiscard]]
		Array<ResolvedGlyph> getResolvedGlyphs(StringView s, GlyphOptions options = {}, EnableFontFallback enableFontFallback = EnableFontFallback::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	getGlyphFont
		//
		////////////////////////////////////////////////////////////////

		/// @brief グリフの担当書体を返します。
		/// @param glyph このフォントの getResolvedGlyphs() またはこのフォントで作成したラベルの resolvedGlyphs() の要素
		/// @return `glyph.fontIndex` が 0 ならこのフォント、登録済みの番号ならその代替書体、範囲外なら空のフォント
		/// @remark グリフの番号は書体ごとに異なります。`font.getGlyphFont(g).getGlyphByGlyphIndex(g.glyphIndex)` のように使います。
		[[nodiscard]]
		Font getGlyphFont(const ResolvedGlyph& glyph) const;

		////////////////////////////////////////////////////////////////
		//
		//	generateOutlineGlyph
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した文字のアウトライングリフを返します。
		/// @param codePoint 文字
		/// @param closeRing 頂点配列の終点を始点と重ねるか
		/// @param readingDirection テキストの方向
		/// @return アウトライングリフ
		[[nodiscard]]
		OutlineGlyph generateOutlineGlyph(char32 codePoint, CloseRing closeRing = CloseRing::No, ReadingDirection readingDirection = ReadingDirection::LeftToRight) const;

		/// @brief 指定した文字のアウトライングリフを返します。
		/// @param ch 文字
		/// @param closeRing 頂点配列の終点を始点と重ねるか
		/// @param readingDirection テキストの方向
		/// @return アウトライングリフ
		[[nodiscard]]
		OutlineGlyph generateOutlineGlyph(StringView ch, CloseRing closeRing = CloseRing::No, ReadingDirection readingDirection = ReadingDirection::LeftToRight) const;

		////////////////////////////////////////////////////////////////
		//
		//	generateOutlineGlyphByGlyphIndex
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したグリフのアウトライングリフを返します。
		/// @param glyphIndex グリフインデックス
		/// @param closeRing 頂点配列の終点を始点と重ねるか
		/// @param readingDirection テキストの方向
		/// @return アウトライングリフ
		[[nodiscard]]
		OutlineGlyph generateOutlineGlyphByGlyphIndex(GlyphIndex glyphIndex, CloseRing closeRing = CloseRing::No, ReadingDirection readingDirection = ReadingDirection::LeftToRight) const;

		////////////////////////////////////////////////////////////////
		//
		//	generateOutlineGlyphs
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した文字列のアウトライングリフの配列を返します。
		/// @param s 文字列
		/// @param closeRing 頂点配列の終点を始点と重ねるか
		/// @param options 読み方向と任意合字の設定
		/// @return 各グリフを担当するフォントの基本サイズで生成したアウトライングリフの配列
		/// @remark getResolvedGlyphs() と同じ順で、制御文字の項目は空になります。
		[[nodiscard]]
		Array<OutlineGlyph> generateOutlineGlyphs(StringView s, CloseRing closeRing = CloseRing::No, GlyphOptions options = {}) const;

		////////////////////////////////////////////////////////////////
		//
		//	generatePolygonGlyph
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した文字のポリゴングリフを返します。
		/// @param codePoint 文字
		/// @param readingDirection テキストの方向
		/// @return ポリゴングリフ
		[[nodiscard]]
		PolygonGlyph generatePolygonGlyph(char32 codePoint, ReadingDirection readingDirection = ReadingDirection::LeftToRight) const;

		/// @brief 指定した文字のポリゴングリフを返します。
		/// @param ch 文字
		/// @param readingDirection テキストの方向
		/// @return ポリゴングリフ
		[[nodiscard]]
		PolygonGlyph generatePolygonGlyph(StringView ch, ReadingDirection readingDirection = ReadingDirection::LeftToRight) const;

		////////////////////////////////////////////////////////////////
		//
		//	generatePolygonGlyphByGlyphIndex
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したグリフのポリゴングリフを返します。
		/// @param glyphIndex グリフインデックス
		/// @param readingDirection テキストの方向
		/// @return ポリゴングリフ
		[[nodiscard]]
		PolygonGlyph generatePolygonGlyphByGlyphIndex(GlyphIndex glyphIndex, ReadingDirection readingDirection = ReadingDirection::LeftToRight) const;

		////////////////////////////////////////////////////////////////
		//
		//	generatePolygonGlyphs
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した文字列のポリゴングリフの配列を返します。
		/// @param s 文字列
		/// @param options 読み方向と任意合字の設定
		/// @return 各グリフを担当するフォントの基本サイズで生成したポリゴングリフの配列
		/// @remark getResolvedGlyphs() と同じ順で、制御文字の項目は空になります。
		[[nodiscard]]
		Array<PolygonGlyph> generatePolygonGlyphs(StringView s, GlyphOptions options = {}) const;

		////////////////////////////////////////////////////////////////
		//
		//	generateMeshGlyph
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した文字の立体グリフを作成します。
		/// @param codePoint 文字
		/// @param depth フォントの基本サイズと同じ単位で指定する厚み
		/// @param readingDirection テキストの方向
		/// @return 立体グリフ。輪郭がない場合や厚みが 0 以下の場合も、取得できた寸法と送りを保持し、メッシュは空になります。
		/// @remark 同じ字形で厚みを変えたり側面の平滑化を調整したりする場合、generatePolygonGlyph() の結果を保持して PolygonGlyph::toMeshGlyph() を使うと、輪郭の生成と三角形分割を再利用できます。
		/// @see PolygonGlyph::toMeshGlyph()
		[[nodiscard]]
		MeshGlyph generateMeshGlyph(char32 codePoint, double depth, ReadingDirection readingDirection = ReadingDirection::LeftToRight) const;

		/// @brief 指定した文字の立体グリフを作成します。
		/// @param ch 文字
		/// @param depth フォントの基本サイズと同じ単位で指定する厚み
		/// @param readingDirection テキストの方向
		/// @return 立体グリフ。押し出せない場合はメッシュが空になります。
		/// @see PolygonGlyph::toMeshGlyph()
		[[nodiscard]]
		MeshGlyph generateMeshGlyph(StringView ch, double depth, ReadingDirection readingDirection = ReadingDirection::LeftToRight) const;

		////////////////////////////////////////////////////////////////
		//
		//	generateMeshGlyphByGlyphIndex
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したグリフインデックスから立体グリフを作成します。
		/// @param glyphIndex グリフインデックス
		/// @param depth フォントの基本サイズと同じ単位で指定する厚み
		/// @param readingDirection テキストの方向
		/// @return 立体グリフ。押し出せない場合はメッシュが空になります。
		/// @see PolygonGlyph::toMeshGlyph()
		[[nodiscard]]
		MeshGlyph generateMeshGlyphByGlyphIndex(GlyphIndex glyphIndex, double depth, ReadingDirection readingDirection = ReadingDirection::LeftToRight) const;

		////////////////////////////////////////////////////////////////
		//
		//	generateMeshGlyphs
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列から 1 グリフずつ独立した立体グリフを作成します。
		/// @param s 文字列
		/// @param depth 全グリフに共通の厚み
		/// @param options 読み方向と任意合字の設定
		/// @return 各グリフを担当するフォントの基本サイズで生成した立体グリフの配列
		/// @remark getResolvedGlyphs() と同じ順で、制御文字の項目は空になります。文字列内の配置は反映しません。
		/// @see PolygonGlyph::toMeshGlyph()
		[[nodiscard]]
		Array<MeshGlyph> generateMeshGlyphs(StringView s, double depth, GlyphOptions options = {}) const;

		////////////////////////////////////////////////////////////////
		//
		//	generateBitmapGlyph
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した文字のビットマップグリフを返します。
		/// @param codePoint 文字
		/// @param readingDirection テキストの方向
		/// @return ビットマップグリフ
		[[nodiscard]]
		BitmapGlyph generateBitmapGlyph(char32 codePoint, ReadingDirection readingDirection = ReadingDirection::LeftToRight) const;

		/// @brief 指定した文字のビットマップグリフを返します。
		/// @param ch 文字
		/// @param readingDirection テキストの方向
		/// @return ビットマップグリフ
		[[nodiscard]]
		BitmapGlyph generateBitmapGlyph(StringView ch, ReadingDirection readingDirection = ReadingDirection::LeftToRight) const;

		////////////////////////////////////////////////////////////////
		//
		//	generateBitmapGlyphByGlyphIndex
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したグリフのビットマップグリフを返します。
		/// @param glyphIndex グリフインデックス
		/// @param readingDirection テキストの方向
		/// @return ビットマップグリフ
		[[nodiscard]]
		BitmapGlyph generateBitmapGlyphByGlyphIndex(GlyphIndex glyphIndex, ReadingDirection readingDirection = ReadingDirection::LeftToRight) const;

		////////////////////////////////////////////////////////////////
		//
		//	generateMSDFGlyph
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した文字の MSDF グリフを返します。
		/// @param codePoint 文字
		/// @param readingDirection テキストの方向
		/// @return MSDF グリフ
		[[nodiscard]]
		MSDFGlyph generateMSDFGlyph(char32 codePoint, ReadingDirection readingDirection = ReadingDirection::LeftToRight) const;

		/// @brief 指定した文字の MSDF グリフを返します。
		/// @param ch 文字
		/// @param readingDirection テキストの方向
		/// @return MSDF グリフ
		[[nodiscard]]
		MSDFGlyph generateMSDFGlyph(StringView ch, ReadingDirection readingDirection = ReadingDirection::LeftToRight) const;

		////////////////////////////////////////////////////////////////
		//
		//	generateMSDFGlyphByGlyphIndex
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したグリフの MSDF グリフを返します。
		/// @param glyphIndex グリフインデックス
		/// @param readingDirection テキストの方向
		/// @return MSDF グリフ
		[[nodiscard]]
		MSDFGlyph generateMSDFGlyphByGlyphIndex(GlyphIndex glyphIndex, ReadingDirection readingDirection = ReadingDirection::LeftToRight) const;

		////////////////////////////////////////////////////////////////
		//
		//	preload
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した文字列のグリフをキャッシュします。
		/// @param chars 文字列
		/// @param options 読み方向と任意合字の設定
		/// @return キャッシュに成功した場合 true, それ以外の場合は false
		/// @remark このフォントで描画する字形を準備します。重複や制御文字は除きます。
		/// 代替フォントの字形も準備するには、各フォントで呼び出してください。
		/// @remark 例えばゲーム開始前に `font.preload(U"0123456789,")` を呼ぶと、
		/// スコア表示に使う数字とカンマのグリフをあらかじめ生成できます。
		bool preload(StringView chars, GlyphOptions options = {}) const;

		////////////////////////////////////////////////////////////////
		//
		//	getTexture
		//
		////////////////////////////////////////////////////////////////

		/// @brief フォントの内部でキャッシュされているテクスチャを返します。
		/// @remark MSDF フォントの距離の読み方は `MSDFGlyph` を参照してください。
		/// @return フォントの内部でキャッシュされているテクスチャ
		[[nodiscard]]
		const Texture& getTexture() const;

		////////////////////////////////////////////////////////////////
		//
		//	getGlyph
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した文字の描画用のグリフを返します。
		/// @param codePoint 文字
		/// @param readingDirection テキストの方向
		/// @return このフォントの描画用グリフ。準備できなかった場合は空のグリフ
		[[nodiscard]]
		Glyph getGlyph(char32 codePoint, ReadingDirection readingDirection = ReadingDirection::LeftToRight) const;

		/// @brief 指定した文字の描画用のグリフを返します。
		/// @param ch 文字
		/// @param readingDirection テキストの方向
		/// @return このフォントの描画用グリフ。準備できなかった場合は空のグリフ
		[[nodiscard]]
		Glyph getGlyph(StringView ch, ReadingDirection readingDirection = ReadingDirection::LeftToRight) const;

		////////////////////////////////////////////////////////////////
		//
		//	getGlyphByGlyphIndex
		//
		////////////////////////////////////////////////////////////////

		/// @brief インデックスを指定して描画用グリフを取得します。
		/// @param glyphIndex このフォントのグリフインデックス。0 は欠字用のグリフです。
		/// @param readingDirection テキストの方向
		/// @return 描画用グリフ。インデックスが範囲外の場合や準備できなかった場合は空のグリフ
		[[nodiscard]]
		Glyph getGlyphByGlyphIndex(GlyphIndex glyphIndex, ReadingDirection readingDirection = ReadingDirection::LeftToRight) const;

		////////////////////////////////////////////////////////////////
		//
		//	getGlyphs
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した文字列の描画用のグリフの配列を返します。
		/// @param s 文字列
		/// @param options 読み方向と任意合字の設定
		/// @return 各グリフを担当するフォントの基本サイズで取得した描画用グリフの配列。準備に失敗した場合は空の配列
		/// @remark getResolvedGlyphs() と同じ順で、制御文字の項目は `codePoint` のみを持ちます。
		/// フォールバックしたグリフのテクスチャとインデックスは代替先のフォントのものです。
		/// @see getResolvedGlyphs()
		[[nodiscard]]
		Array<Glyph> getGlyphs(StringView s, GlyphOptions options = {}) const;

		////////////////////////////////////////////////////////////////
		//
		//	swap
		//
		////////////////////////////////////////////////////////////////

		/// @brief 別の Font と内容を交換します。
		/// @param other 別の Font
		void swap(Font& other) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator ()
		//
		////////////////////////////////////////////////////////////////

		/// @brief DrawableText を文字列から構築します。
		/// @param text 文字列
		/// @return DrawableText
		[[nodiscard]]
		DrawableText operator ()(const String& text) const;

		/// @brief DrawableText を文字列から構築します。
		/// @param text 文字列
		/// @return DrawableText
		[[nodiscard]]
		DrawableText operator ()(String&& text) const;

		/// @brief DrawableText を一連の値から構築します。
		/// @tparam Args 一連の値の型
		/// @param args 文字列に変換する値
		/// @return DrawableText
		template <Concept::Formattable... Args>
		[[nodiscard]]
		DrawableText operator ()(const Args&... args) const;

		/// @brief Format できない値を渡した際にエラーになります。
		/// @tparam Args 一連の値の型
		/// @param args 文字列に変換する値
		/// @return DrawableText
		template <class... Args>
		DrawableText operator ()(const Args&... args) const = delete;

		/// @brief DrawableText を文字列から構築します。
		/// @param readingDirection テキストの方向
		/// @param text 文字列
		/// @return DrawableText
		[[nodiscard]]
		DrawableText operator ()(ReadingDirection readingDirection, const String& text) const;

		/// @brief DrawableText を文字列から構築します。
		/// @param readingDirection テキストの方向
		/// @param text 文字列
		/// @return DrawableText
		[[nodiscard]]
		DrawableText operator ()(ReadingDirection readingDirection, String&& text) const;

		/// @brief DrawableText を一連の値から構築します。
		/// @tparam Args 一連の値の型
		/// @param readingDirection テキストの方向
		/// @param args 文字列に変換する値
		/// @return DrawableText
		template <Concept::Formattable... Args>
		[[nodiscard]]
		DrawableText operator ()(ReadingDirection readingDirection, const Args&... args) const;

		/// @brief Format できない値を渡した際にエラーになります。
		/// @tparam Args 一連の値の型
		/// @param readingDirection テキストの方向
		/// @param args 文字列に変換する値
		/// @return DrawableText
		template <class... Args>
		DrawableText operator ()(ReadingDirection readingDirection, const Args&... args) const = delete;

		/// @brief 書式や画像を含む文章をコピーして、位置または矩形を指定して描けるラベルを作成します。
		/// @param text 原文と書式
		/// @return 配置を再利用できるラベル
		/// @see DrawableRichText
		[[nodiscard]]
		DrawableRichText operator ()(const RichText& text) const;

		/// @brief 書式や画像を含む文章をムーブして、描画用のラベルを作成します。
		/// @param text 原文と書式
		/// @return 配置を再利用できるラベル
		[[nodiscard]]
		DrawableRichText operator ()(RichText&& text) const;

		////////////////////////////////////////////////////////////////
		//
		//	swap
		//
		////////////////////////////////////////////////////////////////

		/// @brief 2 つの Font を入れ替えます。
		/// @param lhs 一方の Font
		/// @param rhs もう一方の Font
		friend void swap(Font& lhs, Font& rhs) noexcept
		{
			lhs.swap(rhs);
		}

		////////////////////////////////////////////////////////////////
		//
		//	GetFaces
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したフォントファイルに含まれる書体の一覧を返します。
		/// @param path フォントファイルのパス
		/// @return 書体の一覧
		[[nodiscard]]
		static Array<FontFaceProperties> GetFaces(FilePathView path);

		////////////////////////////////////////////////////////////////
		//
		//	IsAvailable
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した標準同梱フォントが利用可能であるかを返します。
		/// @param typeface 標準同梱フォントの種類
		/// @return 利用可能である場合 true, それ以外の場合は false
		[[nodiscard]]
		static bool IsAvailable(Typeface typeface);

		////////////////////////////////////////////////////////////////
		//
		//	GetPixelShader
		//
		////////////////////////////////////////////////////////////////

		/// @brief テキスト描画用の標準ピクセルシェーダを返します。
		/// @param method フォントのレンダリング方式
		/// @param type テキストのスタイル。`FontMethod::Bitmap` では無視されます。
		/// @return 指定した設定でのテキスト描画用の標準ピクセルシェーダ
		[[nodiscard]]
		static const PixelShader& GetPixelShader(FontMethod method, TextStyle::Type type = TextStyle::Type::Default);
	};
}

# include "detail/Font.ipp"

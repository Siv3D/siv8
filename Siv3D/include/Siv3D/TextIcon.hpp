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
# include "ImageView.hpp"
# include "Optional.hpp"
# include "PredefinedYesNo.hpp"
# include "StringView.hpp"
# include "TextureRegion.hpp"
# include "RectF.hpp"

namespace s3d
{
	/// @brief 文字と並べる画像の大きさと配置
	/// @remark 1 em は描画時の文字サイズです。リッチテキストでは画像を置いた区間の文字サイズを使います。
	struct TextIconOptions
	{
		/// @brief 画像の高さ（em）。幅は素材の縦横比から決まります。
		double height = 1.0;

		/// @brief 画像の上端を 0、下端を 1 とした横書きのベースラインの位置。範囲外も指定できます。縦書きでは列の中心に配置します。
		double baseline = 0.875;

		/// @brief 送り（em）。省略時は横書きで画像の幅、縦書きで画像の高さ。指定すると送りの中央に画像を置きます。
		/// @remark 文字サイズが 32 px のとき、`.advance = 1.3` なら画像を含めて 41.6 px 進みます。
		Optional<double> advance;

		/// @brief 文字色の RGB も乗算するか。アルファは常に乗算します。
		bool tint = false;
	};

	/// @brief 文字と同じベースラインに配置できる画像
	/// @remark コピーは素材を共有します。replace() で画像を差し替えると、コピーにも反映されます。
	/// @code
	/// HashMap<String, TextIcon> icons;
	/// icons.try_emplace(U"jump", buttonRegion, U"ジャンプキー");
	/// const auto jump = icons.at(U"jump");
	/// jump.drawBase(28, Vec2{ 100, 80 });
	/// @endcode
	class TextIcon
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 空のアイコンを作成します。
		[[nodiscard]]
		TextIcon() = default;

		/// @brief テクスチャを共有し、切り出し範囲、反転、描画サイズの縦横比を引き継ぎます。
		/// @param source 素材。幅や高さが負の場合、その軸の向きが反転します。
		/// @param altText コピーや読み上げに使う代替文。文字列の内容を保存します。
		/// @param options 配置と着色の設定
		/// @remark 素材が空、幅や高さが 0、設定の高さが 0 以下、または送り幅が負の場合は空のアイコンになります。
		[[nodiscard]]
		explicit TextIcon(const TextureRegion& source, StringView altText = {}, const TextIconOptions& options = {});

		/// @brief 画像の指定範囲を取り込みます。作成後に元画像を変更・破棄できます。
		/// @param source 素材。空のビューやテクスチャ作成の失敗時は空のアイコンになります。
		/// @param altText 代替文
		/// @param options 配置と着色の設定
		/// @param premultiplied 素材の RGB がアルファ乗算済みかどうか。未乗算なら取り込み時に乗算します。
		/// @remark 画像の複製とテクスチャの作成を伴います。複数の画像が同じテクスチャにある場合は TextureRegion を使うと共有できます。
		/// @see TextIcon(const TextureRegion&, StringView, const TextIconOptions&)
		[[nodiscard]]
		explicit TextIcon(ImageView source, StringView altText = {}, const TextIconOptions& options = {}, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

		////////////////////////////////////////////////////////////////
		//
		//	isEmpty
		//
		////////////////////////////////////////////////////////////////

		/// @brief 空のアイコンかを返します。
		[[nodiscard]]
		bool isEmpty() const noexcept;

		/// @brief 描画可能なアイコンかを返します。
		[[nodiscard]]
		explicit operator bool() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	altText
		//
		////////////////////////////////////////////////////////////////

		/// @brief 代替文を返します。空のアイコンでは空の文字列です。
		/// @return 素材を共有するアイコンが残っている間有効なビュー
		[[nodiscard]]
		StringView altText() const& noexcept SIV3D_LIFETIMEBOUND;

		StringView altText() const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	replace
		//
		////////////////////////////////////////////////////////////////

		/// @brief 代替文と配置を保って画像を差し替えます。
		/// @param source 描画サイズの縦横比が元の素材と同じ画像。解像度や反転の有無は変更できます。
		/// @return 成功した場合は true。アイコンが空、素材が無効、または縦横比が異なる場合は変更せず false
		/// @remark 送り幅を指定した場合も、縦横比を変えるには新しい TextIcon で文章を組み直してください。
		bool replace(const TextureRegion& source);

		/// @brief 画像の指定範囲を取り込んで差し替えます。
		/// @param source 元の素材と同じ縦横比の画像
		/// @param premultiplied 素材の RGB がアルファ乗算済みかどうか。未乗算なら取り込み時に乗算します。
		/// @return 差し替えに成功した場合は true。失敗した場合は画像を維持します。
		/// @see replace(const TextureRegion&)
		bool replace(ImageView source, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

		////////////////////////////////////////////////////////////////
		//
		//	advance
		//
		////////////////////////////////////////////////////////////////

		/// @brief 横書きでの後続の文字までの送り幅を返します。
		/// @param size 文字サイズ（ピクセル）
		/// @return 送り幅（ピクセル）。空のアイコンまたは size が 0 以下なら 0
		[[nodiscard]]
		double advance(double size) const noexcept;

		/// @brief 縦書きでの後続の文字までの送りを返します。
		/// @param size 文字サイズ（ピクセル）
		/// @return 下方向への送り（ピクセル）。空のアイコンまたは size が 0 以下なら 0
		[[nodiscard]]
		double verticalAdvance(double size) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	regionBase
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像の描画領域を返します。
		/// @param size 文字サイズ（ピクセル）
		/// @param pos ベースライン上のペン位置
		/// @return 画像を配置する矩形。空のアイコンまたは size が 0 以下なら pos を左上とする幅と高さが 0 の矩形
		[[nodiscard]]
		RectF regionBase(double size, Vec2 pos = Vec2{ 0, 0 }) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	drawBase
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字のベースラインに合わせて画像を描画します。
		/// @param size 文字サイズ（ピクセル）
		/// @param pos ベースライン上のペン位置
		/// @param color 文字色。既定ではアルファだけを適用します。
		/// @return regionBase() と同じ矩形。送り幅には advance() を使います。
		RectF drawBase(double size, Vec2 pos = Vec2{ 0, 0 }, const ColorF& color = Palette::White) const;

	private:

		struct Data;

		std::shared_ptr<Data> m_data;
	};
}

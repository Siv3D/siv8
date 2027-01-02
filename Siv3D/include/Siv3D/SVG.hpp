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
# include "Common.hpp"
# include "StringView.hpp"
# include "IReader.hpp"
# include "PointsAndVectors.hpp"
# include "Colors.hpp"
# include "Image.hpp"
# include "Optional.hpp"
# include "PredefinedYesNo.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	SVG
	//
	////////////////////////////////////////////////////////////////

	/// @brief SVG データ
	/// @remark コピーは同じ SVG データを共有します。load()、parse()、clear() の結果はすべてのコピーに反映されます。
	/// load() または parse() が false を返すと、共有している SVG データは空になります。
	class SVG
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デフォルトコンストラクタ
		[[nodiscard]]
		SVG();

		/// @brief SVG をファイルから読み込みます。
		[[nodiscard]]
		explicit SVG(FilePathView path);

		/// @brief Reader の現在位置から末尾までを SVG として読み込みます。
		/// @param reader 所有権を移す Reader
		[[nodiscard]]
		explicit SVG(std::unique_ptr<IReader> reader);

		/// @brief Reader の現在位置から末尾までを SVG として読み込みます。
		/// @tparam Reader IReader を継承したクラス
		/// @param reader ムーブ元の Reader
		template <ReaderObject Reader>
		[[nodiscard]]
		explicit SVG(Reader&& reader);

		////////////////////////////////////////////////////////////////
		//
		//	load
		//
		////////////////////////////////////////////////////////////////

		/// @brief SVG ファイルを読み込みます。
		/// @param path SVG ファイルのパス
		/// @return 読み込みに成功した場合 true, それ以外の場合は false
		bool load(FilePathView path);

		/// @brief Reader の現在位置から末尾までを SVG として読み込みます。
		/// @param reader 所有権を移す Reader
		/// @return 読み込みに成功した場合 true, それ以外の場合は false
		bool load(std::unique_ptr<IReader> reader);

		/// @brief Reader の現在位置から末尾までを SVG として読み込みます。
		/// @tparam Reader IReader を継承したクラス
		/// @param reader ムーブ元の Reader
		/// @return 読み込みに成功した場合 true, それ以外の場合は false
		template <ReaderObject Reader>
		bool load(Reader&& reader);

		////////////////////////////////////////////////////////////////
		//
		//	parse
		//
		////////////////////////////////////////////////////////////////

		/// @brief SVG データをパースします。
		/// @param source SVG データ
		/// @return パースに成功した場合 true, それ以外の場合は false
		bool parse(const std::string& source);

		/// @brief SVG データをパースします。
		/// @param source SVG データ
		/// @return パースに成功した場合 true, それ以外の場合は false
		bool parse(StringView source);

		////////////////////////////////////////////////////////////////
		//
		//	isEmpty
		//
		////////////////////////////////////////////////////////////////

		/// @brief SVG データが空であるかを返します。
		/// @return SVG データが空である場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isEmpty() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator bool()
		//
		////////////////////////////////////////////////////////////////

		/// @brief SVG データが空でないかを返します。
		/// @return SVG データが空でない場合 true, それ以外の場合は false
		[[nodiscard]]
		explicit operator bool() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	width, height
		//
		////////////////////////////////////////////////////////////////

		/// @brief SVG の幅（ピクセル）を返します。
		/// @return 小数点以下を切り上げた幅。正の int32 で表せない場合は 0
		[[nodiscard]]
		int32 width() const;

		/// @brief SVG の高さ（ピクセル）を返します。
		/// @return 小数点以下を切り上げた高さ。正の int32 で表せない場合は 0
		[[nodiscard]]
		int32 height() const;

		////////////////////////////////////////////////////////////////
		//
		//	size
		//
		////////////////////////////////////////////////////////////////

		/// @brief SVG の幅と高さ（ピクセル）を返します。
		/// @return `{ width(), height() }`
		[[nodiscard]]
		Size size() const;

		////////////////////////////////////////////////////////////////
		//
		//	widthF, heightF
		//
		////////////////////////////////////////////////////////////////

		/// @brief SVG の幅（ピクセル）を返します。
		/// @return SVG の幅（ピクセル）
		[[nodiscard]]
		double widthF() const;

		/// @brief SVG の高さ（ピクセル）を返します。
		/// @return SVG の高さ（ピクセル）
		[[nodiscard]]
		double heightF() const;

		////////////////////////////////////////////////////////////////
		//
		//	sizeF
		//
		////////////////////////////////////////////////////////////////

		/// @brief SVG の幅と高さ（ピクセル）を返します。
		/// @return SVG の幅と高さ（ピクセル）
		[[nodiscard]]
		SizeF sizeF() const;

		////////////////////////////////////////////////////////////////
		//
		//	clear
		//
		////////////////////////////////////////////////////////////////

		/// @brief SVG データを消去します。
		void clear();

		////////////////////////////////////////////////////////////////
		//
		//	render
		//
		////////////////////////////////////////////////////////////////

		/// @brief SVG を元のサイズで Image にレンダリングします。
		/// @param background アルファ未乗算の背景色
		/// @param premultiplyAlpha レンダリング結果にアルファ乗算を適用するか
		/// @return size() と同じサイズの画像。レンダリングできない場合は空の画像
		[[nodiscard]]
		Image render(const Color& background, PremultiplyAlpha premultiplyAlpha = PremultiplyAlpha::Yes) const;

		/// @brief 縦横比を保ち、指定した範囲に収まる最大のサイズに拡大・縮小してレンダリングします。
		/// @param maxWidth 幅の最大値（ピクセル）
		/// @param maxHeight 高さの最大値（ピクセル）
		/// @param background アルファ未乗算の背景色
		/// @param premultiplyAlpha レンダリング結果にアルファ乗算を適用するか
		/// @return レンダリング結果。指定した寸法が 0 以下、出力サイズが Image の上限を超えるなど、レンダリングできない場合は空の画像
		/// @remark 一方だけ指定した場合は、その寸法に合わせて他方を求めます。両方とも省略した場合は size() を使います。
		[[nodiscard]]
		Image render(const Optional<int32>& maxWidth, const Optional<int32>& maxHeight, const Color& background = Color{ 0, 0 }, PremultiplyAlpha premultiplyAlpha = PremultiplyAlpha::Yes) const;

		/// @brief 縦横比を保ち、指定した範囲に収まる最大のサイズに拡大・縮小してレンダリングします。
		/// @param maxSize 幅と高さの最大値（ピクセル）。省略した場合は size() を使います。
		/// @param background アルファ未乗算の背景色
		/// @param premultiplyAlpha レンダリング結果にアルファ乗算を適用するか
		/// @return レンダリング結果。レンダリングできない場合は空の画像
		[[nodiscard]]
		Image render(const Optional<Size>& maxSize = unspecified, const Color& background = Color{ 0, 0 }, PremultiplyAlpha premultiplyAlpha = PremultiplyAlpha::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	Load
		//
		////////////////////////////////////////////////////////////////

		/// @brief SVG ファイルを読み込みます。
		/// @param path SVG ファイルのパス
		/// @return 読み込んだ SVG。失敗した場合は空の SVG
		[[nodiscard]]
		static SVG Load(FilePathView path);

		/// @brief Reader の現在位置から末尾までを SVG として読み込みます。
		/// @param reader 所有権を移す Reader
		/// @return 読み込んだ SVG。失敗した場合は空の SVG
		[[nodiscard]]
		static SVG Load(std::unique_ptr<IReader> reader);

		/// @brief Reader の現在位置から末尾までを SVG として読み込みます。
		/// @tparam Reader IReader を継承したクラス
		/// @param reader ムーブ元の Reader
		/// @return 読み込んだ SVG。失敗した場合は空の SVG
		template <ReaderObject Reader>
		[[nodiscard]]
		static SVG Load(Reader&& reader);

		////////////////////////////////////////////////////////////////
		//
		//	Parse
		//
		////////////////////////////////////////////////////////////////

		/// @brief SVG データをパースします。
		/// @param source SVG データ
		/// @return パースした SVG。失敗した場合は空の SVG
		[[nodiscard]]
		static SVG Parse(const std::string& source);

		/// @brief SVG データをパースします。
		/// @param source SVG データ
		/// @return パースした SVG。失敗した場合は空の SVG
		[[nodiscard]]
		static SVG Parse(StringView source);

	private:

		class SVGDetail;

		std::shared_ptr<SVGDetail> pImpl;
	};

}

# include "detail/SVG.ipp"

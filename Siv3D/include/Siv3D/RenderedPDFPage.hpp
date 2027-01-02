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
# include "Image.hpp"
# include "PDFLinkInfo.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	RenderedPDFPage
	//
	////////////////////////////////////////////////////////////////

	/// @brief PDF の 1 ページをレンダリングした画像と、拡大率、回転、リンク注釈の情報
	/// @see PDFDocument::renderPage()
	struct RenderedPDFPage
	{
		/// @brief レンダリングされたページの画像データ
		/// @remark 既定ではアルファ乗算済みです。未乗算の画像が必要な場合は PDFRenderOptions::premultiplyAlpha に `PremultiplyAlpha::No` を指定します。
		Image image;

		/// @brief ページの拡大率
		double scale = 1.0;

		/// @brief ページの回転
		/// @remark 0: 回転なし、1: 90 度時計回り、2: 180 度、3: 270 度時計回り
		int32 rotation = 0;

		/// @brief ページ内のリンク注釈情報
		Array<PDFLinkInfo> links;

		////////////////////////////////////////////////////////////////
		//
		//	operator bool
		//
		////////////////////////////////////////////////////////////////

		/// @brief ページの画像が空でなければ true を返します。
		[[nodiscard]]
		explicit operator bool() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isEmpty
		//
		////////////////////////////////////////////////////////////////

		/// @brief ページの画像が空かどうかを返します。
		[[nodiscard]]
		bool isEmpty() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	size
		//
		////////////////////////////////////////////////////////////////

		/// @brief ページの画像のサイズをピクセル単位で返します。
		[[nodiscard]]
		Size size() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	clear
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像とリンク注釈を消去し、拡大率と回転を初期値に戻します。
		void clear() noexcept;
	};
}

# include "detail/RenderedPDFPage.ipp"

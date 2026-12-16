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
# include "AssetHandle.hpp"
# include "StringView.hpp"
# include "IReader.hpp"
# include "PDFRenderOptions.hpp"
# include "RenderedPDFPage.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	PDFDocument
	//
	////////////////////////////////////////////////////////////////

	/// @brief PDF ドキュメント
	class PDFDocument : public AssetHandle<PDFDocument>
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		PDFDocument();

		[[nodiscard]]
		explicit PDFDocument(FilePathView path, StringView password = {});

		[[nodiscard]]
		explicit PDFDocument(std::unique_ptr<IReader> reader, StringView password = {});

		template <ReaderObject Reader>
		[[nodiscard]]
		explicit PDFDocument(Reader&& reader, StringView password = {});

		////////////////////////////////////////////////////////////////
		//
		//	(destructor)
		//
		////////////////////////////////////////////////////////////////

		virtual ~PDFDocument();

		////////////////////////////////////////////////////////////////
		//
		//	version
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		const String& version() const;

		////////////////////////////////////////////////////////////////
		//
		//	pageCount
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		int32 pageCount() const;

		////////////////////////////////////////////////////////////////
		//
		//	getPageSize
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		Size getPageSize(int32 pageIndex, double scale = 1.0) const;

		////////////////////////////////////////////////////////////////
		//
		//	renderPage
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したページを画像にレンダリングします。
		/// @param pageIndex 0 から始まるページ番号
		/// @param options レンダリングの設定
		/// @return 画像とリンク注釈を含むレンダリング結果。失敗した場合は空の結果を返します。
		[[nodiscard]]
		RenderedPDFPage renderPage(int32 pageIndex, const PDFRenderOptions& options = {}) const;

		/// @brief 指定したページを画像にレンダリングし、結果を result に格納します。
		/// @param pageIndex 0 から始まるページ番号
		/// @param result レンダリング結果の格納先。失敗した場合、画像は空になり、ほかのメンバの値は保証されません。
		/// @param options レンダリングの設定
		/// @return 成功した場合は true、それ以外の場合は false
		bool renderPage(int32 pageIndex, RenderedPDFPage& result, const PDFRenderOptions& options = {}) const;

		////////////////////////////////////////////////////////////////
		//
		//	swap
		//
		////////////////////////////////////////////////////////////////

		void swap(PDFDocument& other) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	swap
		//
		////////////////////////////////////////////////////////////////

		friend void swap(PDFDocument& lhs, PDFDocument& rhs) noexcept
		{
			lhs.swap(rhs);
		}
	};
}

# include "detail/PDFDocument.ipp"

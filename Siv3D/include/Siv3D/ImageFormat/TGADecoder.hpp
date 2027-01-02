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
# include <Siv3D/IImageDecoder.hpp>

namespace s3d
{	
	////////////////////////////////////////////////////////////////
	//
	//	TGADecoder
	//
	////////////////////////////////////////////////////////////////

	/// @brief 非圧縮の 24 / 32 ビットカラー TGA 画像のデコーダ
	/// @remark 32 ビット画像の第 4 成分はアルファ値として読み込みます。
	/// @remark Image や ImageDecoder で読み込む場合は、拡張子 `.tga` または `ImageFormat::TGA` を指定してください。
	class TGADecoder : public IImageDecoder
	{
	public:
	
		////////////////////////////////////////////////////////////////
		//
		//	name
		//
		////////////////////////////////////////////////////////////////

		/// @brief デコーダの対応形式 `U"TGA"` を返します。
		/// @return 文字列 `U"TGA"`
		[[nodiscard]]
		StringView name() const noexcept override;
	
		////////////////////////////////////////////////////////////////
		//
		//	imageFormat
		//
		////////////////////////////////////////////////////////////////

		/// @brief TGA 形式を示す ImageFormat を返します。
		/// @return `ImageFormat::TGA`
		[[nodiscard]]
		ImageFormat imageFormat() const noexcept override;
	
		////////////////////////////////////////////////////////////////
		//
		//	isHeader
		//
		////////////////////////////////////////////////////////////////

		/// @brief 先頭 16 バイトには TGA 形式を識別できる署名がないため、自動判定しません。
		/// @param bytes データの先頭 16 バイト
		/// @return 常に false
		[[nodiscard]]
		bool isHeader(const uint8(&bytes)[RequiredHeaderBytes]) const noexcept override;
	
		////////////////////////////////////////////////////////////////
		//
		//	possibleExtensions
		//
		////////////////////////////////////////////////////////////////

		/// @brief TGA 形式のファイルに想定される拡張子一覧 `{ U"tga" }` を返します。
		/// @return 配列 `{ U"tga" }`
		[[nodiscard]]
		std::span<const StringView> possibleExtensions() const noexcept override;
	
		////////////////////////////////////////////////////////////////
		//
		//	getImageInfo
		//
		////////////////////////////////////////////////////////////////

		/// @brief TGA 形式の画像ファイルから画像情報を取得します。
		/// @param path 画像ファイルのパス
		/// @return 画像情報。取得に失敗した場合は none
		[[nodiscard]]
		Optional<ImageInfo> getImageInfo(FilePathView path) const override;

		/// @brief TGA 形式の画像データから画像情報を取得します。
		/// @param reader Reader オブジェクト
		/// @param pathHint ファイルパス（オプション）
		/// @return 画像情報。取得に失敗した場合は none
		[[nodiscard]]
		Optional<ImageInfo> getImageInfo(const IReader& reader, FilePathView pathHint = {}) const override;
	
		////////////////////////////////////////////////////////////////
		//
		//	decode
		//
		////////////////////////////////////////////////////////////////

		/// @brief TGA 形式の画像ファイルをデコードして Image を作成します。
		/// @param path 画像ファイルのパス
		/// @param premultiplyAlpha アルファ乗算処理を適用するか
		/// @return デコードした画像。失敗した場合は空の画像
		[[nodiscard]]
		Image decode(FilePathView path, PremultiplyAlpha premultiplyAlpha) const override;

		/// @brief TGA 形式の画像データをデコードして Image を作成します。
		/// @param reader Reader オブジェクト
		/// @param pathHint ファイルパス（オプション）
		/// @param premultiplyAlpha アルファ乗算処理を適用するか
		/// @return デコードした画像。失敗した場合は空の画像
		[[nodiscard]]
		Image decode(std::unique_ptr<IReader> reader, FilePathView pathHint, PremultiplyAlpha premultiplyAlpha) const override;
	};
}

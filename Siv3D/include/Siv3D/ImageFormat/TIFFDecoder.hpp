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
	//	TIFFDecoder
	//
	////////////////////////////////////////////////////////////////

	/// @brief TIFF・BigTIFF 画像のデコーダ
	/// @remark 先頭ページを Orientation に従って回転・反転し、画像情報にも変換後のサイズを返します。
	/// @remark 符号なしのグレースケール・パレット（1・2・4・8・16 ビット）、グレースケール＋アルファ・
	/// RGB・RGBA（各 8・16 ビット）に対応し、Image では各成分を 0～255 に正規化します。
	/// @remark 非圧縮、LZW、Deflate、PackBits、白黒画像の CCITT 圧縮に対応します。
	/// @remark アルファ乗算済みの画像を PremultiplyAlpha::No で読み込むと、乗算前の RGB を近似します。
	/// アルファ値が 0 のとき、乗算済みの画像からは元の色を復元できません。
	class TIFFDecoder final : public IImageDecoder
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	name
		//
		////////////////////////////////////////////////////////////////

		/// @brief デコーダの名前を返します。
		/// @return `U"TIFF"`
		[[nodiscard]]
		StringView name() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	imageFormat
		//
		////////////////////////////////////////////////////////////////

		/// @brief デコーダの対応形式を返します。
		/// @return `ImageFormat::TIFF`
		[[nodiscard]]
		ImageFormat imageFormat() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	isHeader
		//
		////////////////////////////////////////////////////////////////

		/// @brief TIFF または BigTIFF のヘッダで始まるかを調べます。
		/// @param bytes データの先頭 16 バイト
		/// @return 対応形式と推測される場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isHeader(const uint8(&bytes)[RequiredHeaderBytes]) const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	possibleExtensions
		//
		////////////////////////////////////////////////////////////////

		/// @brief 対応する拡張子の一覧を返します。
		/// @return `{ U"tiff", U"tif" }`
		[[nodiscard]]
		std::span<const StringView> possibleExtensions() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	getImageInfo
		//
		////////////////////////////////////////////////////////////////

		/// @brief ファイルの先頭ページの画像情報を取得します。
		/// @param path 画像ファイルのパス
		/// @return 画像情報。取得に失敗した場合は none
		[[nodiscard]]
		Optional<ImageInfo> getImageInfo(FilePathView path) const override;

		/// @brief 読み込み位置を変更せず、現在位置から画像情報を取得します。
		/// @param reader 先読みに対応した Reader
		/// @param pathHint ファイルパス（省略可）
		/// @return 画像情報。取得に失敗した場合は none
		[[nodiscard]]
		Optional<ImageInfo> getImageInfo(const IReader& reader, FilePathView pathHint = {}) const override;

		////////////////////////////////////////////////////////////////
		//
		//	decode
		//
		////////////////////////////////////////////////////////////////

		/// @brief ファイルから画像を読み込みます。
		/// @param path 画像ファイルのパス
		/// @param premultiplyAlpha アルファ乗算済みの画素を返すか
		/// @return 読み込んだ画像。失敗した場合は空の画像
		[[nodiscard]]
		Image decode(FilePathView path, PremultiplyAlpha premultiplyAlpha) const override;

		/// @brief Reader の現在位置から画像を読み込みます。
		/// @param reader 所有権を渡す先読みに対応した Reader
		/// @param pathHint ファイルパス（不明の場合は空文字列）
		/// @param premultiplyAlpha アルファ乗算済みの画素を返すか
		/// @return 読み込んだ画像。失敗した場合は空の画像
		[[nodiscard]]
		Image decode(std::unique_ptr<IReader> reader, FilePathView pathHint, PremultiplyAlpha premultiplyAlpha) const override;

		////////////////////////////////////////////////////////////////
		//
		//	decodeGray16
		//
		////////////////////////////////////////////////////////////////

		/// @brief 符号なし 16 ビットのグレースケール画像を黒が 0、白が 65535 になるように読み込みます。
		/// @param path 画像ファイルのパス
		/// @return 画素値の二次元配列。対象外の形式やアルファ付きの画像、読み込みに失敗した場合は空の配列
		[[nodiscard]]
		Grid<uint16> decodeGray16(FilePathView path) const override;

		/// @brief Reader の現在位置から符号なし 16 ビットのグレースケール画像を読み込みます。
		/// @param reader 所有権を渡す先読みに対応した Reader
		/// @param pathHint ファイルパス（省略可）
		/// @return 黒を 0、白を 65535 とする画素値の二次元配列。対象外の形式や読み込みに失敗した場合は空の配列
		[[nodiscard]]
		Grid<uint16> decodeGray16(std::unique_ptr<IReader> reader, FilePathView pathHint = {}) const override;
	};
}

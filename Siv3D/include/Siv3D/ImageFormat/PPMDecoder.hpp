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
// Original author: Kenta Masuda (OpenSiv3D 実装会, v0.6)
//-----------------------------------------------

# pragma once
# include <Siv3D/IImageDecoder.hpp>

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	PPMDecoder
	//
	////////////////////////////////////////////////////////////////

	/// @brief PPM・PGM・PBM 形式（P1～P6）の画像デコーダ
	/// @remark 先頭の画像を読み込みます。Image では各成分を 0～255 に正規化し、アルファ値を 255 にします。
	/// PBM は 1 が黒、0 が白です。PGM・PPM の最大値（Maxval）は 1～65535 に対応します。
	/// @remark P4～P6 ではヘッダ末尾の空白 1 文字の直後から画素を読みます。CR の直後の LF も画素として扱います。
	class PPMDecoder final : public IImageDecoder
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	name
		//
		////////////////////////////////////////////////////////////////

		/// @brief デコーダの名前を返します。
		/// @return `U"PPM"`
		[[nodiscard]]
		StringView name() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	imageFormat
		//
		////////////////////////////////////////////////////////////////

		/// @brief デコーダの対応形式を返します。
		/// @return `ImageFormat::PPM`
		[[nodiscard]]
		ImageFormat imageFormat() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	isHeader
		//
		////////////////////////////////////////////////////////////////

		/// @brief P1～P6 のいずれかのヘッダで始まるかを調べます。
		/// @param bytes データの先頭 16 バイト
		/// @return 対応形式と推測される場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isHeader(const uint8(&bytes)[RequiredHeaderBytes]) const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	possibleExtensions
		//
		////////////////////////////////////////////////////////////////

		/// @brief 対応する画像ファイルの拡張子一覧を返します。
		/// @return `{ U"ppm", U"pgm", U"pbm", U"pnm" }`
		[[nodiscard]]
		std::span<const StringView> possibleExtensions() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	getImageInfo
		//
		////////////////////////////////////////////////////////////////

		/// @brief ファイルのヘッダから画像情報を取得します。
		/// @param path 画像ファイルのパス
		/// @return 画像情報。取得に失敗した場合は none
		[[nodiscard]]
		Optional<ImageInfo> getImageInfo(FilePathView path) const override;

		/// @brief 読み込み位置を変更せず、現在位置のヘッダから画像情報を取得します。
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
		/// @param premultiplyAlpha アルファ乗算の指定。不透明なので結果には影響しません。
		/// @return 読み込んだ画像。失敗した場合は空の画像
		[[nodiscard]]
		Image decode(FilePathView path, PremultiplyAlpha premultiplyAlpha) const override;

		/// @brief Reader の現在位置から画像を読み込みます。
		/// @param reader 所有権を渡す Reader
		/// @param pathHint ファイルパス（不明の場合は空文字列）
		/// @param premultiplyAlpha アルファ乗算の指定。不透明なので結果には影響しません。
		/// @return 読み込んだ画像。失敗した場合は空の画像
		[[nodiscard]]
		Image decode(std::unique_ptr<IReader> reader, FilePathView pathHint, PremultiplyAlpha premultiplyAlpha) const override;

		////////////////////////////////////////////////////////////////
		//
		//	decodeGray16
		//
		////////////////////////////////////////////////////////////////

		/// @brief 16 ビット PGM（P2・P5、Maxval が 256～65535）の画素を 0～65535 に正規化して読み込みます。
		/// @param path 画像ファイルのパス
		/// @return 画素値の二次元配列。16 ビット PGM 以外の場合や読み込みに失敗した場合は空の配列
		[[nodiscard]]
		Grid<uint16> decodeGray16(FilePathView path) const override;

		/// @brief Reader の現在位置から 16 ビット PGM の画素を 0～65535 に正規化して読み込みます。
		/// @param reader 所有権を渡す Reader
		/// @param pathHint ファイルパス（省略可）
		/// @return 画素値の二次元配列。16 ビット PGM 以外の場合や読み込みに失敗した場合は空の配列
		[[nodiscard]]
		Grid<uint16> decodeGray16(std::unique_ptr<IReader> reader, FilePathView pathHint = {}) const override;
	};
}

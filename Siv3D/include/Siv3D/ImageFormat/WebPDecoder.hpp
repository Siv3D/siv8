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
	//	WebPDecoder
	//
	////////////////////////////////////////////////////////////////

	/// @brief WebP 画像のデコーダ
	/// @remark 可逆・非可逆圧縮とアルファチャンネルに対応します。アニメーションでは合成済みの先頭フレームを返します。
	/// @remark 全フレームを読み込むには DecodeAnimatedImage() または AnimatedImageReader を使います。
	/// @remark 完全に透明な画素の RGB も保持するには `PremultiplyAlpha::No` を指定します。
	class WebPDecoder final : public IImageDecoder
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	name
		//
		////////////////////////////////////////////////////////////////

		/// @brief デコーダの名前を返します。
		/// @return `U"WebP"`
		[[nodiscard]]
		StringView name() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	imageFormat
		//
		////////////////////////////////////////////////////////////////

		/// @brief デコーダの対応形式を返します。
		/// @return `ImageFormat::WebP`
		[[nodiscard]]
		ImageFormat imageFormat() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	isHeader
		//
		////////////////////////////////////////////////////////////////

		/// @brief WebP のヘッダで始まるかを調べます。
		/// @param bytes データの先頭 16 バイト
		/// @return WebP と推測される場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isHeader(const uint8(&bytes)[RequiredHeaderBytes]) const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	possibleExtensions
		//
		////////////////////////////////////////////////////////////////

		/// @brief 対応する拡張子の一覧を返します。
		/// @return `{ U"webp" }`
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
	};
}

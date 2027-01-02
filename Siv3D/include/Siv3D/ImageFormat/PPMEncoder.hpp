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
# include <Siv3D/IImageEncoder.hpp>
# include <Siv3D/PPMType.hpp>
# include <Siv3D/Grid.hpp>

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	PPMEncoder
	//
	////////////////////////////////////////////////////////////////

	/// @brief PPM・PGM・PBM 画像のエンコーダ
	/// @remark Image の RGB 値を使い、アルファ値は保存しません。PGM には Color::grayscale8() を使い、
	/// PBM ではこの値が 128 未満なら黒、それ以外は白とします。
	/// @remark 既定の P3 は画素値をテキストで確認できます。`encode(image, PPMType::P6)` は
	/// RGB を 1 画素 3 バイトのバイナリで保存し、十進変換の負荷とデータ量を減らせます。
	/// @remark 空の画像、Image の最大寸法を超える Grid、無効な形式では書き込みを行いません。
	/// @see @ref image_save_alpha
	class PPMEncoder : public IImageEncoder
	{
	public:

		/// @brief Image の既定の保存形式（P3）
		static constexpr PPMType DefaultFormat = PPMType::AsciiRGB;

		////////////////////////////////////////////////////////////////
		//
		//	name
		//
		////////////////////////////////////////////////////////////////

		/// @brief エンコーダの名前を返します。
		/// @return `U"PPM"`
		[[nodiscard]]
		StringView name() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	imageFormat
		//
		////////////////////////////////////////////////////////////////

		/// @brief 対応する画像形式を返します。
		/// @return `ImageFormat::PPM`
		[[nodiscard]]
		ImageFormat imageFormat() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	possibleExtensions
		//
		////////////////////////////////////////////////////////////////

		/// @brief 対応する拡張子の一覧を返します。
		/// @return `{ U"ppm", U"pgm", U"pbm", U"pnm" }`
		[[nodiscard]]
		std::span<const StringView> possibleExtensions() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	save
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像をテキスト形式で保存します。
		/// @param image 保存する画像
		/// @param path 保存先のパス。`.pbm` は P1、`.pgm` は P2、それ以外は P3 で保存します。
		/// @param premultiplied この形式では指定にかかわらず格納された RGB を使います。
		/// @return 保存に成功した場合 true, それ以外の場合は false
		bool save(ImageView image, FilePathView path, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const override;

		/// @brief 画像を指定した形式で保存します。
		/// @param image 保存する画像
		/// @param path 保存先のパス
		/// @param format 拡張子にかかわらず使用する保存形式
		/// @return 保存に成功した場合 true, それ以外の場合は false
		bool save(ImageView image, FilePathView path, PPMType format) const;

		/// @brief 16 ビットグレースケール画像を P5（最大値 65535）で保存します。
		/// @param image 保存する画素値
		/// @param path 保存先のパス
		/// @return 保存に成功した場合 true, それ以外の場合は false
		bool save(const Grid<uint16>& image, FilePathView path) const;

		////////////////////////////////////////////////////////////////
		//
		//	encode
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像を P3 で書き出します。
		/// @param image エンコードする画像
		/// @param writer 書き出し先
		/// @param premultiplied この形式では指定にかかわらず格納された RGB を使います。
		/// @return 書き出しに成功した場合 true, それ以外の場合は false
		bool encode(ImageView image, IWriter& writer, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const override;

		/// @brief 画像を指定した形式で書き出します。
		/// @param image エンコードする画像
		/// @param writer 書き出し先
		/// @param format 保存形式
		/// @return 書き出しに成功した場合 true, それ以外の場合は false
		bool encode(ImageView image, IWriter& writer, PPMType format) const;

		/// @brief 16 ビットグレースケール画像を P5（最大値 65535）で書き出します。
		/// @param image エンコードする画素値
		/// @param writer 書き出し先
		/// @return 書き出しに成功した場合 true, それ以外の場合は false
		bool encode(const Grid<uint16>& image, IWriter& writer) const;

		/// @brief 画像を P3 にエンコードします。
		/// @param image エンコードする画像
		/// @param premultiplied この形式では指定にかかわらず格納された RGB を使います。
		/// @return エンコード結果。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encode(ImageView image, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const override;

		/// @brief 画像を指定した形式にエンコードします。
		/// @param image エンコードする画像
		/// @param format 保存形式
		/// @return エンコード結果。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encode(ImageView image, PPMType format) const;

		/// @brief 16 ビットグレースケール画像を P5（最大値 65535）にエンコードします。
		/// @param image エンコードする画素値
		/// @return エンコード結果。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encode(const Grid<uint16>& image) const;
	};
}

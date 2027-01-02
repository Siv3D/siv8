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
# include <Siv3D/IImageEncoder.hpp>
# include <Siv3D/TIFFCompression.hpp>
# include <Siv3D/Grid.hpp>

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	TIFFEncoder
	//
	////////////////////////////////////////////////////////////////

	/// @brief TIFF 画像のエンコーダ
	/// @remark Image の全画素が不透明なら RGB、それ以外は未乗算アルファの RGBA として各成分を 8 ビットで保存します。
	/// 乗算済みの入力は未乗算に戻して保存します。
	/// @remark 空の画像、Image の最大寸法を超える Grid、無効な圧縮方式では書き込みを行いません。
	/// @remark IWriter への出力はエンコード結果全体を一時的にメモリに保持します。
	/// ファイルへの保存では save() を使うと、画像を分割して書き出すため一時メモリを節約できます。
	/// @see @ref image_save_alpha
	class TIFFEncoder final : public IImageEncoder
	{
	public:

		/// @brief 既定の圧縮方式（LZW）
		static constexpr TIFFCompression DefaultCompression = TIFFCompression::LZW;

		////////////////////////////////////////////////////////////////
		//
		//	name
		//
		////////////////////////////////////////////////////////////////

		/// @brief エンコーダの名前を返します。
		/// @return `U"TIFF"`
		[[nodiscard]]
		StringView name() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	imageFormat
		//
		////////////////////////////////////////////////////////////////

		/// @brief 対応する画像形式を返します。
		/// @return `ImageFormat::TIFF`
		[[nodiscard]]
		ImageFormat imageFormat() const noexcept override;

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
		//	save
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像を既定の圧縮方式で保存します。
		/// @param image 保存する画像
		/// @param path 保存先のパス
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return 保存に成功した場合 true, それ以外の場合は false
		bool save(ImageView image, FilePathView path, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const override;

		/// @brief 画像を指定した圧縮方式で保存します。
		/// @param image 保存する画像
		/// @param path 保存先のパス
		/// @param compression 圧縮方式
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return 保存に成功した場合 true, それ以外の場合は false
		bool save(ImageView image, FilePathView path, TIFFCompression compression, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const;

		/// @brief 16 ビットグレースケール画像を保存します。
		/// @param image 保存する画素値（0 が黒、65535 が白）
		/// @param path 保存先のパス
		/// @param compression 圧縮方式
		/// @return 保存に成功した場合 true, それ以外の場合は false
		bool save(const Grid<uint16>& image, FilePathView path, TIFFCompression compression = DefaultCompression) const;

		////////////////////////////////////////////////////////////////
		//
		//	encode
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像を既定の圧縮方式で書き出します。
		/// @param image 書き出す画像
		/// @param writer 書き出し先
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return 書き出しに成功した場合 true, それ以外の場合は false
		bool encode(ImageView image, IWriter& writer, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const override;

		/// @brief 画像を指定した圧縮方式で書き出します。
		/// @param image 書き出す画像
		/// @param writer 書き出し先
		/// @param compression 圧縮方式
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return 書き出しに成功した場合 true, それ以外の場合は false
		bool encode(ImageView image, IWriter& writer, TIFFCompression compression, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const;

		/// @brief 16 ビットグレースケール画像を書き出します。
		/// @param image 書き出す画素値
		/// @param writer 書き出し先
		/// @param compression 圧縮方式
		/// @return 書き出しに成功した場合 true, それ以外の場合は false
		bool encode(const Grid<uint16>& image, IWriter& writer, TIFFCompression compression = DefaultCompression) const;

		/// @brief 画像を既定の圧縮方式でエンコードします。
		/// @param image エンコードする画像
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return TIFF データ。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encode(ImageView image, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const override;

		/// @brief 画像を指定した圧縮方式でエンコードします。
		/// @param image エンコードする画像
		/// @param compression 圧縮方式
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return TIFF データ。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encode(ImageView image, TIFFCompression compression, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const;

		/// @brief 16 ビットグレースケール画像をエンコードします。
		/// @param image エンコードする画素値
		/// @param compression 圧縮方式
		/// @return TIFF データ。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encode(const Grid<uint16>& image, TIFFCompression compression = DefaultCompression) const;
	};
}

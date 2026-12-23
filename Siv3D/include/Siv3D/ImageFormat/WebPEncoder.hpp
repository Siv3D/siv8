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

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	WebPEncoder
	//
	////////////////////////////////////////////////////////////////

	/// @brief WebP 静止画のエンコーダ
	/// @remark 格納値を未乗算の RGBA として扱います。乗算済みの画像は保存前に Image::unpremultiplyAlpha() で変換してください。
	/// @remark save() と encode() は完全に透明な画素の RGB も含めて可逆圧縮します。
	/// 写真などでファイルサイズを抑えたい場合は saveLossy() または encodeLossy() で RGB を非可逆圧縮できます。
	/// 品質 100 でも RGB の一致は保証されません。アルファ値はどちらの方式でも保持します。
	/// @remark 空の画像、幅または高さが 16,383 ピクセルを超える画像では書き込みを行いません。
	/// 書き込み中に失敗した場合は、出力先にデータの一部が残ることがあります。
	class WebPEncoder final : public IImageEncoder
	{
	public:

		/// @brief 非可逆圧縮の既定の品質（90）
		static constexpr int32 DefaultQuality = 90;

		////////////////////////////////////////////////////////////////
		//
		//	name
		//
		////////////////////////////////////////////////////////////////

		/// @brief エンコーダの名前を返します。
		/// @return `U"WebP"`
		[[nodiscard]]
		StringView name() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	imageFormat
		//
		////////////////////////////////////////////////////////////////

		/// @brief 対応する画像形式を返します。
		/// @return `ImageFormat::WebP`
		[[nodiscard]]
		ImageFormat imageFormat() const noexcept override;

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
		//	save
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像を可逆圧縮して保存します。
		/// @param image 保存する画像
		/// @param path 保存先のパス
		/// @return 保存に成功した場合 true, それ以外の場合は false
		bool save(const Image& image, FilePathView path) const override;

		////////////////////////////////////////////////////////////////
		//
		//	saveLossy
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像を非可逆圧縮して保存します。
		/// @param image 保存する画像
		/// @param path 保存先のパス
		/// @param quality 品質（0～100 に制限され、大きいほど高画質）
		/// @return 保存に成功した場合 true, それ以外の場合は false
		bool saveLossy(const Image& image, FilePathView path, int32 quality = DefaultQuality) const;

		////////////////////////////////////////////////////////////////
		//
		//	encode
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像を可逆圧縮して書き出します。
		/// @param image 書き出す画像
		/// @param writer 書き出し先
		/// @return 書き出しに成功した場合 true, それ以外の場合は false
		bool encode(const Image& image, IWriter& writer) const override;

		/// @brief 画像を可逆圧縮します。
		/// @param image エンコードする画像
		/// @return WebP データ。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encode(const Image& image) const override;

		////////////////////////////////////////////////////////////////
		//
		//	encodeLossy
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像を非可逆圧縮して書き出します。
		/// @param image 書き出す画像
		/// @param writer 書き出し先
		/// @param quality 品質（0～100 に制限され、大きいほど高画質）
		/// @return 書き出しに成功した場合 true, それ以外の場合は false
		bool encodeLossy(const Image& image, IWriter& writer, int32 quality = DefaultQuality) const;

		/// @brief 画像を非可逆圧縮します。
		/// @param image エンコードする画像
		/// @param quality 品質（0～100 に制限され、大きいほど高画質）
		/// @return WebP データ。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encodeLossy(const Image& image, int32 quality = DefaultQuality) const;
	};
}

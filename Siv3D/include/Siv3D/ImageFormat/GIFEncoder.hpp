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
	//	GIFDither
	//
	////////////////////////////////////////////////////////////////

	/// @brief GIF の減色時に使うディザリング方式
	enum class GIFDither : uint8
	{
		/// @brief 近い色に置き換えます。均一な塗りを保ちたい場合に適しています。
		None_,

		/// @brief 規則的なパターンで色を混ぜます。
		Ordered,

		/// @brief 周囲の画素に誤差を分配します。写真やグラデーションに適しています。
		FloydSteinberg,
	};

	////////////////////////////////////////////////////////////////
	//
	//	GIFEncodeOptions
	//
	////////////////////////////////////////////////////////////////

	/// @brief GIF 静止画の保存設定
	struct GIFEncodeOptions
	{
		/// @brief 色数がパレットに収まらない場合のディザリング方式
		GIFDither dither = GIFDither::FloydSteinberg;

		/// @brief この値未満のアルファ値を透明、それ以外を不透明にします。0 で全画素を不透明にします。
		uint8 alphaThreshold = 128;
	};

	////////////////////////////////////////////////////////////////
	//
	//	GIFEncoder
	//
	////////////////////////////////////////////////////////////////

	/// @brief GIF 静止画のエンコーダ
	/// @remark 透明と判定された画素の RGB は破棄します。不透明部分が 256 色以内（透明ありでは 255 色以内）なら
	/// RGB をそのまま保存し、それを超える場合に減色します。乗算済みの画像は保存前に Image::unpremultiplyAlpha() で変換してください。
	/// @remark 設定を省略すると GIFEncodeOptions{} を使います。空の画像や無効な方式では書き込みを行いません。
	/// 書き込み中に失敗した場合は、出力先にデータの一部が残ることがあります。
	class GIFEncoder final : public IImageEncoder
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	name
		//
		////////////////////////////////////////////////////////////////

		/// @brief エンコーダの名前を返します。
		/// @return `U"GIF"`
		[[nodiscard]]
		StringView name() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	imageFormat
		//
		////////////////////////////////////////////////////////////////

		/// @brief 対応する画像形式を返します。
		/// @return `ImageFormat::GIF`
		[[nodiscard]]
		ImageFormat imageFormat() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	possibleExtensions
		//
		////////////////////////////////////////////////////////////////

		/// @brief 対応する拡張子の一覧を返します。
		/// @return `{ U"gif" }`
		[[nodiscard]]
		std::span<const StringView> possibleExtensions() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	save
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像を GIF 形式で保存します。
		/// @param image 保存する画像
		/// @param path 保存先のファイルパス
		/// @return 保存に成功した場合 true, それ以外の場合は false
		bool save(const Image& image, FilePathView path) const override;

		/// @brief 減色と透明度の設定を指定して画像を GIF 形式で保存します。
		/// @param image 保存する画像
		/// @param path 保存先のファイルパス
		/// @param options 保存設定
		/// @return 保存に成功した場合 true, それ以外の場合は false
		bool save(const Image& image, FilePathView path, const GIFEncodeOptions& options) const;

		////////////////////////////////////////////////////////////////
		//
		//	encode
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像を GIF 形式で書き込みます。
		/// @param image エンコードする画像
		/// @param writer 書き込み先
		/// @return 書き込みに成功した場合 true, それ以外の場合は false
		bool encode(const Image& image, IWriter& writer) const override;

		/// @brief 減色と透明度の設定を指定して画像を GIF 形式で書き込みます。
		/// @param image エンコードする画像
		/// @param writer 書き込み先
		/// @param options 保存設定
		/// @return 書き込みに成功した場合 true, それ以外の場合は false
		bool encode(const Image& image, IWriter& writer, const GIFEncodeOptions& options) const;

		/// @brief 画像を GIF 形式にエンコードします。
		/// @param image エンコードする画像
		/// @return エンコードされたデータ。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encode(const Image& image) const override;

		/// @brief 減色と透明度の設定を指定して画像を GIF 形式にエンコードします。
		/// @param image エンコードする画像
		/// @param options 保存設定
		/// @return エンコードされたデータ。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encode(const Image& image, const GIFEncodeOptions& options) const;
	};
}

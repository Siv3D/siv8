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
# include <Siv3D/AnimatedGIFOptions.hpp>
# include <Siv3D/AnimatedImage.hpp>
# include <Siv3D/IImageEncoder.hpp>

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	GIFDither
	//
	////////////////////////////////////////////////////////////////

	/// @brief GIF の減色時に使うディザリング方式
	using GIFDither = ImageDither;

	////////////////////////////////////////////////////////////////
	//
	//	GIFEncodeOptions
	//
	////////////////////////////////////////////////////////////////

	/// @brief GIF 静止画の保存設定
	struct GIFEncodeOptions
	{
		/// @brief 透明色を含む色数の上限（2～256）。透明な画素があるときは透明色に 1 色を使います。
		int32 maxColors = 256;

		/// @brief 色数がパレットに収まらない場合のディザリング方式
		ImageDither dither = ImageDither::FloydSteinberg;

		/// @brief この値未満のアルファ値を透明、それ以外を不透明にします。0 で全画素を不透明にします。
		uint8 alphaThreshold = 128;

		/// @brief 入力画像がアルファ乗算済みか。乗算済みの場合は減色前に未乗算に戻します。
		IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes;
	};

	////////////////////////////////////////////////////////////////
	//
	//	GIFEncoder
	//
	////////////////////////////////////////////////////////////////

	/// @brief GIF 静止画とアニメーション GIF のエンコーダ
	/// @remark 静止画では透明と判定された画素の RGB は破棄します。透明色を含めて GIFEncodeOptions::maxColors 以内なら
	/// 不透明部分の未乗算 RGB を保存し、それを超える場合に減色します。
	/// @remark 静止画の既定は GIFEncodeOptions{}、アニメーションの既定は AnimatedGIFEncodeOptions{} です。
	/// 空の画像や無効な色数・ディザリング方式では書き込みを行いません。
	/// @see @ref image_save_alpha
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
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return 保存に成功した場合 true, それ以外の場合は false
		bool save(ImageView image, FilePathView path, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const override;

		/// @brief 減色と透明度の設定を指定して画像を GIF 形式で保存します。
		/// @param image 保存する画像
		/// @param path 保存先のファイルパス
		/// @param options 保存設定
		/// @return 保存に成功した場合 true, それ以外の場合は false
		bool save(ImageView image, FilePathView path, const GIFEncodeOptions& options) const;

		////////////////////////////////////////////////////////////////
		//
		//	encode
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像を GIF 形式で書き込みます。
		/// @param image エンコードする画像
		/// @param writer 書き込み先
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return 書き込みに成功した場合 true, それ以外の場合は false
		bool encode(ImageView image, IWriter& writer, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const override;

		/// @brief 減色と透明度の設定を指定して画像を GIF 形式で書き込みます。
		/// @param image エンコードする画像
		/// @param writer 書き込み先
		/// @param options 保存設定
		/// @return 書き込みに成功した場合 true, それ以外の場合は false
		bool encode(ImageView image, IWriter& writer, const GIFEncodeOptions& options) const;

		/// @brief 画像を GIF 形式にエンコードします。
		/// @param image エンコードする画像
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return エンコードされたデータ。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encode(ImageView image, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const override;

		/// @brief 減色と透明度の設定を指定して画像を GIF 形式にエンコードします。
		/// @param image エンコードする画像
		/// @param options 保存設定
		/// @return エンコードされたデータ。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encode(ImageView image, const GIFEncodeOptions& options) const;

		////////////////////////////////////////////////////////////////
		//
		//	AnimatedImage
		//
		////////////////////////////////////////////////////////////////

		/// @anchor animated_gif_encode
		/// @brief アニメーション GIF を保存します。失敗時は既存のファイルを保持します。
		/// @param animation 同じサイズの空でないフレームを 1 枚以上持つアニメーション。総再生回数は 0（無限）または 1～65,536 です。
		/// @param path 保存先のファイルパス。使用できるパスと親ディレクトリの扱いは @ref animated_gif_open と同じです。
		/// @param options 保存設定。既定はアルファ乗算済みの入力、共通パレット、Ordered です。
		/// @return 保存に成功した場合は true
		/// @remark 表示時間は各フレーム 0～655.35 秒で、累積時間を 10 ms 単位に丸めます。1 枚だけのときは 1 回再生として保存します。
		/// @remark 全フレームをメモリに保持できない場合は AnimatedGIFWriter で順次出力できます。
		/// @see @ref animated_gif_options
		bool save(const AnimatedImage& animation, FilePathView path, const AnimatedGIFEncodeOptions& options = {}) const;

		/// @brief アニメーション GIF を writer の現在位置から書き込みます。途中で失敗すると書き込んだデータは残ります。
		/// @return 終端まで書き込めた場合は true
		/// @see @ref animated_gif_encode
		bool encode(const AnimatedImage& animation, IWriter& writer, const AnimatedGIFEncodeOptions& options = {}) const;

		/// @brief アニメーション GIF をメモリ上に作成します。
		/// @return エンコードされたデータ。失敗した場合は空の Blob
		/// @see @ref animated_gif_encode
		[[nodiscard]]
		Blob encode(const AnimatedImage& animation, const AnimatedGIFEncodeOptions& options = {}) const;
	};
}

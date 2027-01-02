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
# include <Siv3D/AnimatedImage.hpp>
# include <Siv3D/AnimatedWebPOptions.hpp>
# include <Siv3D/IImageEncoder.hpp>

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	WebPEncoder
	//
	////////////////////////////////////////////////////////////////

	/// @brief WebP の静止画とアニメーションのエンコーダ
	/// @remark 静止画とアニメーションのどちらも、既定でアルファ乗算済みの入力を未乗算に戻して保存します。
	/// @remark save() と encode() は未乗算の RGBA を完全に透明な画素の RGB も含めて可逆圧縮します。
	/// 写真などでファイルサイズを抑えたい場合は saveLossy() または encodeLossy() で RGB を非可逆圧縮できます。
	/// 品質 100 でも RGB の一致は保証されません。アルファ値はどちらの方式でも保持します。
	/// @remark 空の画像、幅または高さが 16,383 ピクセルを超える画像では書き込みを行いません。
	/// @see @ref image_save_alpha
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
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return 保存に成功した場合 true, それ以外の場合は false
		bool save(ImageView image, FilePathView path, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const override;

		////////////////////////////////////////////////////////////////
		//
		//	saveLossy
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像を非可逆圧縮して保存します。
		/// @param image 保存する画像
		/// @param path 保存先のパス
		/// @param quality 品質（0～100 に制限され、大きいほど高画質）
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return 保存に成功した場合 true, それ以外の場合は false
		bool saveLossy(ImageView image, FilePathView path, int32 quality = DefaultQuality, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	encode
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像を可逆圧縮して書き出します。
		/// @param image 書き出す画像
		/// @param writer 書き出し先
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return 書き出しに成功した場合 true, それ以外の場合は false
		bool encode(ImageView image, IWriter& writer, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const override;

		/// @brief 画像を可逆圧縮します。
		/// @param image エンコードする画像
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return WebP データ。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encode(ImageView image, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const override;

		////////////////////////////////////////////////////////////////
		//
		//	encodeLossy
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像を非可逆圧縮して書き出します。
		/// @param image 書き出す画像
		/// @param writer 書き出し先
		/// @param quality 品質（0～100 に制限され、大きいほど高画質）
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return 書き出しに成功した場合 true, それ以外の場合は false
		bool encodeLossy(ImageView image, IWriter& writer, int32 quality = DefaultQuality, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const;

		/// @brief 画像を非可逆圧縮します。
		/// @param image エンコードする画像
		/// @param quality 品質（0～100 に制限され、大きいほど高画質）
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return WebP データ。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encodeLossy(ImageView image, int32 quality = DefaultQuality, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	AnimatedImage
		//
		////////////////////////////////////////////////////////////////

		/// @anchor animated_webp_encode
		/// @brief アニメーション画像を WebP 形式で可逆保存します。失敗時は既存のファイルを保持します。
		/// @param animation 1 枚以上のアニメーション。総再生回数は 0（無限）または 1～65,535。1 枚だけの場合は 1 回です。
		/// @param path 保存先のパス。使用できるパスと親ディレクトリの扱いは @ref animated_webp_open と同じです。
		/// @param options 保存設定
		/// @return 保存に成功した場合は true
		/// @remark 可逆圧縮では直前の画像との差分だけを保存します。同じ画像が続いても枚数と各表示時間を保ちます。
		/// 1 枚ずつ生成しながら保存するときは AnimatedWebPWriter を使います。
		/// @see @ref animated_webp_options
		bool save(const AnimatedImage& animation, FilePathView path, const AnimatedWebPEncodeOptions& options = {}) const;

		/// @anchor animated_webp_lossy
		/// @brief 各フレームの RGB を非可逆圧縮してアニメーション WebP を保存します。失敗時は既存のファイルを保持します。
		/// @param quality 品質（0～100 に制限され、大きいほど高画質）
		/// @return 保存に成功した場合は true
		/// @remark すべてのフレームを全面で保存します。画面の一部だけが変わる場合は可逆圧縮の方が小さくなることがあります。
		/// @see @ref animated_webp_encode
		bool saveLossy(const AnimatedImage& animation, FilePathView path, int32 quality = DefaultQuality,
			const AnimatedWebPEncodeOptions& options = {}) const;

		/// @anchor animated_webp_writer_encode
		/// @brief アニメーション WebP を可逆圧縮して writer の現在位置から書き込みます。
		/// @return 書き込みに成功した場合 true。失敗した場合は出力の一部が残ることがあります。
		/// @remark シークできない出力先では圧縮結果全体をメモリに保持してから書き込みます。
		/// @see @ref animated_webp_encode
		bool encode(const AnimatedImage& animation, IWriter& writer, const AnimatedWebPEncodeOptions& options = {}) const;

		/// @brief アニメーション WebP を可逆圧縮します。
		/// @return WebP データ。失敗した場合は空の Blob
		/// @see @ref animated_webp_encode
		[[nodiscard]]
		Blob encode(const AnimatedImage& animation, const AnimatedWebPEncodeOptions& options = {}) const;

		/// @brief アニメーション WebP を非可逆圧縮して writer の現在位置から書き込みます。
		/// @return 書き込みに成功した場合 true
		/// @see @ref animated_webp_lossy
		/// @see @ref animated_webp_writer_encode
		bool encodeLossy(const AnimatedImage& animation, IWriter& writer, int32 quality = DefaultQuality,
			const AnimatedWebPEncodeOptions& options = {}) const;

		/// @brief アニメーション WebP を非可逆圧縮します。
		/// @return WebP データ。失敗した場合は空の Blob
		/// @see @ref animated_webp_lossy
		[[nodiscard]]
		Blob encodeLossy(const AnimatedImage& animation, int32 quality = DefaultQuality,
			const AnimatedWebPEncodeOptions& options = {}) const;
	};
}

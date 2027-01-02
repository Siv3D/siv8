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
# include <Siv3D/AnimatedPNGOptions.hpp>
# include <Siv3D/IImageEncoder.hpp>
# include <Siv3D/PNGFilter.hpp>
# include <Siv3D/Grid.hpp>

namespace s3d
{	
	////////////////////////////////////////////////////////////////
	//
	//	PNGEncoder
	//
	////////////////////////////////////////////////////////////////

	/// @brief PNG 画像と APNG のエンコーダ
	/// @remark 圧縮レベルは 0（無圧縮）から 9（圧縮率優先）までです。どの設定でも画素値は変わりません。
	/// レベルが範囲外の場合は書き込みを行わずに失敗します。
	/// @remark 連番画像の保存では `save(image, path, PNGFilter::None_, 1)` で処理時間を短縮できる場合があります。
	/// グラデーションや繰り返し模様ではファイルが大きくなることがあります。
	/// @see @ref image_save_alpha
	class PNGEncoder : public IImageEncoder
	{
	public:

		/// @brief Image の既定の圧縮レベル
		static constexpr int32 DefaultCompressionLevel = 2;

		/// @brief 16 ビットグレースケール画像の既定の圧縮レベル
		static constexpr int32 DefaultGray16CompressionLevel = 6;

		////////////////////////////////////////////////////////////////
		//
		//	name
		//
		////////////////////////////////////////////////////////////////

		/// @brief エンコーダの対応形式 `U"PNG"` を返します。
		/// @return 文字列 `U"PNG"`
		[[nodiscard]]
		StringView name() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	imageFormat
		//
		////////////////////////////////////////////////////////////////

		/// @brief PNG 形式を示す ImageFormat を返します。
		/// @return `ImageFormat::PNG`
		[[nodiscard]]
		ImageFormat imageFormat() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	possibleExtensions
		//
		////////////////////////////////////////////////////////////////

		/// @brief PNG 形式のファイルに想定される拡張子一覧 `{ U"png" }` を返します。
		/// @return 配列 `{ U"png" }` 
		[[nodiscard]]
		std::span<const StringView> possibleExtensions() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	save
		//
		////////////////////////////////////////////////////////////////

		/// @brief Image を PNG 形式でエンコードしてファイルに保存します。
		/// @param image エンコードする Image
		/// @param path 保存するファイルのパス
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return 保存に成功した場合 true, それ以外の場合は false
		bool save(ImageView image, FilePathView path, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const override;

		/// @brief Image を PNG 形式でエンコードしてファイルに保存します。
		/// @param image エンコードする Image
		/// @param path 保存するファイルのパス
		/// @param filter フィルタの候補
		/// @param compressionLevel 圧縮レベル（0 ～ 9）
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return 保存に成功した場合 true, それ以外の場合は false
		bool save(ImageView image, FilePathView path, PNGFilter filter, int32 compressionLevel = DefaultCompressionLevel, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const;

		/// @brief 16-bit グレースケールデータ (Grid) を PNG 形式でエンコードしてファイルに保存します。
		/// @param image エンコードする Grid
		/// @param path 保存するファイルのパス
		/// @param filter フィルタの候補
		/// @param compressionLevel 圧縮レベル（0 ～ 9）
		/// @return 保存に成功した場合 true, それ以外の場合は false
		bool save(const Grid<uint16>& image, FilePathView path, PNGFilter filter = PNGFilter::All, int32 compressionLevel = DefaultGray16CompressionLevel) const;

		////////////////////////////////////////////////////////////////
		//
		//	encode
		//
		////////////////////////////////////////////////////////////////

		/// @brief Image を PNG 形式でエンコードして書き出します。
		/// @param image エンコードする Image
		/// @param writer 書き出し先の IWriter インタフェース
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return 書き出しに成功した場合 true, それ以外の場合は false
		bool encode(ImageView image, IWriter& writer, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const override;

		/// @brief Image を PNG 形式でエンコードして書き出します。
		/// @param image エンコードする Image
		/// @param writer 書き出し先の IWriter インタフェース
		/// @param filter フィルタの候補
		/// @param compressionLevel 圧縮レベル（0 ～ 9）
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return 書き出しに成功した場合 true, それ以外の場合は false
		bool encode(ImageView image, IWriter& writer, PNGFilter filter, int32 compressionLevel = DefaultCompressionLevel, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const;

		/// @brief 16-bit グレースケールデータ (Grid) を PNG 形式でエンコードして書き出します。
		/// @param image エンコードする Grid
		/// @param writer 書き出し先の IWriter インタフェース
		/// @param filter フィルタの候補
		/// @param compressionLevel 圧縮レベル（0 ～ 9）
		/// @return 書き出しに成功した場合 true, それ以外の場合は false
		bool encode(const Grid<uint16>& image, IWriter& writer, PNGFilter filter = PNGFilter::All, int32 compressionLevel = DefaultGray16CompressionLevel) const;

		/// @brief Image を PNG 形式でエンコードした結果を Blob で返します。
		/// @param image エンコードする Image
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return PNG データ。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encode(ImageView image, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const override;

		/// @brief Image を PNG 形式でエンコードした結果を Blob で返します。
		/// @param image エンコードする Image
		/// @param filter フィルタの候補
		/// @param compressionLevel 圧縮レベル（0 ～ 9）
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return PNG データ。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encode(ImageView image, PNGFilter filter, int32 compressionLevel = DefaultCompressionLevel, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const;

		/// @brief 16-bit グレースケールデータ (Grid) を PNG 形式でエンコードした結果を Blob で返します。
		/// @param image エンコードする Grid
		/// @param filter フィルタの候補
		/// @param compressionLevel 圧縮レベル（0 ～ 9）
		/// @return PNG データ。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encode(const Grid<uint16>& image, PNGFilter filter = PNGFilter::All, int32 compressionLevel = DefaultGray16CompressionLevel) const;

		////////////////////////////////////////////////////////////////
		//
		//	AnimatedImage
		//
		////////////////////////////////////////////////////////////////

		/// @anchor animated_png_encode
		/// @brief アニメーション画像を APNG 形式で保存します。失敗時は既存のファイルを保持します。
		/// @param animation 同じサイズの空でないフレームを 1 枚以上持つアニメーション。総再生回数は 0（無限）または 1～2,147,483,647 です。
		/// @param path 保存先のファイルパス。使用できるパスと親ディレクトリの扱いは @ref animated_png_open と同じです。
		/// @param options 保存設定。既定ではアルファ乗算済みの入力を想定します。
		/// @return 保存に成功した場合は true
		/// @remark 先頭のフレームは通常の PNG としても読み込めます。1 枚だけでも APNG として保存し、再生回数は 1 回にします。
		/// フレームを生成しながら保存するときは AnimatedPNGWriter を使います。
		/// @see @ref animated_png_options
		bool save(const AnimatedImage& animation, FilePathView path, const AnimatedPNGEncodeOptions& options = {}) const;

		/// @brief APNG を writer の現在位置から書き込みます。シークは不要です。
		/// @return 終端まで書き込めた場合 true。失敗時は出力の一部が残る場合があります。
		/// @see @ref animated_png_encode
		bool encode(const AnimatedImage& animation, IWriter& writer, const AnimatedPNGEncodeOptions& options = {}) const;

		/// @brief アニメーション画像を APNG 形式にエンコードします。
		/// @return エンコードされたデータ。失敗した場合は空の Blob
		/// @see @ref animated_png_encode
		[[nodiscard]]
		Blob encode(const AnimatedImage& animation, const AnimatedPNGEncodeOptions& options = {}) const;
	};
}

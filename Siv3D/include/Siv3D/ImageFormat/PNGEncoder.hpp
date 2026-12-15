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
# include <Siv3D/PNGFilter.hpp>
# include <Siv3D/Grid.hpp>

namespace s3d
{	
	////////////////////////////////////////////////////////////////
	//
	//	PNGEncoder
	//
	////////////////////////////////////////////////////////////////

	/// @brief PNG 形式画像のエンコーダ
	/// @remark 圧縮レベルは 0（無圧縮）から 9（圧縮率優先）までです。どの設定でも画素値は変わりません。
	/// レベルが範囲外の場合は書き込みを行わずに失敗します。
	/// @remark 連番画像の保存では `save(image, path, PNGFilter::None_, 1)` で処理時間を短縮できる場合があります。
	/// グラデーションや繰り返し模様ではファイルが大きくなることがあります。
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
		/// @return 保存に成功した場合 true, それ以外の場合は false
		bool save(const Image& image, FilePathView path) const override;

		/// @brief Image を PNG 形式でエンコードしてファイルに保存します。
		/// @param image エンコードする Image
		/// @param path 保存するファイルのパス
		/// @param filter フィルタの候補
		/// @param compressionLevel 圧縮レベル（0 ～ 9）
		/// @return 保存に成功した場合 true, それ以外の場合は false
		bool save(const Image& image, FilePathView path, PNGFilter filter, int32 compressionLevel = DefaultCompressionLevel) const;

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
		/// @return 書き出しに成功した場合 true, それ以外の場合は false
		bool encode(const Image& image, IWriter& writer) const override;

		/// @brief Image を PNG 形式でエンコードして書き出します。
		/// @param image エンコードする Image
		/// @param writer 書き出し先の IWriter インタフェース
		/// @param filter フィルタの候補
		/// @param compressionLevel 圧縮レベル（0 ～ 9）
		/// @return 書き出しに成功した場合 true, それ以外の場合は false
		bool encode(const Image& image, IWriter& writer, PNGFilter filter, int32 compressionLevel = DefaultCompressionLevel) const;

		/// @brief 16-bit グレースケールデータ (Grid) を PNG 形式でエンコードして書き出します。
		/// @param image エンコードする Grid
		/// @param writer 書き出し先の IWriter インタフェース
		/// @param filter フィルタの候補
		/// @param compressionLevel 圧縮レベル（0 ～ 9）
		/// @return 書き出しに成功した場合 true, それ以外の場合は false
		bool encode(const Grid<uint16>& image, IWriter& writer, PNGFilter filter = PNGFilter::All, int32 compressionLevel = DefaultGray16CompressionLevel) const;

		/// @brief Image を PNG 形式でエンコードした結果を Blob で返します。
		/// @param image エンコードする Image
		/// @return PNG データ。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encode(const Image& image) const override;

		/// @brief Image を PNG 形式でエンコードした結果を Blob で返します。
		/// @param image エンコードする Image
		/// @param filter フィルタの候補
		/// @param compressionLevel 圧縮レベル（0 ～ 9）
		/// @return PNG データ。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encode(const Image& image, PNGFilter filter, int32 compressionLevel = DefaultCompressionLevel) const;

		/// @brief 16-bit グレースケールデータ (Grid) を PNG 形式でエンコードした結果を Blob で返します。
		/// @param image エンコードする Grid
		/// @param filter フィルタの候補
		/// @param compressionLevel 圧縮レベル（0 ～ 9）
		/// @return PNG データ。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encode(const Grid<uint16>& image, PNGFilter filter = PNGFilter::All, int32 compressionLevel = DefaultGray16CompressionLevel) const;
	};
}

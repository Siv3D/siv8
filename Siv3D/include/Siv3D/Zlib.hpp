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
# include <concepts>
# include <span>
# include "Common.hpp"
# include "Blob.hpp"
# include "StringView.hpp"

namespace s3d
{
	/// @brief zlib 形式（RFC 1950）の圧縮と展開
	/// @remark 展開できるのは辞書を必要としない 1 ストリームです。途中で切れた入力や末尾に余分なデータがある入力は受け付けません。
	namespace Zlib
	{
		/// @brief 最小の圧縮レベル（速度優先）
		inline constexpr int32 MinCompressionLevel = 1;

		/// @brief 既定の圧縮レベル
		inline constexpr int32 DefaultCompressionLevel = 6;

		/// @brief 最大の圧縮レベル（圧縮率優先）
		inline constexpr int32 MaxCompressionLevel = 9;

		/// @brief メモリへの展開設定
		struct DecompressOptions
		{
			/// @brief 展開後のデータのバイト数の上限（既定は 512 MiB）
			uint64 maxOutputBytes = (512ull * 1024 * 1024);
		};

		/// @brief ファイルへの展開設定
		struct DecompressFileOptions
		{
			/// @brief 展開後のデータのバイト数の上限（既定は 8 GiB）
			uint64 maxOutputBytes = (8ull * 1024 * 1024 * 1024);
		};

		////////////////////////////////////////////////////////////////
		//
		//	Compress
		//
		////////////////////////////////////////////////////////////////

		/// @brief バイナリデータを zlib 形式に圧縮します。
		/// @param input 圧縮するデータ（Blob も渡せます）
		/// @param compressionLevel 圧縮レベル（1 ～ 9）
		/// @return 圧縮されたデータ。失敗した場合は空の Blob
		/// @remark `Byte data[N]` に対する `Compress(data, 9)` は、バイト数と圧縮レベルの取り違えを防ぐため使用できません。
		/// 配列全体をレベル 9 で圧縮するには `Compress(std::span{ data }, 9)`、
		/// 先頭 n バイトを既定レベルで圧縮するには `Compress(std::span{ data }.first(n))` を使います（n は 0 ～ N）。
		[[nodiscard]]
		Blob Compress(std::span<const Byte> input, int32 compressionLevel = DefaultCompressionLevel);

		/// @brief バイナリデータを zlib 形式に圧縮します。
		/// @param input 圧縮するデータ
		/// @param dst 圧縮結果の格納先。入力と重なる場合を含め、失敗した場合は空になります。
		/// @param compressionLevel 圧縮レベル（1 ～ 9）
		/// @return 圧縮に成功した場合 true, それ以外の場合は false
		bool Compress(std::span<const Byte> input, Blob& dst, int32 compressionLevel = DefaultCompressionLevel);

		/// @brief 指定したメモリ範囲を zlib 形式に圧縮します。
		/// @param data 圧縮するデータの先頭ポインタ
		/// @param size データのサイズ（バイト）
		/// @param compressionLevel 圧縮レベル（1 ～ 9）
		/// @return 圧縮されたデータ。失敗した場合は空の Blob
		[[nodiscard]]
		Blob Compress(const void* data, size_t size, int32 compressionLevel = DefaultCompressionLevel);

		template <size_t N, std::integral Size>
		Blob Compress(const Byte (&)[N], Size) = delete;

		/// @brief バイト配列の先頭から指定したバイト数を zlib 形式に圧縮します。
		/// @param data 圧縮する配列
		/// @param size データのサイズ（0 ～ N バイト）
		/// @param compressionLevel 圧縮レベル（1 ～ 9）
		/// @return 圧縮されたデータ。失敗した場合は空の Blob
		template <size_t N, std::integral Size>
		[[nodiscard]]
		Blob Compress(const Byte (&data)[N], Size size, int32 compressionLevel);

		/// @brief 指定したメモリ範囲を zlib 形式に圧縮します。
		/// @param data 圧縮するデータの先頭ポインタ
		/// @param size データのサイズ（バイト）
		/// @param dst 圧縮結果の格納先。入力と重なる場合を含め、失敗した場合は空になります。
		/// @param compressionLevel 圧縮レベル（1 ～ 9）
		/// @return 圧縮に成功した場合 true, それ以外の場合は false
		bool Compress(const void* data, size_t size, Blob& dst, int32 compressionLevel = DefaultCompressionLevel);

		////////////////////////////////////////////////////////////////
		//
		//	Decompress
		//
		////////////////////////////////////////////////////////////////

		/// @brief zlib 形式のデータを展開します。
		/// @param input 圧縮されたデータ（Blob も渡せます）
		/// @param options 展開設定
		/// @return 展開されたデータ。失敗した場合も空の Blob を返すため、空データと区別するには格納先を指定してください。
		[[nodiscard]]
		Blob Decompress(std::span<const Byte> input, DecompressOptions options = {});

		/// @brief zlib 形式のデータを展開します。
		/// @param input 圧縮されたデータ
		/// @param dst 展開結果の格納先。入力と重なる場合を含め、失敗した場合は空になります。
		/// @param options 展開設定
		/// @return 上限以内で展開に成功した場合 true, それ以外の場合は false
		bool Decompress(std::span<const Byte> input, Blob& dst, DecompressOptions options = {});

		/// @brief 指定したメモリ範囲の zlib 形式のデータを展開します。
		/// @param data 圧縮されたデータの先頭ポインタ
		/// @param size データのサイズ（バイト）
		/// @param options 展開設定
		/// @return 展開されたデータ。失敗した場合も空の Blob
		[[nodiscard]]
		Blob Decompress(const void* data, size_t size, DecompressOptions options = {});

		/// @brief 指定したメモリ範囲の zlib 形式のデータを展開します。
		/// @param data 圧縮されたデータの先頭ポインタ
		/// @param size データのサイズ（バイト）
		/// @param dst 展開結果の格納先。入力と重なる場合を含め、失敗した場合は空になります。
		/// @param options 展開設定
		/// @return 上限以内で展開に成功した場合 true, それ以外の場合は false
		bool Decompress(const void* data, size_t size, Blob& dst, DecompressOptions options = {});

		////////////////////////////////////////////////////////////////
		//
		//	CompressFileToFile
		//
		////////////////////////////////////////////////////////////////

		/// @anchor zlib_file_output
		/// @brief ファイルを分割して読み込み、zlib 形式で保存します。
		/// @param inputPath 圧縮するファイルのパス
		/// @param outputPath 新規ファイルのパス（`U"output/data.z"` など）
		/// @param compressionLevel 圧縮レベル（1 ～ 9）
		/// @return 保存に成功した場合 true, 保存先がすでに存在する場合や処理に失敗した場合は false
		/// @remark 圧縮に失敗した場合、保存先に圧縮途中のファイルは残りません。
		[[nodiscard]]
		bool CompressFileToFile(FilePathView inputPath, FilePathView outputPath, int32 compressionLevel = DefaultCompressionLevel);

		////////////////////////////////////////////////////////////////
		//
		//	DecompressFileToFile
		//
		////////////////////////////////////////////////////////////////

		/// @brief zlib 形式のファイルを分割して読み込み、展開結果を保存します。
		/// @param inputPath 展開するファイルのパス
		/// @param outputPath 新規ファイルのパス（`U"output/data.bin"` など）
		/// @param options 展開設定
		/// @return 上限以内で保存に成功した場合 true, 保存先がすでに存在する場合や処理に失敗した場合は false
		/// @remark 展開に失敗した場合、保存先に展開途中のファイルは残りません。
		/// @see @ref zlib_file_output
		[[nodiscard]]
		bool DecompressFileToFile(FilePathView inputPath, FilePathView outputPath, DecompressFileOptions options = {});
	}
}

# include "detail/Zlib.ipp"

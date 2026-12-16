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
# include "Common.hpp"
# include "Optional.hpp"
# include "String.hpp"

namespace s3d
{
	/// @brief ZIP 内の圧縮方式
	enum class ZIPCompression : uint8
	{
		Store,       //!< 無圧縮
		Deflate,     //!< Deflate
		Unsupported, //!< 未対応の方式
	};

	/// @brief ZIP 内の暗号化方式
	enum class ZIPEncryption : uint8
	{
		Unencrypted,
		ZipCrypto,
		AES128,
		AES192,
		AES256,
		Unsupported,
	};

	/// @brief ZIP 内の項目の種類
	enum class ZIPEntryType : uint8
	{
		File,
		Directory,
		Other, //!< リンクや特殊ファイルなど、展開できない項目
	};

	/// @brief ZIP の中央ディレクトリに記録された項目
	struct ZIPEntry
	{
		/// @brief ZIP 内の名前。展開先としての妥当性は保証されません。
		String name;

		ZIPEntryType type = ZIPEntryType::File;
		ZIPCompression compression = ZIPCompression::Store;
		ZIPEncryption encryption = ZIPEncryption::Unencrypted;

		/// @brief 暗号化の付加情報を含む格納サイズ（バイト）
		uint64 compressedSize = 0;

		/// @brief 展開後のサイズ（バイト）
		uint64 uncompressedSize = 0;
	};

	/// @brief ZIP の操作結果
	enum class ZIPErrorCode : uint8
	{
		OK,
		NotOpen,                      //!< 開かれていない
		IOError,                      //!< 入出力または保存の確定に失敗
		CorruptData,                  //!< ZIP の形式、サイズまたはデータが不正
		Unsupported,                  //!< 未対応の形式、方式または項目の種類
		EntryNotFound,                //!< 指定した名前または番号の項目がない
		DuplicateEntry,               //!< 同名項目やファイルとディレクトリの競合
		InvalidName,                  //!< 名前の変換または出力先としての検査に失敗
		DestinationExists,            //!< 出力先がすでに存在する
		LimitExceeded,                //!< 項目数、サイズなどの上限を超えた
		PasswordRequired,             //!< 暗号化された項目にパスワードが指定されていない
		InvalidPassword,              //!< パスワードの文字列が不正
		InvalidPasswordOrCorruptData, //!< パスワードの誤りまたは暗号化されたデータの破損
	};

	/// @brief ZIP の操作で発生したエラー
	struct ZIPError
	{
		ZIPErrorCode code = ZIPErrorCode::OK;

		/// @brief エラーの対象が特定できる場合は 0 から始まる項目番号
		Optional<size_t> entryIndex = none;
	};

	/// @brief ZIP を開くときの設定
	struct ZIPReaderOptions
	{
		/// @brief 項目数の上限
		size_t maxEntries = 100'000;

		/// @brief 中央ディレクトリのサイズの上限（バイト）
		uint64 maxCentralDirectoryBytes = (64ull * 1024 * 1024);

		/// @brief UTF-8 フラグも有効な Unicode Path 拡張もない名前を UTF-8 の代わりに CP932 として読む
		bool useCP932 = false;
	};

	/// @anchor zip_password
	/// @brief ZIP のメモリ展開設定
	/// @remark パスワードは UTF-8 で使用します。空文字列、NUL、不正な文字、AES で 128 バイトを超える文字列は指定できません。
	/// @remark 暗号化されていない項目にはパスワードを使用しません。
	struct ZIPExtractOptions
	{
		Optional<String> password = none;

		/// @brief 1 項目を展開したサイズの上限（バイト）
		uint64 maxOutputBytes = (512ull * 1024 * 1024);
	};

	/// @brief ZIP のディスク展開設定
	struct ZIPDiskOptions
	{
		/// @brief 暗号化された各項目に使う共通のパスワード
		/// @see @ref zip_password
		Optional<String> password = none;

		/// @brief 1 回の操作で展開する合計サイズの上限（バイト）
		uint64 maxOutputBytes = (8ull * 1024 * 1024 * 1024);

		/// @brief extractToFile() で既存ファイルの置換を許可するか。一括・選択展開では常に新規作成します。
		bool overwrite = false;
	};

	/// @brief 新規 ZIP の作成設定
	struct ZIPWriterOptions
	{
		/// @brief 省略すると暗号化せず、指定すると各ファイルを WinZip AES-256 で暗号化します。
		/// @see @ref zip_password
		Optional<String> password = none;

		/// @brief 保存に成功したとき既存の ZIP ファイルの置換を許可するか
		bool overwrite = false;
	};
}

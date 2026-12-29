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
# include <memory>
# include "ZIPTypes.hpp"
# include "MemoryReader.hpp"
# include "Result.hpp"

namespace s3d
{
	/// @brief ZIP アーカイブを読み込みます。
	/// @remark Store と Deflate、従来の ZipCrypto と WinZip AES に対応します。分割 ZIP は対象外です。
	/// @remark 中央ディレクトリ末尾の電子署名レコードを読み飛ばします。署名は検証しません。
	/// @remark 同一インスタンスの並行操作はできません。操作の失敗時は Result の error() で原因を取得できます。
	class ZIPReader
	{
	public:

		[[nodiscard]]
		ZIPReader() noexcept;

		/// @brief ZIP ファイルを開きます。失敗時は error() で原因を確認できます。
		[[nodiscard]]
		explicit ZIPReader(FilePathView path, const ZIPReaderOptions& options = {});

		/// @brief シーク可能な Reader を所有し、現在位置から末尾までを ZIP として開きます。
		/// @remark MemoryViewReader の参照先は close() まで変更・解放しないでください。
		[[nodiscard]]
		explicit ZIPReader(std::unique_ptr<IReader> reader, const ZIPReaderOptions& options = {});

		/// @brief Reader をムーブして現在位置から開きます。
		template <ReaderObject Reader>
		[[nodiscard]]
		explicit ZIPReader(Reader&& reader, const ZIPReaderOptions& options = {});

		ZIPReader(const ZIPReader&) = delete;
		ZIPReader& operator =(const ZIPReader&) = delete;
		ZIPReader(ZIPReader&&) noexcept;
		ZIPReader& operator =(ZIPReader&&) noexcept;
		~ZIPReader();

		/// @brief 現在の入力を閉じ、ZIP ファイルを開いて一覧を読み込みます。
		/// @return 成功または開けなかった原因
		[[nodiscard]]
		Result<void, ZIPError> open(FilePathView path, const ZIPReaderOptions& options = {});

		/// @brief 現在の入力を閉じ、Reader の所有権を取得して現在位置から開きます。
		[[nodiscard]]
		Result<void, ZIPError> open(std::unique_ptr<IReader> reader, const ZIPReaderOptions& options = {});

		/// @brief 現在の入力を閉じ、Reader をムーブして現在位置から開きます。
		template <ReaderObject Reader>
		[[nodiscard]]
		Result<void, ZIPError> open(Reader&& reader, const ZIPReaderOptions& options = {});

		/// @brief 入力と項目一覧を解放します。
		void close() noexcept;

		[[nodiscard]]
		bool isOpen() const noexcept;

		/// @return isOpen() と同じ値
		[[nodiscard]]
		explicit operator bool() const noexcept;

		/// @return 直近のオープン時のエラー。成功時は ZIPErrorCode::OK
		[[nodiscard]]
		ZIPError error() const noexcept;

		/// @brief 格納順の一覧を返します。開いていない場合は空です。
		/// @remark 参照は close() または次の open() で無効になります。
		[[nodiscard]]
		const Array<ZIPEntry>& entries() const noexcept;

		/// @anchor zip_extract
		/// @brief ファイルを検証してメモリに展開します。
		/// @param name 大文字小文字を区別して完全一致する ZIP 内の名前。同名が複数あれば失敗します。
		/// @param options 展開設定
		/// @return 展開したデータまたはエラー。空ファイルの成功時は空の Blob
		[[nodiscard]]
		Result<Blob, ZIPError> extractToBlob(StringView name, const ZIPExtractOptions& options = {});

		/// @brief entries() の 0 から始まる番号でファイルを展開します。
		/// @see @ref zip_extract
		[[nodiscard]]
		Result<Blob, ZIPError> extractToBlob(size_t index, const ZIPExtractOptions& options = {});

		/// @brief dst の容量を再利用して展開します。失敗時は dst を空にします。
		/// @pre dst と入力の領域は重ならないこと。
		/// @see @ref zip_extract
		[[nodiscard]]
		Result<void, ZIPError> extractToBlob(StringView name, Blob& dst, const ZIPExtractOptions& options = {});

		/// @brief 項目番号で展開します。失敗時は dst を空にします。
		/// @pre dst と入力の領域は重ならないこと。
		[[nodiscard]]
		Result<void, ZIPError> extractToBlob(size_t index, Blob& dst, const ZIPExtractOptions& options = {});

		/// @brief 展開したデータを所有する Reader を返します。空ファイルでは成功時も Reader は閉じています。
		/// @see @ref zip_extract
		[[nodiscard]]
		Result<MemoryReader, ZIPError> extract(StringView name, const ZIPExtractOptions& options = {});

		/// @brief 項目番号で展開したデータを所有する Reader を返します。
		[[nodiscard]]
		Result<MemoryReader, ZIPError> extract(size_t index, const ZIPExtractOptions& options = {});

		/// @anchor zip_disk
		/// @brief 展開結果を検証してから指定したファイルに保存します。既定では保存先がすでに存在すると失敗します。
		/// @param name ZIP 内の名前
		/// @param path アプリが管理する保存先のファイルパス。リソースパスや、シンボリックリンク・ジャンクションを含むパスは指定できません。
		/// @param options 展開設定。`overwrite` が true の場合、成功時にだけ既存のファイルを置き換えます。
		/// @return 成功または展開できなかった原因
		/// @remark 必要な親ディレクトリは自動で作成し、失敗時にも削除しません。
		[[nodiscard]]
		Result<void, ZIPError> extractToFile(StringView name, FilePathView path, const ZIPDiskOptions& options = {});

		/// @brief 項目番号でファイルに展開します。
		/// @see @ref zip_disk
		[[nodiscard]]
		Result<void, ZIPError> extractToFile(size_t index, FilePathView path, const ZIPDiskOptions& options = {});

		/// @anchor zip_directory
		/// @brief 全件の展開に成功したときだけ新しいディレクトリを公開します。
		/// @param directory アプリが管理する場所に作成する新規ディレクトリのパス。リソースパスや、シンボリックリンク・ジャンクションを含むパスは指定できません。
		/// @param options 展開設定
		/// @return 成功または展開できなかった原因。既存のパスや、リンク、不正な名前、出力先の衝突はエラー
		/// @remark 必要な親ディレクトリは自動で作成し、展開に失敗しても削除しません。
		[[nodiscard]]
		Result<void, ZIPError> extractAll(FilePathView directory, const ZIPDiskOptions& options = {});

		/// @brief entries() から選んだ項目番号だけを展開します。ディレクトリの指定に子孫は含みません。
		/// @see @ref zip_directory
		[[nodiscard]]
		Result<void, ZIPError> extractFiles(std::span<const size_t> indices, FilePathView directory, const ZIPDiskOptions& options = {});

	private:

		class Detail;
		std::unique_ptr<Detail> pImpl;
		ZIPError m_error;
	};
}

# include "detail/ZIPReader.ipp"

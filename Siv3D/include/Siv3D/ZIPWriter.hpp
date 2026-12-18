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
# include "MemoryWriter.hpp"
# include "Result.hpp"

namespace s3d
{
	/// @brief ZIP アーカイブを新規作成します。
	/// @remark 暗号化しても項目名とサイズは公開されます。同一インスタンスの並行操作はできません。
	/// @remark 追加に失敗した場合や close() せずに破棄した場合は出力を取り消します。
	class ZIPWriter
	{
	public:

		[[nodiscard]]
		ZIPWriter() noexcept;

		/// @brief ファイルへの保存を開始します。失敗時は error() で原因を確認できます。
		/// @see @ref zip_file_output
		[[nodiscard]]
		explicit ZIPWriter(FilePathView path, const ZIPWriterOptions& options = {});

		/// @brief 空の MemoryWriter への保存を開始します。
		[[nodiscard]]
		explicit ZIPWriter(MemoryWriter& writer, const ZIPWriterOptions& options = {});

		ZIPWriter(const ZIPWriter&) = delete;
		ZIPWriter& operator =(const ZIPWriter&) = delete;
		ZIPWriter(ZIPWriter&&) noexcept;
		ZIPWriter& operator =(ZIPWriter&&) noexcept;
		~ZIPWriter();

		/// @anchor zip_file_output
		/// @brief 未確定の出力を取り消し、ファイルへの保存を開始します。
		/// @param path アプリが管理する保存先のファイルパス。シンボリックリンクやジャンクションを含むパス、リソースは指定できません。
		/// @param options 作成設定。既存ファイルは既定で保持します。
		/// @return 成功または保存を開始できなかった原因
		/// @remark 必要な親ディレクトリを自動作成します。作成したディレクトリは失敗・取り消し時も残ります。
		[[nodiscard]]
		Result<void, ZIPError> open(FilePathView path, const ZIPWriterOptions& options = {});

		/// @brief 未確定の出力を取り消し、空の MemoryWriter を借りて保存を開始します。
		/// @remark close() または cancel() まで writer を変更・破棄しないでください。成功後に writer.extractBlob() で取得できます。
		[[nodiscard]]
		Result<void, ZIPError> open(MemoryWriter& writer, const ZIPWriterOptions& options = {});

		[[nodiscard]]
		bool isOpen() const noexcept;

		/// @return isOpen() と同じ値
		[[nodiscard]]
		explicit operator bool() const noexcept;

		/// @return 直近の操作のエラー。成功時は ZIPErrorCode::OK
		[[nodiscard]]
		ZIPError error() const noexcept;

		/// @anchor zip_add
		/// @brief メモリ上のデータをファイルとして追加します。
		/// @param name ZIP 内の UTF-8 で格納する相対名。区切りは / で、親参照、Windows の予約名、重複やファイルとディレクトリの競合は不可
		/// @param bytes 追加するバイト列。空も可。戻った後は保持しません。
		/// @param compression 圧縮方式。既定は Deflate のレベル 6
		/// @return 成功または追加できなかった原因
		/// @remark PNG のように圧縮済みのデータには Store を指定すると、再圧縮を省けます。
		[[nodiscard]]
		Result<void, ZIPError> add(StringView name, std::span<const Byte> bytes, ZIPCompression compression = ZIPCompression::Deflate);

		/// @brief sourcePath の内容を分割して読み込み、name という名前で追加します。
		/// @see @ref zip_add
		[[nodiscard]]
		Result<void, ZIPError> addFile(StringView name, FilePathView sourcePath, ZIPCompression compression = ZIPCompression::Deflate);

		/// @brief 空のディレクトリを登録します。末尾の / は省略できます。
		/// @see @ref zip_add
		[[nodiscard]]
		Result<void, ZIPError> addDirectory(StringView name);

		/// @brief ZIP を完成させて保存を確定します。
		/// @return 成功またはエラー。失敗時は既存ファイルを保持し、借りている MemoryWriter は空にします。
		[[nodiscard]]
		Result<void, ZIPError> close();

		/// @brief 未確定の出力を破棄し、借りている MemoryWriter は空にします。
		void cancel() noexcept;

	private:

		class Detail;
		std::unique_ptr<Detail> pImpl;
		ZIPError m_error;

		Result<void, ZIPError> finishOperation(ZIPError error);
	};
}

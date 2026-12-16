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
# include "Common.hpp"
# include "Byte.hpp"
# include "String.hpp"
# include "MappedMemoryView.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	ReadOnlyMemoryMappedFile
	//
	////////////////////////////////////////////////////////////////

	/// @brief 読み取り専用のファイルとそのマップを所有します。
	/// @remark 同時にマップできるのは 1 範囲です。返される `MappedMemoryView` は所有権を持たず、アンマップ・クローズ・破棄で無効になります。
	/// @remark オープン中に、外部からファイルのサイズを変更しないでください。
	class ReadOnlyMemoryMappedFile
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デフォルトコンストラクタ
		[[nodiscard]]
		ReadOnlyMemoryMappedFile() noexcept;

		/// @brief メモリマップトファイルをオープンします。
		/// @param path ファイルパス
		/// @see open()
		[[nodiscard]]
		explicit ReadOnlyMemoryMappedFile(FilePathView path);

		ReadOnlyMemoryMappedFile(const ReadOnlyMemoryMappedFile& other) = delete;

		/// @brief ファイルとマップの所有権を移します。取得済みの範囲はムーブ先がアンマップするまで存続します。
		/// @param other ムーブする ReadOnlyMemoryMappedFile。ムーブ元は閉じた状態となり、再オープンできます。
		ReadOnlyMemoryMappedFile(ReadOnlyMemoryMappedFile&& other) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	(destructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デストラクタ
		~ReadOnlyMemoryMappedFile();

		////////////////////////////////////////////////////////////////
		//
		//	operator =
		//
		////////////////////////////////////////////////////////////////

		ReadOnlyMemoryMappedFile& operator =(const ReadOnlyMemoryMappedFile& other) = delete;

		/// @brief 現在のファイルを閉じ、ファイルとマップの所有権を移します。
		/// @remark 自己ムーブ代入では状態を変更しません。
		/// @param other ムーブする ReadOnlyMemoryMappedFile。自己代入以外では、ムーブ元は閉じた状態となり、再オープンできます。
		/// @return *this
		ReadOnlyMemoryMappedFile& operator =(ReadOnlyMemoryMappedFile&& other) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	open
		//
		////////////////////////////////////////////////////////////////

		/// @brief メモリマップトファイルをオープンします。
		/// @param path 通常ファイルまたは Resource() のパス。空のパスや NUL を含むパスは受け付けません。
		/// @return ファイルのオープンに成功した場合 true, それ以外の場合は false
		/// @remark 現在のファイルとマップを置き換えます。false を返した場合は閉じた状態になります。
		bool open(FilePathView path);

		////////////////////////////////////////////////////////////////
		//
		//	close
		//
		////////////////////////////////////////////////////////////////

		/// @brief メモリマップトファイルをクローズします。
		/// @remark マップ中であれば自動的にアンマップします。
		void close();

		////////////////////////////////////////////////////////////////
		//
		//	isOpen
		//
		////////////////////////////////////////////////////////////////

		/// @brief メモリマップトファイルがオープンしているかを返します。
		/// @return メモリマップトファイルがオープンしている場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isOpen() const;

		////////////////////////////////////////////////////////////////
		//
		//	operator bool
		//
		////////////////////////////////////////////////////////////////

		/// @brief メモリマップトファイルがオープンしているかを返します。
		/// @return メモリマップトファイルがオープンしている場合 true, それ以外の場合は false
		/// @remark `isOpen()` と同じです。
		[[nodiscard]]
		explicit operator bool() const;

		////////////////////////////////////////////////////////////////
		//
		//	isMapped
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在マップしている範囲があるかを返します。
		/// @return マップ中の場合 true, それ以外の場合は false
		/// @remark 以前に取得した個々の範囲の有効性は判定できません。
		[[nodiscard]]
		bool isMapped() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	map
		//
		////////////////////////////////////////////////////////////////

		/// @brief メモリマップトファイルの指定した範囲をマップします。
		/// @param offset マップする範囲の先頭位置（バイト）。size() 未満である必要があります。
		/// @param requestSize マップするバイト数。ファイルの終端までの残りバイト数に制限されます。
		/// @return マップされた範囲。未オープン、マップ済み、requestSize が 0、offset >= size()、または OS の処理が失敗した場合は { nullptr, 0 }。
		/// @remark 必要なバイト数が決まっているときは、戻り値の size を確認してください。失敗した再マップは既存のマップを保持します。
		[[nodiscard]]
		MappedMemoryView map(size_t offset, size_t requestSize) &;

		MappedMemoryView map(size_t offset, size_t requestSize) && = delete;

		////////////////////////////////////////////////////////////////
		//
		//	mapAll
		//
		////////////////////////////////////////////////////////////////

		/// @brief メモリマップトファイル全体をマップします。
		/// @return map(0, size()) の結果。空のファイルは { nullptr, 0 }。
		[[nodiscard]]
		MappedMemoryView mapAll() &;

		MappedMemoryView mapAll() && = delete;

		////////////////////////////////////////////////////////////////
		//
		//	unmap
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在の範囲をアンマップします。ファイルは開いたままで、再びマップできます。
		/// @remark マップしていない場合は何もしません。解除に失敗した場合は isMapped() が true のままになり、再試行できます。
		void unmap();

		////////////////////////////////////////////////////////////////
		//
		//	size
		//
		////////////////////////////////////////////////////////////////

		/// @brief メモリマップトファイルのサイズを返します。
		/// @return オープン時のファイルサイズ（バイト）。閉じた状態では 0。
		[[nodiscard]]
		int64 size() const;

		////////////////////////////////////////////////////////////////
		//
		//	path
		//
		////////////////////////////////////////////////////////////////

		/// @brief メモリマップトファイルのパスを返します。
		/// @return 開いているファイルのフルパス。閉じた状態では空の文字列への参照。
		[[nodiscard]]
		const FilePath& path() const&;

		const FilePath& path() const&& = delete;

	private:

		class ReadOnlyMemoryMappedFileDetail;

		std::unique_ptr<ReadOnlyMemoryMappedFileDetail> pImpl;
	};
}

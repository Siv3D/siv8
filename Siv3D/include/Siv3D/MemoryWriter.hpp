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
# include <cstring>
# include <functional>
# include <utility>
# include "Common.hpp"
# include "IWriter.hpp"
# include "Blob.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	MemoryWriter
	//
	////////////////////////////////////////////////////////////////

	/// @brief メモリへのバイナリデータ書き出し
	class MemoryWriter : public IWriter
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		MemoryWriter() = default;

		[[nodiscard]]
		explicit constexpr MemoryWriter(Arg::reserve_<size_t> reserveSizeBytes);

		[[nodiscard]]
		MemoryWriter(const MemoryWriter&) = default;

		/// @brief 内容と位置を移動し、移動元を空にして位置を 0 に戻します。
		[[nodiscard]]
		constexpr MemoryWriter(MemoryWriter&& other) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator =
		//
		////////////////////////////////////////////////////////////////

		MemoryWriter& operator =(const MemoryWriter&) = default;

		/// @brief 内容と位置を移動し、移動元を空にして位置を 0 に戻します。自己代入では何もしません。
		constexpr MemoryWriter& operator =(MemoryWriter&& other) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isOpen
		//
		////////////////////////////////////////////////////////////////

		/// @brief Writer にデータを書き込むことができるかを返します。
		/// @return 常に true
		[[nodiscard]]
		constexpr bool isOpen() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	operator bool
		//
		////////////////////////////////////////////////////////////////

		/// @brief Writer にデータを書き込むことができるかを返します。
		/// @return 常に true
		[[nodiscard]]
		constexpr explicit operator bool() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	size
		//
		////////////////////////////////////////////////////////////////

		/// @brief 書き込まれたデータのサイズ（バイト）を返します。
		/// @return 書き込まれたデータのサイズ（バイト）
		[[nodiscard]]
		constexpr int64 size() const override;

		////////////////////////////////////////////////////////////////
		//
		//	getPos
		//
		////////////////////////////////////////////////////////////////

		/// @brief 書き込み位置を返します。
		/// @return 書き込み位置
		[[nodiscard]]
		constexpr int64 getPos() const override;

		////////////////////////////////////////////////////////////////
		//
		//	setPos
		//
		////////////////////////////////////////////////////////////////

		/// @brief 書き込み位置を変更します。
		/// @param pos 0 以上の新しい書き込み位置。末尾より先を指定した場合は、次の書き込み時に隙間を 0 で埋めます。
		/// @return 書き込み位置の変更に成功した場合 true, それ以外の場合は false
		constexpr bool setPos(int64 pos) override;

		////////////////////////////////////////////////////////////////
		//
		//	seekToEnd
		//
		////////////////////////////////////////////////////////////////

		/// @brief 書き込み位置をデータの末尾に移動します。
		/// @return 新しい書き込み位置
		constexpr int64 seekToEnd();

		////////////////////////////////////////////////////////////////
		//
		//	write
		//
		////////////////////////////////////////////////////////////////

		/// @brief データを書き込みます。
		/// @param src 書き込むデータの先頭ポインタ。自身の Blob 内の範囲も指定できます。
		/// @param sizeBytes 書き込むデータのサイズ（バイト）
		/// @return 書き込んだバイト数。sizeBytes が 0 以下なら何もせず 0
		/// @pre sizeBytes が正の場合は src からそのバイト数を読み取れること。
		[[nodiscard]]
		int64 write(const void* src, int64 sizeBytes) override;

		/// @brief データを書き込みます。
		/// @param src 書き込むデータ
		/// @return 書き込みに成功した場合 true, それ以外の場合は false
		/// @see @ref binary_write_values "書き込める値の型"
		[[nodiscard]]
		bool write(const detail::BinaryWriteSource auto& src);

		////////////////////////////////////////////////////////////////
		//
		//	extractBlob
		//
		////////////////////////////////////////////////////////////////

		/// @brief 書き込んだデータを Blob として受け取ります。
		/// @return 書き込んだデータ
		/// @remark 受け取った後は、Writer は空になります。
		[[nodiscard]]
		constexpr Blob extractBlob() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	getBlob
		//
		////////////////////////////////////////////////////////////////

		/// @brief 書き込んだデータへの参照を返します。
		/// @return 書き込んだデータへの参照
		[[nodiscard]]
		constexpr const Blob& getBlob() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	reserve
		//
		////////////////////////////////////////////////////////////////

		/// @brief 書き込み先のメモリをあらかじめ確保します。
		/// @param sizeBytes 確保するメモリのサイズ（バイト）
		constexpr void reserve(size_t sizeBytes);

		////////////////////////////////////////////////////////////////
		//
		//	clear
		//
		////////////////////////////////////////////////////////////////

		/// @brief 書き込んだ内容をすべてクリアします。
		constexpr void clear();

		////////////////////////////////////////////////////////////////
		//
		//	shrink_to_fit
		//
		////////////////////////////////////////////////////////////////

		/// @brief 書き込み先のメモリをデータのサイズに合わせて縮小します。
		constexpr void shrink_to_fit();

		////////////////////////////////////////////////////////////////
		//
		//	release
		//
		////////////////////////////////////////////////////////////////

		/// @brief 書き込んだ内容をすべてクリアし、メモリを解放します。
		/// @remark `clear()` と `shrink_to_fit()` を呼び出します。
		constexpr void release();

	private:

		Blob m_blob;

		int64 m_writePos = 0;
	};
}

# include "detail/MemoryWriter.ipp"

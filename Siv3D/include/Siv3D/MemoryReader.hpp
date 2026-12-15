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
# include <utility>
# include "Common.hpp"
# include "IReader.hpp"
# include "Blob.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	MemoryReader
	//
	////////////////////////////////////////////////////////////////

	/// @brief メモリ上のバイナリデータを読み込む Reader クラス
	class MemoryReader : public IReader
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 空の Reader を作成します。
		[[nodiscard]]
		MemoryReader() = default;

		/// @brief データと読み込み位置をコピーします。
		/// @param other コピー元
		[[nodiscard]]
		MemoryReader(const MemoryReader& other) = default;

		/// @brief データと読み込み位置をムーブします。
		/// @param other ムーブ元。ムーブ後は空になり、読み込み位置は 0 になります。
		[[nodiscard]]
		constexpr MemoryReader(MemoryReader&& other) noexcept;

		/// @brief メモリ上のデータをコピーして所有します。
		/// @param data コピー元。size_bytes が 0 の場合は nullptr を指定できます。
		/// @param size_bytes コピーするバイト数。INT64_MAX 以下である必要があります。
		/// @pre size_bytes が正の場合、data はそのバイト数の読み取り可能な領域を指す必要があります。
		[[nodiscard]]
		MemoryReader(const void* data, size_t size_bytes);

		/// @brief Blob のデータをコピーして所有します。
		/// @param blob コピー元
		/// @throws std::bad_alloc データ用のメモリを確保できない場合
		[[nodiscard]]
		explicit constexpr MemoryReader(const Blob& blob);

		/// @brief Blob のデータの所有権を受け取ります。
		/// @param blob ムーブ元
		[[nodiscard]]
		explicit constexpr MemoryReader(Blob&& blob) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator =
		//
		////////////////////////////////////////////////////////////////

		/// @brief データと読み込み位置をコピーします。
		/// @param other コピー元
		/// @return *this
		MemoryReader& operator =(const MemoryReader& other) = default;

		/// @brief データと読み込み位置をムーブします。
		/// @param other ムーブ元。自己代入以外では、ムーブ後は空になり、読み込み位置は 0 になります。
		/// @remark 自己ムーブ代入では状態を変更しません。
		/// @return *this
		constexpr MemoryReader& operator =(MemoryReader&& other) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	supportsLookahead
		//
		////////////////////////////////////////////////////////////////

		/// @brief Reader が読み込み位置を前進させないデータ読み込みをサポートしているかを返します。
		/// @return true
		[[nodiscard]]
		constexpr bool supportsLookahead() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	isOpen
		//
		////////////////////////////////////////////////////////////////

		/// @brief Reader のデータにアクセス可能かを返します。
		/// @return 所有するデータが空でない場合 true, それ以外の場合は false
		[[nodiscard]]
		constexpr bool isOpen() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	operator bool
		//
		////////////////////////////////////////////////////////////////

		/// @brief Reader のデータにアクセス可能かを返します。
		/// @return 所有するデータが空でない場合 true, それ以外の場合は false
		[[nodiscard]]
		constexpr explicit operator bool() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	size
		//
		////////////////////////////////////////////////////////////////

		/// @brief データのサイズを返します。
		/// @return データのサイズ（バイト）
		[[nodiscard]]
		constexpr int64 size() const override;

		////////////////////////////////////////////////////////////////
		//
		//	getPos
		//
		////////////////////////////////////////////////////////////////

		/// @brief データの現在の読み込み位置を返します。
		/// @return 現在の読み込み位置（バイト）
		[[nodiscard]]
		constexpr int64 getPos() const override;

		////////////////////////////////////////////////////////////////
		//
		//	setPos
		//
		////////////////////////////////////////////////////////////////

		/// @brief データの読み込み位置を変更します。
		/// @param pos 新しい読み込み位置（バイト）。[0, size()] の範囲にクランプされます。
		/// @return 新しい読み込み位置（バイト）
		constexpr int64 setPos(int64 pos) override;

		////////////////////////////////////////////////////////////////
		//
		//	skip
		//
		////////////////////////////////////////////////////////////////

		/// @brief 読み込み位置を相対的に移動します。
		/// @param offset 移動量（バイト）。負の場合は後退します。
		/// @return [0, size()] の範囲にクランプされた新しい読み込み位置（バイト）
		constexpr int64 skip(int64 offset) override;

		////////////////////////////////////////////////////////////////
		//
		//	read
		//
		////////////////////////////////////////////////////////////////

		/// @brief データを読み込み、その分読み込み位置を前進させます。
		/// @param dst 読み込んだデータの格納先。コピー元の領域と重ならない、読み込みバイト数分の書き込み可能領域が必要です。
		/// @param size 読み込むサイズ（バイト）。0 以下の場合は他の引数を検査せず、何もしません。
		/// @return 実際に読み込んだサイズ（バイト）。size が 0 以下、または読み込み開始位置が終端以降の場合は 0。
		/// @throws Error size が正で dst が nullptr の場合。読み込み位置は変わりません。
		[[nodiscard]]
		int64 read(void* dst, int64 size) override;

		/// @brief データを読み込み、その分読み込み位置を前進させます。
		/// @param dst 読み込んだデータの格納先。コピー元の領域と重ならない、読み込みバイト数分の書き込み可能領域が必要です。
		/// @param pos 先頭から数えた読み込み開始位置（バイト）
		/// @param size 読み込むサイズ（バイト）。0 以下の場合は他の引数を検査せず、何もしません。
		/// @return 実際に読み込んだサイズ（バイト）。size が 0 以下、または読み込み開始位置が終端以降の場合は 0。
		/// @remark 1 バイト以上読み込んだ場合、読み込み位置を pos + 読み込んだサイズに変更します。それ以外は変更しません。
		/// @throws Error size が正で、dst が nullptr または pos が負の場合。読み込み位置は変わりません。
		[[nodiscard]]
		int64 read(void* dst, int64 pos, int64 size) override;

		using IReader::read;

		////////////////////////////////////////////////////////////////
		//
		//	lookahead
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在の読み込み位置から、読み込み位置を前進させずにデータを読み込みます。
		/// @param dst 読み込んだデータの格納先。コピー元の領域と重ならない、読み込みバイト数分の書き込み可能領域が必要です。
		/// @param size 読み込むサイズ（バイト）。0 以下の場合は他の引数を検査せず、何もしません。
		/// @return 実際に読み込んだサイズ（バイト）。size が 0 以下、または読み込み開始位置が終端以降の場合は 0。
		/// @throws Error size が正で dst が nullptr の場合
		[[nodiscard]]
		int64 lookahead(void* dst, int64 size) const override;

		/// @brief 現在の読み込み位置は変更せずに、データを読み込みます。
		/// @param dst 読み込んだデータの格納先。コピー元の領域と重ならない、読み込みバイト数分の書き込み可能領域が必要です。
		/// @param pos 先頭から数えた読み込み開始位置（バイト）
		/// @param size 読み込むサイズ（バイト）。0 以下の場合は他の引数を検査せず、何もしません。
		/// @return 実際に読み込んだサイズ（バイト）。size が 0 以下、または読み込み開始位置が終端以降の場合は 0。
		/// @throws Error size が正で、dst が nullptr または pos が負の場合
		[[nodiscard]]
		int64 lookahead(void* dst, int64 pos, int64 size) const override;

		using IReader::lookahead;

	private:

		Blob m_blob;

		int64 m_pos = 0;
	};
}

# include "detail/MemoryReader.ipp"

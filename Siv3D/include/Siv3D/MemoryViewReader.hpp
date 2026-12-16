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
# include <type_traits>
# include "Common.hpp"
# include "IReader.hpp"
# include "Utility.hpp"
# include "Byte.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	MemoryViewReader
	//
	////////////////////////////////////////////////////////////////

	/// @brief メモリ上のデータに対して所有権を持たずに読み込みを行う Reader
	/// @remark データの寿命は Reader の使用期間を満たす必要があります。コピー・ムーブは同じデータを参照し、読み込み位置は独立しています。
	class MemoryViewReader : public IReader
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 空の Reader を作成します。
		[[nodiscard]]
		MemoryViewReader() = default;

		/// @brief メモリ上のデータを参照します。
		/// @param data 参照先。size_bytes が 0 の場合は nullptr を指定できます。
		/// @param size_bytes データのバイト数。INT64_MAX 以下である必要があります。
		/// @pre size_bytes が正の場合、data はそのバイト数の読み取り可能な領域を指す必要があります。
		[[nodiscard]]
		constexpr MemoryViewReader(const void* data, size_t size_bytes) noexcept;

		/// @brief バイト列をコピーせずに参照します。
		/// @param bytes 参照するバイト列。サイズは INT64_MAX 以下である必要があります。
		/// @remark マップした範囲は `MemoryViewReader reader{ mapped.asSpan() };` で読み込めます。使用中はマップを保持してください。
		template <class Element, size_t Extent>
		requires std::same_as<std::remove_const_t<Element>, Byte>
		[[nodiscard]]
		explicit constexpr MemoryViewReader(std::span<Element, Extent> bytes) noexcept;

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
		/// @return 参照先のポインタが nullptr でない場合 true（サイズが 0 でも true）, それ以外の場合は false
		[[nodiscard]]
		constexpr bool isOpen() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	operator bool
		//
		////////////////////////////////////////////////////////////////

		/// @brief Reader のデータにアクセス可能かを返します。
		/// @return 参照先のポインタが nullptr でない場合 true（サイズが 0 でも true）, それ以外の場合は false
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

		const Byte* m_base = nullptr;

		int64 m_size = 0;

		int64 m_pos = 0;
	};
}

# include "detail/MemoryViewReader.ipp"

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
# include <span>
# include "Byte.hpp"
# include "Optional.hpp"
# include "Common.hpp"
# include "BinaryIOValue.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	IReader
	//
	////////////////////////////////////////////////////////////////

	/// @brief Reader インタフェース
	class IReader
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(destructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デストラクタ
		virtual ~IReader() = default;

		////////////////////////////////////////////////////////////////
		//
		//	supportsLookahead
		//
		////////////////////////////////////////////////////////////////

		/// @brief Reader が読み込み位置を前進させないデータ読み込みをサポートしているかを返します。
		/// @return 読み込み位置を前進させないデータ読み込みをサポートしている場合 true, それ以外の場合は false
		[[nodiscard]]
		virtual bool supportsLookahead() const noexcept = 0;

		////////////////////////////////////////////////////////////////
		//
		//	isOpen
		//
		////////////////////////////////////////////////////////////////

		/// @brief Reader のデータにアクセス可能かを返します。
		/// @return データにアクセス可能な場合 true, それ以外の場合は false
		[[nodiscard]]
		virtual bool isOpen() const noexcept = 0;

		////////////////////////////////////////////////////////////////
		//
		//	operator bool
		//
		////////////////////////////////////////////////////////////////

		/// @brief Reader のデータにアクセス可能かを返します。
		/// @return データにアクセス可能な場合 true, それ以外の場合は false
		[[nodiscard]]
		virtual explicit operator bool() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	size
		//
		////////////////////////////////////////////////////////////////

		/// @brief データのサイズを返します。
		/// @return データのサイズ（バイト）
		[[nodiscard]]
		virtual int64 size() const = 0;

		////////////////////////////////////////////////////////////////
		//
		//	getPos
		//
		////////////////////////////////////////////////////////////////

		/// @brief データの現在の読み込み位置を返します。
		/// @return 現在の読み込み位置（バイト）
		[[nodiscard]]
		virtual int64 getPos() const = 0;

		////////////////////////////////////////////////////////////////
		//
		//	setPos
		//
		////////////////////////////////////////////////////////////////

		/// @brief データの読み込み位置を変更します。
		/// @param pos 新しい読み込み位置（バイト）
		/// @return 移動後の位置（バイト）。指定位置への移動は `setPos(pos) == pos` で確認できます。
		virtual int64 setPos(int64 pos) = 0;

		////////////////////////////////////////////////////////////////
		//
		//	skip
		//
		////////////////////////////////////////////////////////////////

		/// @brief データを読み飛ばし、読み込み位置を前進させます。
		/// @param offset 読み飛ばすサイズ（バイト）
		/// @return 新しい読み込み位置（バイト）
		virtual int64 skip(int64 offset) = 0;

		////////////////////////////////////////////////////////////////
		//
		//	read
		//
		////////////////////////////////////////////////////////////////

		/// @brief データを読み込み、その分読み込み位置を前進させます。
		/// @param dst 読み込んだデータの格納先
		/// @param size 読み込むサイズ（バイト）
		/// @return 実際に読み込んだバイト数。要求より少ない場合もあります。
		/// @remark 全量が必要な場合は readFully() を使用します。
		[[nodiscard]]
		virtual int64 read(void* dst, int64 size) = 0;

		/// @brief データを読み込み、その分読み込み位置を前進させます。
		/// @param dst 読み込んだデータの格納先
		/// @param pos 先頭から数えた読み込み開始位置（バイト）
		/// @param size 読み込むサイズ（バイト）
		/// @return 実際に読み込んだサイズ（バイト）
		/// @remark 終端以降を指定した場合の例外と位置の扱いは Reader によって異なります。
		[[nodiscard]]
		virtual int64 read(void* dst, int64 pos, int64 size) = 0;

		/// @anchor binary_read_values
		/// @brief 値を読み込み、読み込んだバイト数だけ読み込み位置を進めます。
		/// @param dst 読み込み先の値
		/// @return sizeof(dst) バイトをすべて読み込めた場合 true, それ以外の場合は false
		/// @remark 書き込み可能な Concept::BinaryIOValue を指定します。1 回の読み込みで不足した場合も、取得した分だけ dst の先頭を更新し、位置を進めます。
		/// @remark std::span の参照先に読み込むには `read(buffer.data(), buffer.size_bytes())` と指定します。
		[[nodiscard]]
		bool read(detail::BinaryReadDestination auto& dst);

		/// @brief 現在位置から値を 1 回で読み込みます。
		/// @return 値を取得できた場合はその値、それ以外は none。途中まで読めた場合はその分だけ位置が進みます。
		template <detail::BinaryReadValue Type>
		[[nodiscard]]
		Optional<Type> read();

		////////////////////////////////////////////////////////////////
		//
		//	readFully
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在位置から指定したバイト数を読み込むまで、読み込みを繰り返します。
		/// @param dst 読み込み先
		/// @param size 読み込むバイト数。0 以下なら何もせず true を返します。
		/// @return 全量を取得できた場合は true。途中で読み込みが止まった場合は false
		/// @remark 失敗しても、取得した分の書き込みと読み込み位置の変更は取り消しません。
		[[nodiscard]]
		bool readFully(void* dst, int64 size);

		////////////////////////////////////////////////////////////////
		//
		//	readBytes
		//
		////////////////////////////////////////////////////////////////

		/// @brief バッファへ 1 回読み込み、読み込んだ分だけ位置を進めます。
		/// @return 実際に読み込んだバイト数
		[[nodiscard]]
		int64 readBytes(std::span<Byte> dst);

		////////////////////////////////////////////////////////////////
		//
		//	lookahead
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在の読み込み位置から、読み込み位置を前進させずにデータを読み込みます。
		/// @param dst 読み込んだデータの格納先
		/// @param size 読み込むサイズ（バイト）
		/// @return 実際に読み込んだサイズ（バイト）
		[[nodiscard]]
		virtual int64 lookahead(void* dst, int64 size) const = 0;

		/// @brief 現在の読み込み位置は変更せずに、データを読み込みます。
		/// @param dst 読み込んだデータの格納先
		/// @param pos 先頭から数えた読み込み開始位置（バイト）
		/// @param size 読み込むサイズ（バイト）
		/// @return 実際に読み込んだサイズ（バイト）
		[[nodiscard]]
		virtual int64 lookahead(void* dst, int64 pos, int64 size) const = 0;

		/// @brief 読み込み位置を変更せずに値を読み込みます。
		/// @param dst 読み込み先の値
		/// @return sizeof(dst) バイトをすべて読み込めた場合 true, それ以外の場合は false
		/// @see @ref binary_read_values "読み込める値の型"
		/// @remark 途中まで読めた場合はその分だけ dst の先頭を更新します。
		[[nodiscard]]
		bool lookahead(detail::BinaryReadDestination auto& dst) const;

		/// @brief 現在位置を変えずに値を 1 回で読み込みます。
		/// @return 値を取得できた場合はその値、それ以外は none
		template <detail::BinaryReadValue Type>
		[[nodiscard]]
		Optional<Type> lookahead() const;

		////////////////////////////////////////////////////////////////
		//
		//	lookaheadFully
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在位置を変えずに、現在位置から指定したバイト数を読み込みます。
		/// @return 全量を取得できた場合は true。0 バイト以下なら何もせず true
		/// @remark 先読みをサポートしない場合や途中で停止した場合は false。取得済みの分は dst に残ります。
		[[nodiscard]]
		bool lookaheadFully(void* dst, int64 size) const;

		/// @brief 現在位置を変えずに、指定位置から指定したバイト数を読み込みます。
		/// @param dst 読み込み先
		/// @param pos 先頭からの位置（バイト）
		/// @param size 読み込むバイト数
		/// @return lookaheadFully(dst, size) と同じ
		[[nodiscard]]
		bool lookaheadFully(void* dst, int64 pos, int64 size) const;
	};

	////////////////////////////////////////////////////////////////
	//
	//	ReaderObject
	//
	////////////////////////////////////////////////////////////////

	template <class T>
	concept ReaderObject = std::same_as<T, std::remove_cvref_t<T>>
						&& std::derived_from<T, IReader>
						&& std::move_constructible<T>;
}

# include "detail/IReader.ipp"

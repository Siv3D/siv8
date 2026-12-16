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
# include "Common.hpp"
# include "BinaryIOValue.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	IWriter
	//
	////////////////////////////////////////////////////////////////

	/// @brief Writer インタフェース
	class IWriter
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(destructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デストラクタ
		virtual ~IWriter() = default;

		////////////////////////////////////////////////////////////////
		//
		//	isOpen
		//
		////////////////////////////////////////////////////////////////

		/// @brief Writer が開いているかを返します。
		/// @return 開いている場合 true, それ以外の場合は false
		/// @remark 書き込みの成否は write() の戻り値や、出力先の終了処理の結果で確認してください。
		[[nodiscard]]
		virtual bool isOpen() const noexcept = 0;

		////////////////////////////////////////////////////////////////
		//
		//	operator bool
		//
		////////////////////////////////////////////////////////////////

		/// @brief Writer が開いているかを返します。
		/// @return isOpen() と同じ値
		[[nodiscard]]
		virtual explicit operator bool() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	size
		//
		////////////////////////////////////////////////////////////////

		/// @brief 書き込まれているデータのサイズを返します。
		/// @return データのサイズ（バイト）
		[[nodiscard]]
		virtual int64 size() const = 0;

		////////////////////////////////////////////////////////////////
		//
		//	getPos
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在の書き込み位置を返します。
		/// @return 現在の書き込み位置（バイト）
		[[nodiscard]]
		virtual int64 getPos() const = 0;

		////////////////////////////////////////////////////////////////
		//
		//	setPos
		//
		////////////////////////////////////////////////////////////////

		/// @brief 書き込み位置を変更します。
		/// @param pos 新しい書き込み位置（バイト）
		/// @return 書き込み位置の変更に成功した場合 true, それ以外の場合は false
		virtual bool setPos(int64 pos) = 0;

		////////////////////////////////////////////////////////////////
		//
		//	write
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在の書き込み位置へデータを書き込みます。
		/// @param src 書き込むデータ
		/// @param sizeBytes 書き込むサイズ（バイト）
		/// @return Writer が受け入れたバイト数。要求より少ない場合があります。
		/// @remark 全量を渡せたかは戻り値と sizeBytes を比較し、保存の成否は出力先の終了処理も確認します。
		[[nodiscard]]
		virtual int64 write(const void* src, int64 sizeBytes) = 0;

		/// @anchor binary_write_values
		/// @brief 現在の書き込み位置に値を書き込みます。
		/// @param src 書き込む値
		/// @return sizeof(src) バイトをすべて受け入れた場合 true, それ以外の場合は false
		/// @remark volatile でない Concept::BinaryIOValue を指定します。false でも一部が書き込まれている場合があります。
		/// @remark std::span の参照先を書き込むには `write(buffer.data(), buffer.size_bytes())` と指定します。
		[[nodiscard]]
		bool write(const detail::BinaryWriteSource auto& src);

		////////////////////////////////////////////////////////////////
		//
		//	writeBytes
		//
		////////////////////////////////////////////////////////////////

		/// @brief バッファの内容を現在位置に 1 回書き込みます。
		/// @return Writer が受け入れたバイト数
		[[nodiscard]]
		int64 writeBytes(std::span<const Byte> src);
	};
}

# include "detail/IWriter.ipp"

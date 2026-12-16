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
# include <string>
# include "Types.hpp"
# include "Result.hpp"

//////////////////////////////////////////////////
//
//	文字コードの変換
//	変換関数には出力先を第 2 引数に取る void オーバーロードがあります。
//
//	String FromAscii(std::string_view asciiText);
//	String FromUTF8(std::string_view s);
//	String FromUTF16(std::u16string_view s);
//	String FromUTF16BE(std::u16string_view s);
//	String FromWstring(std::wstring_view s);
//	String FromUTF32(std::u32string_view s);
//	std::string ToAscii(StringView asciiText);
//	std::string ToUTF8(StringView s);
//	std::u16string ToUTF16(StringView s);
//	std::wstring ToWstring(std::string_view s);
//	std::wstring ToWstring(StringView s);
//	std::u32string ToUTF32(StringView s);
//	std::u16string UTF8ToUTF16(std::string_view s);
//	std::u32string UTF8ToUTF32(std::string_view s);
//	std::string UTF16ToUTF8(std::u16string_view s);
//	std::u32string UTF16ToUTF32(std::u16string_view s);
//	std::string UTF32ToUTF8(std::u32string_view s);
//	std::u16string UTF32ToUTF16(std::u32string_view s);
//	Result<void, size_t> ValidateAscii(std::string_view s);
//	Result<void, size_t> ValidateUTF8(std::string_view s);
//	Result<void, size_t> ValidateUTF16(std::u16string_view s);
//	Result<void, size_t> ValidateUTF16BE(std::u16string_view s);
//	Result<void, size_t> ValidateUTF32(std::u32string_view s);
//	bool IsHighSurrogate(const char16 ch);
//	bool IsLowSurrogate(const char16 ch);
// 
//////////////////////////////////////////////////

namespace s3d
{
	class String;
	class StringView;

	/// @brief 文字コードの変換
	namespace Unicode
	{
		////////////////////////////////////////////////////////////////
		//
		//	FromAscii
		//
		////////////////////////////////////////////////////////////////

		/// @brief ASCII 文字列を String に変換します。
		/// @param asciiText ASCII 文字で構成された文字列
		/// @return 変換された文字列。入力が不正な場合は空の文字列
		[[nodiscard]]
		String FromAscii(std::string_view asciiText);

		/// @brief ASCII 文字列を String に変換し、出力先を上書きします。
		/// @param asciiText ASCII 文字で構成された文字列
		/// @param dst 格納先の文字列
		/// @pre 入力と dst の記憶領域は重なってはいけません。
		/// @remark 空または不正な入力では dst を空にします。埋め込みの NUL は保持されます。
		void FromAscii(std::string_view asciiText, String& dst);

		////////////////////////////////////////////////////////////////
		//
		//	FromUTF8
		//
		////////////////////////////////////////////////////////////////

		/// @brief UTF-8 文字列を String に変換します。
		/// @param s 変換する UTF-8 文字列
		/// @return 変換された文字列。入力が不正な場合は空の文字列
		[[nodiscard]]
		String FromUTF8(std::string_view s);

		/// @brief UTF-8 文字列を String に変換し、出力先を上書きします。
		/// @param s 変換する UTF-8 文字列
		/// @param dst 格納先の文字列
		/// @pre 入力と dst の記憶領域は重なってはいけません。
		/// @remark 空または不正な入力では dst を空にします。埋め込みの NUL は保持されます。
		void FromUTF8(std::string_view s, String& dst);

		////////////////////////////////////////////////////////////////
		//
		//	FromUTF16
		//
		////////////////////////////////////////////////////////////////

		/// @brief UTF-16LE 文字列を String に変換します。
		/// @param s 変換する UTF-16LE 文字列
		/// @return 変換された文字列。入力が不正な場合は空の文字列
		[[nodiscard]]
		String FromUTF16(std::u16string_view s);

		/// @brief UTF-16LE 文字列を String に変換し、出力先を上書きします。
		/// @param s 変換する UTF-16LE 文字列
		/// @param dst 格納先の文字列
		/// @pre 入力と dst の記憶領域は重なってはいけません。
		/// @remark 空または不正な入力では dst を空にします。埋め込みの NUL は保持されます。
		void FromUTF16(std::u16string_view s, String& dst);

		////////////////////////////////////////////////////////////////
		//
		//	FromUTF16BE
		//
		////////////////////////////////////////////////////////////////

		/// @brief UTF-16BE 文字列を String に変換します。
		/// @param s 変換する UTF-16BE 文字列
		/// @return 変換された文字列。入力が不正な場合は空の文字列
		[[nodiscard]]
		String FromUTF16BE(std::u16string_view s);

		/// @brief UTF-16BE 文字列を String に変換し、出力先を上書きします。
		/// @param s 変換する UTF-16BE 文字列
		/// @param dst 格納先の文字列
		/// @pre 入力と dst の記憶領域は重なってはいけません。
		/// @remark 空または不正な入力では dst を空にします。埋め込みの NUL は保持されます。
		void FromUTF16BE(std::u16string_view s, String& dst);

		////////////////////////////////////////////////////////////////
		//
		//	FromWstring
		//
		////////////////////////////////////////////////////////////////

		/// @brief ワイド文字列を String に変換します。
		/// @details Windows では UTF-16、それ以外では UTF-32 として解釈します。埋め込みの NUL は保持されます。
		/// @param s 変換するワイド文字列
		/// @return 変換された文字列。不正な符号列を含む場合は結果全体が空の文字列
		[[nodiscard]]
		String FromWstring(std::wstring_view s);

		/// @brief ワイド文字列を String に変換し、出力先を上書きします。
		/// @param s 変換するワイド文字列
		/// @param dst 格納先の文字列
		/// @pre 入力と dst の記憶領域は重なってはいけません。
		/// @remark 空または不正な入力では dst を空にします。埋め込みの NUL は保持されます。
		/// @remark Windows では UTF-16、それ以外では UTF-32 として解釈します。
		void FromWstring(std::wstring_view s, String& dst);

		////////////////////////////////////////////////////////////////
		//
		//	FromUTF32
		//
		////////////////////////////////////////////////////////////////

		/// @brief UTF-32 文字列を String に変換します。
		/// @param s 変換する UTF-32 文字列
		/// @return 変換された文字列
		[[nodiscard]]
		String FromUTF32(std::u32string_view s);

		/// @brief UTF-32 文字列を String に変換し、出力先を上書きします。
		/// @param s 変換する UTF-32 文字列
		/// @param dst 格納先の文字列
		/// @remark コード単位を検証せずコピーします。入力は dst の全体または部分範囲を参照できます。
		/// @remark 空の入力では dst を空にします。埋め込みの NUL は保持されます。
		void FromUTF32(std::u32string_view s, String& dst);

		////////////////////////////////////////////////////////////////
		//
		//	ToAscii
		//
		////////////////////////////////////////////////////////////////

		/// @brief ASCII 文字列を std::string に変換します。
		/// @param asciiText ASCII 文字で構成された文字列
		/// @return 変換された文字列。入力が不正な場合は空の文字列
		[[nodiscard]]
		std::string ToAscii(StringView asciiText);

		/// @brief ASCII 文字列を std::string に変換し、出力先を上書きします。
		/// @param asciiText ASCII 文字で構成された文字列
		/// @param dst 格納先の文字列
		/// @pre 入力と dst の記憶領域は重なってはいけません。
		/// @remark 空または不正な入力では dst を空にします。埋め込みの NUL は保持されます。
		void ToAscii(StringView asciiText, std::string& dst);

		////////////////////////////////////////////////////////////////
		//
		//	ToUTF8
		//
		////////////////////////////////////////////////////////////////

		/// @brief String を UTF-8 文字列に変換します。
		/// @param s 変換する文字列
		/// @return 変換された文字列。入力が不正な場合は空の文字列
		[[nodiscard]]
		std::string ToUTF8(StringView s);

		/// @brief String を UTF-8 文字列に変換し、出力先を上書きします。
		/// @param s 変換する文字列
		/// @param dst 格納先の文字列
		/// @pre 入力と dst の記憶領域は重なってはいけません。
		/// @remark 空または不正な入力では dst を空にします。埋め込みの NUL は保持されます。
		void ToUTF8(StringView s, std::string& dst);

		////////////////////////////////////////////////////////////////
		//
		//	ToUTF16
		//
		////////////////////////////////////////////////////////////////

		/// @brief String を UTF-16 文字列に変換します。
		/// @param s 変換する文字列
		/// @return 変換された文字列。入力が不正な場合は空の文字列
		[[nodiscard]]
		std::u16string ToUTF16(StringView s);

		/// @brief String を UTF-16 文字列に変換し、出力先を上書きします。
		/// @param s 変換する文字列
		/// @param dst 格納先の文字列
		/// @pre 入力と dst の記憶領域は重なってはいけません。
		/// @remark 空または不正な入力では dst を空にします。埋め込みの NUL は保持されます。
		void ToUTF16(StringView s, std::u16string& dst);

		////////////////////////////////////////////////////////////////
		//
		//	ToWstring
		//
		////////////////////////////////////////////////////////////////

		/// @brief UTF-8 文字列を std::wstring に変換します。
		/// @param s 変換する文字列
		/// @return 変換された文字列。入力が不正な場合は空の文字列
		[[nodiscard]]
		std::wstring ToWstring(std::string_view s);

		/// @brief UTF-8 文字列を std::wstring に変換し、出力先を上書きします。
		/// @param s 変換する文字列
		/// @param dst 格納先の文字列
		/// @pre 入力と dst の記憶領域は重なってはいけません。
		/// @remark 空または不正な入力では dst を空にします。埋め込みの NUL は保持されます。
		/// @remark Windows では UTF-16、それ以外では UTF-32 を出力します。
		void ToWstring(std::string_view s, std::wstring& dst);

		/// @brief String を std::wstring に変換します。
		/// @details Windows では UTF-16、それ以外では UTF-32 を出力します。埋め込みの NUL は保持されます。
		/// @param s 変換する文字列
		/// @return 変換された文字列。サロゲート値 (0xD800–0xDFFF) または 0x10FFFF を超える値を含む場合は結果全体が空の文字列
		[[nodiscard]]
		std::wstring ToWstring(StringView s);

		/// @brief String を std::wstring に変換し、出力先を上書きします。
		/// @param s 変換する文字列
		/// @param dst 格納先の文字列
		/// @pre 入力と dst の記憶領域は重なってはいけません。
		/// @remark 空または不正な入力では dst を空にします。埋め込みの NUL は保持されます。
		/// @remark Windows では UTF-16、それ以外では UTF-32 を出力します。
		void ToWstring(StringView s, std::wstring& dst);

		////////////////////////////////////////////////////////////////
		//
		//	ToUTF32
		//
		////////////////////////////////////////////////////////////////

		/// @brief String を UTF-32 文字列に変換します。
		/// @param s 変換する文字列
		/// @return 変換された文字列
		[[nodiscard]]
		std::u32string ToUTF32(StringView s);

		/// @brief String を UTF-32 文字列に変換し、出力先を上書きします。
		/// @param s 変換する文字列
		/// @param dst 格納先の文字列
		/// @remark コード単位を検証せずコピーします。入力は dst の全体または部分範囲を参照できます。
		/// @remark 空の入力では dst を空にします。埋め込みの NUL は保持されます。
		void ToUTF32(StringView s, std::u32string& dst);

		////////////////////////////////////////////////////////////////
		//
		//	UTF8ToUTF16, UTF8ToUTF32
		//
		////////////////////////////////////////////////////////////////

		/// @brief UTF-8 文字列を UTF-16 文字列に変換します。
		/// @param s UTF-8 文字列
		/// @return 変換された文字列。入力が不正な場合は空の文字列
		[[nodiscard]]
		std::u16string UTF8ToUTF16(std::string_view s);

		/// @brief UTF-8 文字列を UTF-16 文字列に変換し、出力先を上書きします。
		/// @param s UTF-8 文字列
		/// @param dst 格納先の文字列
		/// @pre 入力と dst の記憶領域は重なってはいけません。
		/// @remark 空または不正な入力では dst を空にします。埋め込みの NUL は保持されます。
		void UTF8ToUTF16(std::string_view s, std::u16string& dst);

		/// @brief UTF-8 文字列を UTF-32 文字列に変換します。
		/// @param s UTF-8 文字列
		/// @return 変換された文字列。入力が不正な場合は空の文字列
		[[nodiscard]]
		std::u32string UTF8ToUTF32(std::string_view s);

		/// @brief UTF-8 文字列を UTF-32 文字列に変換し、出力先を上書きします。
		/// @param s UTF-8 文字列
		/// @param dst 格納先の文字列
		/// @pre 入力と dst の記憶領域は重なってはいけません。
		/// @remark 空または不正な入力では dst を空にします。埋め込みの NUL は保持されます。
		void UTF8ToUTF32(std::string_view s, std::u32string& dst);

		////////////////////////////////////////////////////////////////
		//
		//	UTF16ToUTF8, UTF16ToUTF32
		//
		////////////////////////////////////////////////////////////////

		/// @brief UTF-16 文字列を UTF-8 文字列に変換します。
		/// @param s UTF-16 文字列
		/// @return 変換された文字列。入力が不正な場合は空の文字列
		[[nodiscard]]
		std::string UTF16ToUTF8(std::u16string_view s);

		/// @brief UTF-16 文字列を UTF-8 文字列に変換し、出力先を上書きします。
		/// @param s UTF-16 文字列
		/// @param dst 格納先の文字列
		/// @pre 入力と dst の記憶領域は重なってはいけません。
		/// @remark 空または不正な入力では dst を空にします。埋め込みの NUL は保持されます。
		void UTF16ToUTF8(std::u16string_view s, std::string& dst);

		/// @brief UTF-16 文字列を UTF-32 文字列に変換します。
		/// @param s UTF-16 文字列
		/// @return 変換された文字列。入力が不正な場合は空の文字列
		[[nodiscard]]
		std::u32string UTF16ToUTF32(std::u16string_view s);

		/// @brief UTF-16 文字列を UTF-32 文字列に変換し、出力先を上書きします。
		/// @param s UTF-16 文字列
		/// @param dst 格納先の文字列
		/// @pre 入力と dst の記憶領域は重なってはいけません。
		/// @remark 空または不正な入力では dst を空にします。埋め込みの NUL は保持されます。
		void UTF16ToUTF32(std::u16string_view s, std::u32string& dst);

		////////////////////////////////////////////////////////////////
		//
		//	UTF32ToUTF8, UTF32ToUTF16
		//
		////////////////////////////////////////////////////////////////

		/// @brief UTF-32 文字列を UTF-8 文字列に変換します。
		/// @param s UTF-32 文字列
		/// @return 変換された文字列。入力が不正な場合は空の文字列
		[[nodiscard]]
		std::string UTF32ToUTF8(std::u32string_view s);

		/// @brief UTF-32 文字列を UTF-8 文字列に変換し、出力先を上書きします。
		/// @param s UTF-32 文字列
		/// @param dst 格納先の文字列
		/// @pre 入力と dst の記憶領域は重なってはいけません。
		/// @remark 空または不正な入力では dst を空にします。埋め込みの NUL は保持されます。
		void UTF32ToUTF8(std::u32string_view s, std::string& dst);

		/// @brief UTF-32 文字列を UTF-16 文字列に変換します。
		/// @param s UTF-32 文字列
		/// @return 変換された文字列。入力が不正な場合は空の文字列
		[[nodiscard]]
		std::u16string UTF32ToUTF16(std::u32string_view s);

		/// @brief UTF-32 文字列を UTF-16 文字列に変換し、出力先を上書きします。
		/// @param s UTF-32 文字列
		/// @param dst 格納先の文字列
		/// @pre 入力と dst の記憶領域は重なってはいけません。
		/// @remark 空または不正な入力では dst を空にします。埋め込みの NUL は保持されます。
		void UTF32ToUTF16(std::u32string_view s, std::u16string& dst);

		////////////////////////////////////////////////////////////////
		//
		//	ValidateAscii
		//
		////////////////////////////////////////////////////////////////

		/// @brief ASCII 文字列が正しいかを検証します。
		/// @param s 文字列
		/// @return 検証結果。エラー時はエラーの位置
		[[nodiscard]]
		Result<void, size_t> ValidateAscii(std::string_view s);

		////////////////////////////////////////////////////////////////
		//
		//	ValidateUTF8
		//
		////////////////////////////////////////////////////////////////

		/// @brief UTF-8 文字列を検証します。
		/// @param s 文字列
		/// @return 検証結果。エラー時はエラーの位置
		[[nodiscard]]
		Result<void, size_t> ValidateUTF8(std::string_view s);

		////////////////////////////////////////////////////////////////
		//
		//	ValidateUTF16
		//
		////////////////////////////////////////////////////////////////

		/// @brief UTF-16LE 文字列を検証します。
		/// @param s 文字列
		/// @return 検証結果。エラー時はエラーの位置
		[[nodiscard]]
		Result<void, size_t> ValidateUTF16(std::u16string_view s);

		////////////////////////////////////////////////////////////////
		//
		//	ValidateUTF16BE
		//
		////////////////////////////////////////////////////////////////

		/// @brief UTF-16BE 文字列を検証します。
		/// @param s 文字列
		/// @return 検証結果。エラー時はエラーの位置
		[[nodiscard]]
		Result<void, size_t> ValidateUTF16BE(std::u16string_view s);

		////////////////////////////////////////////////////////////////
		//
		//	ValidateUTF32
		//
		////////////////////////////////////////////////////////////////

		/// @brief UTF-32 文字列を検証します。
		/// @param s 文字列
		/// @return 検証結果。エラー時はエラーの位置
		[[nodiscard]]
		Result<void, size_t> ValidateUTF32(std::u32string_view s);

		////////////////////////////////////////////////////////////////
		//
		//	IsHighSurrogate, IsLowSurrogate
		//
		////////////////////////////////////////////////////////////////

		/// @brief 上位サロゲートであるかを返します。
		/// @param ch UTF-16 の文字要素
		/// @return 上位サロゲートである場合 true, それ以外の場合は false
		[[nodiscard]]
		constexpr bool IsHighSurrogate(const char16 ch) noexcept;

		/// @brief 下位サロゲートであるかを返します。
		/// @param ch UTF-16 の文字要素
		/// @return 下位サロゲートである場合 true, それ以外の場合は false
		[[nodiscard]]
		constexpr bool IsLowSurrogate(const char16 ch) noexcept;
	}
}

# include "detail/Unicode.ipp"

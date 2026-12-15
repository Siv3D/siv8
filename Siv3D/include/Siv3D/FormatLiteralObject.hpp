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
# include <Siv3D/String.hpp>
# include <Siv3D/Format.hpp>

SIV3D_DISABLE_MSVC_WARNINGS_PUSH(4702)
# include <ThirdParty/fmt/format.h>
# include <ThirdParty/fmt/xchar.h>
SIV3D_DISABLE_MSVC_WARNINGS_POP()

namespace s3d
{
	namespace detail
	{
		struct FormatLiteralObject;
	}

	////////////////////////////////////////////////////////////////
	//
	//	Fmt
	//
	////////////////////////////////////////////////////////////////

	/// @brief ヌル終端の文字列を書式として使います。
	/// @param s ヌル終端の UTF-32 書式文字列
	/// @return @ref fmt_string_view "書式文字列を参照するオブジェクト"
	[[nodiscard]]
	constexpr detail::FormatLiteralObject Fmt(const char32* s) noexcept;

	/// @anchor fmt_string_view
	/// @brief 文字列ビューの範囲を書式として使います。
	/// @param s 書式文字列
	/// @return 引数を渡して呼び出すと、書式を適用した `String` を返すオブジェクト
	/// @remark `Fmt(s)` は書式文字列をコピーしません。返されたオブジェクトを使い終わるまで参照先を有効に保ってください。
	/// @code
	/// const StringView pattern = U"{} 点";
	/// const String text = Fmt(pattern)(120); // U"120 点"
	/// @endcode
	[[nodiscard]]
	constexpr detail::FormatLiteralObject Fmt(StringView s) noexcept;

	/// @brief `String` の内容を書式として使います。
	/// @param s 書式文字列
	/// @return @ref fmt_string_view "書式文字列を参照するオブジェクト"
	[[nodiscard]]
	constexpr detail::FormatLiteralObject Fmt(const String& s) noexcept;

	/// @brief `std::u32string` の内容を書式として使います。
	/// @param s 書式文字列
	/// @return @ref fmt_string_view "書式文字列を参照するオブジェクト"
	[[nodiscard]]
	constexpr detail::FormatLiteralObject Fmt(const std::u32string& s) noexcept;

	inline namespace Literals
	{
		inline namespace FormatLiterals
		{
			////////////////////////////////////////////////////////////////
			//
			//	_fmt
			//
			////////////////////////////////////////////////////////////////

			/// @brief UTF-32 文字列リテラルを書式として使います。
			/// @param s 書式文字列
			/// @param length 終端のヌル文字を除く文字列の長さ
			/// @return 引数を渡して呼び出すと、書式を適用した `String` を返すオブジェクト
			/// @remark `{}` に引数を順に埋め込みます。例えば `U"{} 秒 / {:.2f} 倍"_fmt(3, 1.5)` は `U"3 秒 / 1.50 倍"` を返します。
			/// 閉じていない `{` などの書式の誤りは、引数を渡して呼び出したときに `fmt::format_error` になります。
			/// @see Fmt(StringView)
			[[nodiscard]]
			constexpr detail::FormatLiteralObject operator ""_fmt(const char32* s, size_t length) noexcept;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	FmtFormattable
	//
	////////////////////////////////////////////////////////////////

	template <class Type>
	concept FmtFormattable = requires (Type & v, fmt::format_context ctx)
	{
		fmt::formatter<std::remove_cvref_t<Type>>().format(v, ctx);
	};
}

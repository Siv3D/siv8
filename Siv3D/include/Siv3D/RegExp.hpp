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
# include "MatchResults.hpp"
# include "FunctionRef.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	RegExp
	//
	////////////////////////////////////////////////////////////////

	/// @brief Oniguruma の Ruby 構文を使う正規表現
	/// @remark コピーはコンパイル済みのパターンを共有します。ムーブ元は無効な正規表現になります。
	/// @remark パターンが無効な場合や照合中にエラーが発生した場合、fullMatch() は false、match() と search() は空の MatchResults、
	///         findAll() は空の配列、replaceFirst() と replaceAll() は元の文字列を返します。
	/// @remark 置換文字列はそのまま挿入します。例えば `$1` はキャプチャの内容に展開されません。
	class RegExp
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 無効な正規表現を作成します。
		[[nodiscard]]
		RegExp() = default;

		/// @brief 正規表現パターンをコンパイルします。
		/// @param pattern 正規表現の文字列
		/// @remark コンパイルに失敗すると isValid() が false を返します。
		[[nodiscard]]
		explicit RegExp(StringView pattern);

		////////////////////////////////////////////////////////////////
		//
		//	isValid
		//
		////////////////////////////////////////////////////////////////

		/// @brief 正規表現パターンが有効かを返します。
		/// @return 正規表現パターンが有効な場合は true、それ以外の場合は false
		[[nodiscard]]
		bool isValid() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator bool
		//
		////////////////////////////////////////////////////////////////

		/// @brief 正規表現パターンが有効かを返します。
		/// @return isValid() の戻り値
		[[nodiscard]]
		explicit operator bool() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	fullMatch
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列全体を照合します。
		/// @param s 照合する文字列
		/// @return 先頭から末尾まで照合できれば true、それ以外の場合は false
		/// @remark 例えば `U"a|ab"_re.fullMatch(U"ab")` は true です。`\K` より前に照合した部分も判定に含めます。
		[[nodiscard]]
		bool fullMatch(StringView s) const;

		////////////////////////////////////////////////////////////////
		//
		//	match
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列の先頭から照合します。
		/// @param s 照合する文字列
		/// @return 一致した部分とキャプチャを参照する MatchResults。一致しなければ空の MatchResults
		[[nodiscard]]
		MatchResults match(StringView s) const;

		////////////////////////////////////////////////////////////////
		//
		//	search
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列内で最初に一致する部分を検索します。
		/// @param s 検索する文字列
		/// @return 一致した部分とキャプチャを参照する MatchResults。一致しなければ空の MatchResults
		[[nodiscard]]
		MatchResults search(StringView s) const;

		////////////////////////////////////////////////////////////////
		//
		//	findAll
		//
		////////////////////////////////////////////////////////////////

		/// @brief 一致する部分を先頭から順にすべて検索します。
		/// @param s 検索する文字列
		/// @return 一致ごとの MatchResults の配列。一致しなければ空の配列
		/// @remark 次の検索は照合で消費した範囲の直後から始めます。1 文字も消費せずに一致した場合は、そこから 1 コードポイント進めます。
		///         末尾での空一致は 1 回だけ数えて終了します。
		[[nodiscard]]
		Array<MatchResults> findAll(StringView s) const;

		////////////////////////////////////////////////////////////////
		//
		//	replaceFirst
		//
		////////////////////////////////////////////////////////////////

		/// @brief 最初に一致した部分を置換します。
		/// @param s 置換対象の文字列
		/// @param replacement 挿入する文字列
		/// @return 置換後の文字列。一致しなければ元の文字列
		[[nodiscard]]
		String replaceFirst(StringView s, StringView replacement) const;

		////////////////////////////////////////////////////////////////
		//
		//	replaceAll
		//
		////////////////////////////////////////////////////////////////

		/// @brief 一致したすべての部分を置換します。
		/// @param s 置換対象の文字列
		/// @param replacement 挿入する文字列
		/// @return 置換後の文字列。一致しなければ元の文字列
		/// @see findAll() 検索順と長さ 0 の一致の扱い
		[[nodiscard]]
		String replaceAll(StringView s, StringView replacement) const;

		/// @brief 一致したすべての部分を関数の戻り値で置換します。
		/// @param s 置換対象の文字列
		/// @param replacementFunc 一致ごとに MatchResults を受け取り、挿入する文字列を返す関数。照合中に入力文字列を変更しないでください。
		/// @return 置換後の文字列。一致しなければ元の文字列
		/// @remark 関数が投げた例外はそのまま伝播します。例外や照合エラーが発生しても、すでに実行した関数の副作用は取り消されません。
		/// @see findAll() 検索順と長さ 0 の一致の扱い
		[[nodiscard]]
		String replaceAll(StringView s, FunctionRef<String(const MatchResults&)> replacementFunc) const;

	private:

		class RegExpDetail;

		std::shared_ptr<RegExpDetail> pImpl;
	};

	inline namespace Literals
	{
		inline namespace RegExpLiterals
		{
			////////////////////////////////////////////////////////////////
			//
			//	_re
			//
			////////////////////////////////////////////////////////////////

			/// @brief 正規表現パターンを作成します。
			/// @param s 正規表現の文字列
			/// @param length 正規表現の文字列の長さ
			/// @return 正規表現
			[[nodiscard]]
			RegExp operator ""_re(const char32* s, size_t length) noexcept;
		}
	}
}

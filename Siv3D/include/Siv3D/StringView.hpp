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
# include <optional>
# include <ranges>
# include <string_view>
# include <string>
# include "Hash.hpp"
# include "Utility.hpp"
# include "FunctionRef.hpp"

namespace s3d
{
	template <class Type, class Allocator>
	class Array;

	struct FormatData;
	class String;
	class StringView;

	class RegExp;
	class MatchResults;

	namespace detail
	{
		template <class Range>
		concept StringViewCompatibleRange = (
			(not std::same_as<std::remove_cvref_t<Range>, StringView>)
			&& std::ranges::contiguous_range<Range>
			&& std::ranges::sized_range<Range>
			&& std::same_as<std::ranges::range_value_t<Range>, char32>
			&& (not std::is_convertible_v<Range, const char32*>)
			&& (not requires(std::remove_cvref_t<Range>& range) { range.operator ::s3d::StringView(); }));
	}

	////////////////////////////////////////////////////////////////
	//
	//	StringView
	//
	////////////////////////////////////////////////////////////////

	/// @brief 所有権を持たない文字列クラス
	/// @remark 文字列を所有しません。一時的なビューからの借用も有効ですが、元の文字列は結果の使用が終わるまで存続する必要があります。
	class StringView
	{
	public:

		/// @brief 参照先を表す標準ライブラリの UTF-32 文字列ビュー型
		using string_view_type			= std::u32string_view;
		/// @brief 文字列の比較などに使う文字特性型
		using traits_type				= typename string_view_type::traits_type;
		/// @brief 文字の型（`char32`）
		using value_type				= typename string_view_type::value_type;
		/// @brief 文字へのポインタ型
		using pointer					= typename string_view_type::pointer;
		/// @brief 読み取り専用の文字へのポインタ型
		using const_pointer				= typename string_view_type::const_pointer;
		/// @brief 文字への参照型
		using reference					= typename string_view_type::reference;
		/// @brief 読み取り専用の文字への参照型
		using const_reference			= typename string_view_type::const_reference;
		/// @brief 読み取り専用のイテレータ型
		using const_iterator			= typename string_view_type::const_iterator;
		/// @brief `const_iterator` と同じ読み取り専用のイテレータ型
		using iterator					= typename string_view_type::iterator;
		/// @brief 読み取り専用の逆イテレータ型
		using const_reverse_iterator	= typename string_view_type::const_reverse_iterator;
		/// @brief `const_reverse_iterator` と同じ読み取り専用の逆イテレータ型
		using reverse_iterator			= typename string_view_type::reverse_iterator;
		/// @brief 文字数や位置を表す符号なし整数型
		using size_type					= typename string_view_type::size_type;
		/// @brief イテレータ間の距離を表す符号付き整数型
		using difference_type			= typename string_view_type::difference_type;

		////////////////////////////////////////////////////////////////
		//
		//	npos
		//
		////////////////////////////////////////////////////////////////

		/// @brief 検索で該当する位置がないことを表す値。`substr()` の文字数に指定すると末尾までを表します。
		static constexpr size_type npos{ static_cast<size_type>(-1) };

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デフォルトコンストラクタ。空の StringView を作成します。
		[[nodiscard]]
		constexpr StringView() = default;

		/// @brief 同じ文字列の範囲を参照するビューを作成します。
		[[nodiscard]] 
		constexpr StringView(const StringView&) = default;

		/// @brief std::u32string から StringView を作成します。
		/// @param s 元となる文字列
		[[nodiscard]] 
		constexpr StringView(const std::u32string& s SIV3D_LIFETIMEBOUND) noexcept;

		/// @brief std::u32string_view から StringView を作成します。
		/// @param s 元となる文字列ビュー
		[[nodiscard]] 
		constexpr StringView(std::u32string_view s) noexcept;

		/// @brief ポインタと長さから StringView を作成します。
		/// @param s 文字列の先頭ポインタ
		/// @param length 文字列の長さ
		[[nodiscard]] 
		constexpr StringView(const value_type* s, size_type length) noexcept;

		/// @brief C スタイル文字列から StringView を作成します。
		/// @param s null 終端文字列のポインタ
		[[nodiscard]] 
		constexpr StringView(const value_type* s) noexcept;

		/// @brief 範囲から StringView を作成します。
		/// @tparam Range 範囲の型
		/// @param range 範囲
		template <class Range>
			requires (detail::StringViewCompatibleRange<Range> && std::ranges::borrowed_range<Range>)
		[[nodiscard]]
		explicit constexpr StringView(Range&& range);

		/// @brief 範囲から StringView を作成します。
		/// @tparam Range 範囲の型
		/// @param range 範囲
		template <class Range>
			requires (detail::StringViewCompatibleRange<Range> && (not std::ranges::borrowed_range<Range>))
		[[nodiscard]]
		explicit constexpr StringView(Range&& range SIV3D_LIFETIMEBOUND);

		/// @brief nullptr からの構築は禁止されています。
		constexpr StringView(std::nullptr_t) = delete;

		////////////////////////////////////////////////////////////////
		//
		//	operator =
		//
		////////////////////////////////////////////////////////////////

		/// @brief 参照先と長さをコピーします。文字列の内容はコピーしません。
		/// @return *this
		constexpr StringView& operator =(const StringView&) = default;

		////////////////////////////////////////////////////////////////
		//
		//	begin, end
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列の先頭位置を指すイテレータを返します。
		/// @return 文字列の先頭位置を指すイテレータ
		[[nodiscard]]
		constexpr const_iterator begin() const noexcept;

		/// @brief 文字列の終端位置を指すイテレータを返します。
		/// @remark 有効な範囲は [begin, end) であるため、この位置に要素は存在しません
		/// @return 文字列の終端位置を指すイテレータ
		[[nodiscard]]
		constexpr const_iterator end() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	cbegin, cend
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列の先頭位置を指すイテレータを返します。
		/// @return 文字列の先頭位置を指すイテレータ
		[[nodiscard]]
		constexpr const_iterator cbegin() const noexcept;

		/// @brief 文字列の終端位置を指すイテレータを返します。
		/// @remark 有効な範囲は [begin, end) であるため、この位置に要素は存在しません
		/// @return 文字列の終端位置を指すイテレータ
		[[nodiscard]]
		constexpr const_iterator cend() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	rbegin, rend
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列の末尾位置を指すリバース・イテレータを返します。
		/// @return 文字列の末尾位置を指すリバース・イテレータ
		[[nodiscard]]
		constexpr const_reverse_iterator rbegin() const noexcept;

		/// @brief 文字列の先端位置を指すリバース・イテレータを返します。
		/// @remark 有効な範囲は [rbegin, rend) であるため、この位置に要素は存在しません
		/// @return 文字列の先端位置を指すリバース・イテレータ
		[[nodiscard]]
		constexpr const_reverse_iterator rend() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	crbegin, crend
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列の末尾位置を指すリバース・イテレータを返します。
		/// @return 文字列の末尾位置を指すリバース・イテレータ
		[[nodiscard]]
		constexpr const_reverse_iterator crbegin() const noexcept;

		/// @brief 文字列の先端位置を指すリバース・イテレータを返します。
		/// @remark 有効な範囲は [rbegin, rend) であるため、この位置に要素は存在しません
		/// @return 文字列の先端位置を指すリバース・イテレータ
		[[nodiscard]]
		constexpr const_reverse_iterator crend() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator []
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した位置の要素を返します。
		/// @param index インデックス
		/// @return 指定したインデックスの要素
		[[nodiscard]]
		constexpr const_reference operator [](size_type index) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	at
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した位置の要素を返します。
		/// @param index インデックス
		/// @return 指定したインデックスの要素
		/// @throw std::out_of_range index が範囲外の場合
		[[nodiscard]]
		constexpr const_reference at(size_type index) const;

		////////////////////////////////////////////////////////////////
		//
		//	front
		//
		////////////////////////////////////////////////////////////////

		/// @brief 先頭の要素への参照を返します。
		/// @pre `not empty()`
		/// @return 先頭の要素への参照
		/// @remark `[0]` と同じです。
		[[nodiscard]]
		constexpr const_reference front() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	back
		//
		////////////////////////////////////////////////////////////////

		/// @brief 末尾の要素への参照を返します。
		/// @pre `not empty()`
		/// @return 末尾の要素への参照
		/// @remark `[size() - 1]` と同じです。
		[[nodiscard]]
		constexpr const_reference back() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	data
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列データへのポインタを返します。
		/// @return 文字列データへのポインタ
		[[nodiscard]]
		constexpr const_pointer data() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	size
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列の長さ（要素数）を返します。
		/// @return 文字列の長さ（要素数）
		[[nodiscard]]
		constexpr size_type size() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	ssize
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列の長さ（要素数）を符号付き整数型で返します。
		/// @return 文字列の長さ（要素数）
		[[nodiscard]]
		constexpr isize ssize() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	size_bytes
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列のバイト数を返します。
		/// @remark `size() * sizeof(value_type)` と同じです。
		/// @return 文字列のバイト数
		[[nodiscard]]
		constexpr size_type size_bytes() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	length
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列の長さ（要素数）を返します。
		/// @remark `.size()` と同じです。
		/// @return 文字列の長さ（要素数）
		[[nodiscard]]
		constexpr size_type length() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	max_size
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列が保持できる最大の文字数を返します。
		/// @return 文字列が保持できる最大の文字数
		[[nodiscard]]
		constexpr size_type max_size() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	empty
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列が空であるかを返します。
		/// @return 文字列が空である場合 true, それ以外の場合は false
		[[nodiscard]]
		constexpr bool empty() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isEmpty
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列が空であるかを返します。
		/// @remark `empty()` と同じです。
		/// @return 文字列が空である場合 true, それ以外の場合は false
		[[nodiscard]]
		constexpr bool isEmpty() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	indexInBounds
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したインデックスが配列の範囲内かを返します。
		/// @param index インデックス
		/// @return インデックスが範囲内の場合 true, それ以外の場合は false
		/// @remark `index < size()` と同じです。
		[[nodiscard]]
		constexpr bool indexInBounds(size_type index) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator bool
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列が空でないかを返します。
		/// @return 文字列が空でない場合 true, それ以外の場合は false
		[[nodiscard]]
		constexpr explicit operator bool() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator std::u32string_view
		//
		////////////////////////////////////////////////////////////////

		/// @brief std::u32string_view に変換します。
		/// @return std::u32string_view オブジェクト
		[[nodiscard]]
		constexpr operator std::u32string_view() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	remove_prefix
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列ビューの先頭から指定した文字数を削除します。
		/// @param n 削除する文字数
		/// @pre `n <= size()`
		constexpr void remove_prefix(size_type n) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	remove_suffix
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列ビューの末尾から指定した文字数を削除します。
		/// @param n 削除する文字数
		/// @pre `n <= size()`
		constexpr void remove_suffix(size_type n) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	clear
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列ビューを空にします。
		constexpr void clear() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	swap
		//
		////////////////////////////////////////////////////////////////

		/// @brief 他の文字列ビューと内容を交換します。
		/// @param other 交換する文字列ビュー
		constexpr void swap(StringView& other) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	copy
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列の一部を指定したバッファにコピーします。
		/// @param dst コピー先のバッファ
		/// @param n コピーする文字数
		/// @param pos コピーを開始する位置 (デフォルトは 0)
		/// @return 実際にコピーされた文字数
		constexpr size_type copy(value_type* dst, size_type n, size_type pos = 0) const;

		////////////////////////////////////////////////////////////////
		//
		//	substr
		//
		////////////////////////////////////////////////////////////////

		/// @brief 部分文字列を表す新しい StringView を返します。
		/// @param pos 開始位置 (デフォルトは 0)
		/// @param n 文字数 (npos の場合は末尾まで)
		/// @return 部分文字列を表す StringView
		/// @throw std::out_of_range pos が範囲外の場合
		[[nodiscard]]
		constexpr StringView substr(size_type pos = 0, size_type n = npos) const;

		////////////////////////////////////////////////////////////////
		//
		//	compare
		//
		////////////////////////////////////////////////////////////////

		/// @brief 他の文字列ビューと比較します。
		/// @param s 比較する文字列ビュー
		/// @return 比較結果 (負の値: this < s, 0: this == s, 正の値: this > s)
		[[nodiscard]]
		constexpr int32 compare(StringView s) const noexcept;

		/// @brief 文字列の一部を他の文字列ビューと比較します。
		/// @param pos1 この文字列の比較開始位置
		/// @param n1 この文字列の比較文字数
		/// @param s 比較する文字列ビュー
		/// @return 比較結果 (負の値: this < s, 0: this == s, 正の値: this > s)
		/// @throw std::out_of_range pos1 が範囲外の場合
		[[nodiscard]]
		constexpr int32 compare(size_type pos1, size_type n1, StringView s) const;

		/// @brief 文字列の一部を他の文字列ビューの一部と比較します。
		/// @param pos1 この文字列の比較開始位置
		/// @param n1 この文字列の比較文字数
		/// @param s 比較する文字列ビュー
		/// @param pos2 比較する文字列の開始位置
		/// @param n2 比較する文字列の文字数
		/// @return 比較結果 (負の値: this < s, 0: this == s, 正の値: this > s)
		/// @throw std::out_of_range pos1 または pos2 が範囲外の場合
		[[nodiscard]]
		constexpr int32 compare(size_type pos1, size_type n1, StringView s, size_type pos2, size_type n2) const;

		/// @brief C スタイル文字列と比較します。
		/// @param s 比較する C スタイル文字列
		/// @return 比較結果 (負の値: this < s, 0: this == s, 正の値: this > s)
		[[nodiscard]]
		constexpr int32 compare(const value_type* s) const noexcept;

		/// @brief 文字列の一部を C スタイル文字列と比較します。
		/// @param pos1 この文字列の比較開始位置
		/// @param n1 この文字列の比較文字数
		/// @param s 比較する C スタイル文字列
		/// @return 比較結果 (負の値: this < s, 0: this == s, 正の値: this > s)
		/// @throw std::out_of_range pos1 が範囲外の場合
		[[nodiscard]]
		constexpr int32 compare(size_type pos1, size_type n1, const value_type* s) const;

		/// @brief 文字列の一部を C スタイル文字列の一部と比較します。
		/// @param pos1 この文字列の比較開始位置
		/// @param n1 この文字列の比較文字数
		/// @param s 比較する C スタイル文字列
		/// @param n2 比較する文字列の文字数
		/// @return 比較結果 (負の値: this < s, 0: this == s, 正の値: this > s)
		/// @throw std::out_of_range pos1 が範囲外の場合
		[[nodiscard]]
		constexpr int32 compare(size_type pos1, size_type n1, const value_type* s, size_type n2) const;

		////////////////////////////////////////////////////////////////
		//
		//	starts_with
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列が指定した文字から始まるかを返します。
		/// @param ch 検索する文字
		/// @return 指定した文字から始まる場合 true, それ以外の場合は false
		[[nodiscard]]
		constexpr bool starts_with(value_type ch) const noexcept;

		/// @brief 文字列が指定した文字列から始まるかを返します。
		/// @param s 検索する文字列
		/// @return 指定した文字列から始まる場合 true, それ以外の場合は false
		[[nodiscard]]
		constexpr bool starts_with(const value_type* s) const noexcept;

		/// @brief 文字列が指定した文字列から始まるかを返します。
		/// @param s 検索する文字列
		/// @return 指定した文字列から始まる場合 true, それ以外の場合は false
		[[nodiscard]]
		constexpr bool starts_with(StringView s) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	ends_with
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列が指定した文字で終わるかを返します。
		/// @param ch 検索する文字
		/// @return 指定した文字で終わる場合 true, それ以外の場合は false
		[[nodiscard]]
		constexpr bool ends_with(value_type ch) const noexcept;

		/// @brief 文字列が指定した文字列で終わるかを返します。
		/// @param s 検索する文字列
		/// @return 指定した文字列で終わる場合 true, それ以外の場合は false
		[[nodiscard]]
		constexpr bool ends_with(const value_type* s) const noexcept;

		/// @brief 文字列が指定した文字列で終わるかを返します。
		/// @param s 検索する文字列
		/// @return 指定した文字列で終わる場合 true, それ以外の場合は false
		[[nodiscard]]
		constexpr bool ends_with(StringView s) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	contains
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列が指定した文字を含むかを返します。
		/// @param ch 検索する文字
		/// @return 指定した文字を含む場合 true, それ以外の場合は false
		[[nodiscard]]
		constexpr bool contains(value_type ch) const noexcept;

		/// @brief 文字列が指定した文字列を含むかを返します。
		/// @param s 検索する文字列
		/// @return 指定した文字列を含む場合 true, それ以外の場合は false
		[[nodiscard]]
		constexpr bool contains(const value_type* s) const noexcept;

		/// @brief 文字列が指定した文字列を含むかを返します。
		/// @param s 検索する文字列
		/// @return 指定した文字列を含む場合 true, それ以外の場合は false
		[[nodiscard]]
		constexpr bool contains(StringView s) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	find
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した文字列を先頭から検索します。
		/// @param s 検索する文字列
		/// @param pos 検索を開始する位置 (デフォルトは 0)
		/// @return 見つかった位置、見つからなかった場合は npos
		[[nodiscard]]
		constexpr size_type find(StringView s, size_type pos = 0) const noexcept;

		/// @brief 指定した文字を先頭から検索します。
		/// @param ch 検索する文字
		/// @param pos 検索を開始する位置 (デフォルトは 0)
		/// @return 見つかった位置、見つからなかった場合は npos
		[[nodiscard]]
		constexpr size_type find(value_type ch, size_type pos = 0) const noexcept;

		/// @brief 指定した C スタイル文字列の一部を先頭から検索します。
		/// @param s 検索する C スタイル文字列
		/// @param pos 検索を開始する位置
		/// @param count 検索する文字数
		/// @return 見つかった位置、見つからなかった場合は npos
		[[nodiscard]]
		constexpr size_type find(const value_type* s, size_type pos, size_type count) const noexcept;

		/// @brief 指定した C スタイル文字列を先頭から検索します。
		/// @param s 検索する C スタイル文字列
		/// @param pos 検索を開始する位置 (デフォルトは 0)
		/// @return 見つかった位置、見つからなかった場合は npos
		[[nodiscard]]
		constexpr size_type find(const value_type* s, size_type pos = 0) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	rfind
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した文字列を末尾から検索します。
		/// @param s 検索する文字列
		/// @param pos 検索を開始する位置 (デフォルトは npos)
		/// @return 見つかった位置、見つからなかった場合は npos
		[[nodiscard]]
		constexpr size_type rfind(StringView s, size_type pos = npos) const noexcept;

		/// @brief 指定した文字を末尾から検索します。
		/// @param ch 検索する文字
		/// @param pos 検索を開始する位置 (デフォルトは npos)
		/// @return 見つかった位置、見つからなかった場合は npos
		[[nodiscard]]
		constexpr size_type rfind(value_type ch, size_type pos = npos) const noexcept;

		/// @brief 指定した C スタイル文字列の一部を末尾から検索します。
		/// @param s 検索する C スタイル文字列
		/// @param pos 検索を開始する位置
		/// @param count 検索する文字数
		/// @return 見つかった位置、見つからなかった場合は npos
		[[nodiscard]]
		constexpr size_type rfind(const value_type* s, size_type pos, size_type count) const noexcept;

		/// @brief 指定した C スタイル文字列を末尾から検索します。
		/// @param s 検索する C スタイル文字列
		/// @param pos 検索を開始する位置 (デフォルトは npos)
		/// @return 見つかった位置、見つからなかった場合は npos
		[[nodiscard]]
		constexpr size_type rfind(const value_type* s, size_type pos = npos) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	find_first_of
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した文字列に含まれるいずれかの文字を先頭から検索します。
		/// @param s 検索する文字の集合を表す文字列
		/// @param pos 検索を開始する位置 (デフォルトは 0)
		/// @return 見つかった位置、見つからなかった場合は npos
		[[nodiscard]]
		constexpr size_type find_first_of(StringView s, size_type pos = 0) const noexcept;
		
		/// @brief 指定した文字を先頭から検索します。
		/// @param ch 検索する文字
		/// @param pos 検索を開始する位置 (デフォルトは 0)
		/// @return 見つかった位置、見つからなかった場合は npos
		[[nodiscard]]
		constexpr size_type find_first_of(value_type ch, size_type pos = 0) const noexcept;

		/// @brief 指定した C スタイル文字列に含まれるいずれかの文字を先頭から検索します。
		/// @param s 検索する文字の集合を表す C スタイル文字列
		/// @param pos 検索を開始する位置
		/// @param count 検索する文字数
		/// @return 見つかった位置、見つからなかった場合は npos
		[[nodiscard]]
		constexpr size_type find_first_of(const value_type* s, size_type pos, size_type count) const noexcept;

		/// @brief 指定した C スタイル文字列に含まれるいずれかの文字を先頭から検索します。
		/// @param s 検索する文字の集合を表す C スタイル文字列
		/// @param pos 検索を開始する位置 (デフォルトは 0)
		/// @return 見つかった位置、見つからなかった場合は npos
		[[nodiscard]]
		constexpr size_type find_first_of(const value_type* s, size_type pos = 0) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	find_last_of
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した文字列に含まれるいずれかの文字を末尾から検索します。
		/// @param s 検索する文字の集合を表す文字列
		/// @param pos 検索を開始する位置 (デフォルトは npos)
		/// @return 見つかった位置、見つからなかった場合は npos
		[[nodiscard]]
		constexpr size_type find_last_of(StringView s, size_type pos = npos) const noexcept;

		/// @brief 指定した文字を末尾から検索します。
		/// @param ch 検索する文字
		/// @param pos 検索を開始する位置 (デフォルトは npos)
		/// @return 見つかった位置、見つからなかった場合は npos
		[[nodiscard]]
		constexpr size_type find_last_of(value_type ch, size_type pos = npos) const noexcept;

		/// @brief 指定した C スタイル文字列に含まれるいずれかの文字を末尾から検索します。
		/// @param s 検索する文字の集合を表す C スタイル文字列
		/// @param pos 検索を開始する位置
		/// @param count 検索する文字数
		/// @return 見つかった位置、見つからなかった場合は npos
		[[nodiscard]]
		constexpr size_type find_last_of(const value_type* s, size_type pos, size_type count) const noexcept;

		/// @brief 指定した C スタイル文字列に含まれるいずれかの文字を末尾から検索します。
		/// @param s 検索する文字の集合を表す C スタイル文字列
		/// @param pos 検索を開始する位置 (デフォルトは npos)
		/// @return 見つかった位置、見つからなかった場合は npos
		[[nodiscard]]
		constexpr size_type find_last_of(const value_type* s, size_type pos = npos) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	find_first_not_of
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した文字列に含まれない文字を先頭から検索します。
		/// @param s 除外する文字の集合を表す文字列
		/// @param pos 検索を開始する位置 (デフォルトは 0)
		/// @return 見つかった位置、見つからなかった場合は npos
		[[nodiscard]]
		constexpr size_type find_first_not_of(StringView s, size_type pos = 0) const noexcept;

		/// @brief 指定した文字以外の文字を先頭から検索します。
		/// @param ch 除外する文字
		/// @param pos 検索を開始する位置 (デフォルトは 0)
		/// @return 見つかった位置、見つからなかった場合は npos
		[[nodiscard]]
		constexpr size_type find_first_not_of(value_type ch, size_type pos = 0) const noexcept;

		/// @brief 指定した C スタイル文字列に含まれない文字を先頭から検索します。
		/// @param s 除外する文字の集合を表す C スタイル文字列
		/// @param pos 検索を開始する位置
		/// @param count 検索する文字数
		/// @return 見つかった位置、見つからなかった場合は npos
		[[nodiscard]]
		constexpr size_type find_first_not_of(const value_type* s, size_type pos, size_type count) const noexcept;

		/// @brief 指定した C スタイル文字列に含まれない文字を先頭から検索します。
		/// @param s 除外する文字の集合を表す C スタイル文字列
		/// @param pos 検索を開始する位置 (デフォルトは 0)
		/// @return 見つかった位置、見つからなかった場合は npos
		[[nodiscard]]
		constexpr size_type find_first_not_of(const value_type* s, size_type pos = 0) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	find_last_not_of
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した文字列に含まれない文字を末尾から検索します。
		/// @param s 除外する文字の集合を表す文字列
		/// @param pos 検索を開始する位置 (デフォルトは npos)
		/// @return 見つかった位置、見つからなかった場合は npos
		[[nodiscard]]
		constexpr size_type find_last_not_of(StringView s, size_type pos = npos) const noexcept;

		/// @brief 指定した文字以外の文字を末尾から検索します。
		/// @param ch 除外する文字
		/// @param pos 検索を開始する位置 (デフォルトは npos)
		/// @return 見つかった位置、見つからなかった場合は npos
		[[nodiscard]]
		constexpr size_type find_last_not_of(value_type ch, size_type pos = npos) const noexcept;

		/// @brief 指定した C スタイル文字列に含まれない文字を末尾から検索します。
		/// @param s 除外する文字の集合を表す C スタイル文字列
		/// @param pos 検索を開始する位置
		/// @param count 検索する文字数
		/// @return 見つかった位置、見つからなかった場合は npos
		[[nodiscard]]
		constexpr size_type find_last_not_of(const value_type* s, size_type pos, size_type count) const noexcept;

		/// @brief 指定した C スタイル文字列に含まれない文字を末尾から検索します。
		/// @param s 除外する文字の集合を表す C スタイル文字列
		/// @param pos 検索を開始する位置 (デフォルトは npos)
		/// @return 見つかった位置、見つからなかった場合は npos
		[[nodiscard]]
		constexpr size_type find_last_not_of(const value_type* s, size_type pos = npos) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	hash
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列のハッシュ値を返します。
		/// @return 文字列のハッシュ値
		[[nodiscard]]
		uint64 hash() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	toUTF8
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列を UTF-8 文字列に変換します。
		/// @return 変換された文字列
		[[nodiscard]]
		std::string toUTF8() const;

		////////////////////////////////////////////////////////////////
		//
		//	toUTF16
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列を UTF-16 文字列に変換します。
		/// @return 変換された文字列
		[[nodiscard]]
		std::u16string toUTF16() const;

		////////////////////////////////////////////////////////////////
		//
		//	toWstr
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列を std::wstring に変換します。
		/// @return 変換された文字列
		[[nodiscard]]
		std::wstring toWstr() const;

		////////////////////////////////////////////////////////////////
		//
		//	toUTF32
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列を UTF-32 文字列に変換します。
		/// @return 変換された文字列
		[[nodiscard]]
		constexpr std::u32string toUTF32() const;

		////////////////////////////////////////////////////////////////
		//
		//	view
		//
		////////////////////////////////////////////////////////////////

		/// @brief std::u32string_view を返します。
		/// @return std::u32string_view
		[[nodiscard]]
		constexpr std::u32string_view view() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	toString
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列を String 型に変換します。
		/// @return 変換された文字列
		[[nodiscard]]
		String toString() const;

		////////////////////////////////////////////////////////////////
		//
		//	all
		//
		////////////////////////////////////////////////////////////////

		/// @brief すべての要素が条件を満たすかを返します。
		/// @tparam Fty 条件を記述した関数の型
		/// @param f 条件を記述した関数
		/// @return すべての要素が条件を満たすか、配列が空の場合 true, それ以外の場合は false
		template <class Fty>
		[[nodiscard]]
		constexpr bool all(Fty f) const
			requires std::predicate<Fty&, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	any
		//
		////////////////////////////////////////////////////////////////

		/// @brief 条件を満たす要素があるかを返します。
		/// @tparam Fty 条件を記述した関数の型
		/// @param f 条件を記述した関数
		/// @return 条件を満たす要素が 1 つでもあれば true, それ以外の場合は false
		/// @remark `.contains_if(f)` と同じです。
		template <class Fty>
		[[nodiscard]]
		constexpr bool any(Fty f) const
			requires std::predicate<Fty&, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	case_insensitive_compare
		//
		////////////////////////////////////////////////////////////////

		/// @brief 英字の大小を無視して文字列の大小を比較します。
		/// @param s 比較対象の文字列
		/// @return 比較結果。等しければ 0, 小さければ -1, 大きければ 1		
		[[nodiscard]]
		int32 case_insensitive_compare(StringView s) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	case_insensitive_equals
		//
		////////////////////////////////////////////////////////////////

		/// @brief 英字の大小を無視して文字列を比較します。
		/// @param s 比較対象の文字列
		/// @return 英字の大小を無視した時に文字列が等しい場合 true, それ以外の場合は false	
		[[nodiscard]]
		bool case_insensitive_equals(StringView s) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	capitalized
		//
		////////////////////////////////////////////////////////////////

		/// @brief 最初に登場する英字を大文字にした文字列を返します。
		/// @return 新しい文字列
		[[nodiscard]]
		String capitalized() const;

		////////////////////////////////////////////////////////////////
		//
		//	choice
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列の要素を 1 つランダムに返します。
		/// @return 文字列からランダムに選ばれた要素
		/// @throw std::out_of_range 文字列が空の場合
		[[nodiscard]]
		value_type choice() const;

		/// @brief 指定した乱数エンジンを用いて、文字列の要素を 1 つランダムに返します。
		/// @param urbg 使用する乱数エンジン
		/// @return 文字列からランダムに選ばれた要素
		/// @throw std::out_of_range 文字列が空の場合
		[[nodiscard]]
		value_type choice(Concept::UniformRandomBitGenerator auto&& urbg) const;

		////////////////////////////////////////////////////////////////
		//
		//	contains_if
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した条件を満たす要素があるかを返します。
		/// @tparam Fty 条件を記述した関数の型
		/// @param f 条件を記述した関数
		/// @remark `.any(f)` と同じです。
		/// @return 条件を満たす要素が 1 つでもあれば true, それ以外の場合は false
		template <class Fty>
		[[nodiscard]]
		constexpr bool contains_if(Fty f) const
			requires std::predicate<Fty&, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	count
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した値と等しい要素の個数を返します。
		/// @param ch 検索する値
		/// @return 指定した値と等しい要素の個数	
		[[nodiscard]]
		constexpr int64 count(value_type ch) const noexcept;

		/// @brief 指定した文字列の個数を数えます。
		/// @param s 検索する文字列
		/// @remark 重複する一致も数えます（例: `U"aaa"` から `U"aa"` を検索する場合の結果は 2）。空文字列を検索した場合は 0 を返します。
		/// @return 見つかった文字列の個数
		[[nodiscard]]
		int64 count(StringView s) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	count_if
		//
		////////////////////////////////////////////////////////////////

		/// @brief 条件を満たす要素の個数を返します。
		/// @tparam Fty 条件を記述した関数の型
		/// @param f 条件を記述した関数
		/// @return 条件を満たす要素の個数	
		template <class Fty>
		[[nodiscard]]
		constexpr int64 count_if(Fty f) const
			requires std::predicate<Fty&, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	drop
		//
		////////////////////////////////////////////////////////////////

		/// @brief 先頭の最大 n 個の要素を除いた新しい文字列を返します。
		/// @param n 除く最大要素数
		/// @return 先頭の `Min(n, size())` 個の要素を除いた新しい文字列
		[[nodiscard]]
		constexpr String drop(size_type n) const;

		////////////////////////////////////////////////////////////////
		//
		//	drop_while
		//
		////////////////////////////////////////////////////////////////

		/// @brief 先頭から条件を満たし続ける間の要素を除いた新しい文字列を返します。
		/// @tparam Fty 条件を記述した関数の型
		/// @param f 条件を記述した関数
		/// @return 条件を満たさなくなった最初の位置から末尾までの新しい文字列
		template <class Fty>
		[[nodiscard]]
		constexpr String drop_while(Fty f) const
			requires std::predicate<Fty&, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	each
		//
		////////////////////////////////////////////////////////////////

		/// @brief すべての要素を順番に引数にして関数を呼び出します。
		/// @tparam Fty 呼び出す関数の型
		/// @param f 呼び出す関数
		/// @remark `for (const auto& ch : s) f(ch);` と同じです。
		template <class Fty>
		constexpr void each(Fty f) const
			requires std::invocable<Fty&, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	each_index
		//
		////////////////////////////////////////////////////////////////

		/// @brief すべての要素とそのインデックスを順番に引数にして関数を呼び出します。
		/// @tparam Fty 呼び出す関数の型
		/// @param f 呼び出す関数
		/// @remark `for (size_t i = 0; auto ch : s) f(i++, ch);` と同じです。
		template <class Fty>
		constexpr void each_index(Fty f) const
			requires std::invocable<Fty&, size_t, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	each_sindex
		//
		////////////////////////////////////////////////////////////////

		/// @brief すべての要素とそのインデックスを順番に引数にして関数を呼び出します。
		/// @tparam Fty 呼び出す関数の型
		/// @param f 呼び出す関数
		/// @remark `for (isize i = 0; auto ch : s) f(i++, ch);` と同じです。
		template <class Fty>
		constexpr void each_sindex(Fty f) const
			requires std::invocable<Fty&, isize, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	expandTabs
		//
		////////////////////////////////////////////////////////////////

		/// @brief タブ文字を半角空白に置換した文字列を返します。
		/// @param tabSize タブ置換後の半角空白の数
		/// @return 新しい文字列
		/// @remark 各 `\t` を一律に `tabSize` 個の半角空白へ置換します（列位置に応じたタブストップ整列ではありません）。
		[[nodiscard]]
		String expandTabs(size_type tabSize = 4) const;

		////////////////////////////////////////////////////////////////
		//
		//	fetch
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したインデックスにある要素を返します。インデックスが範囲外の場合デフォルト値を返します。
		/// @param index インデックス
		/// @param defaultValue インデックスが範囲外の場合に返すデフォルト値
		/// @return 指定したインデックスにある要素、範囲外の場合 defaultValue	
		[[nodiscard]]
		constexpr value_type fetch(size_type index, value_type defaultValue) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	filter
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した条件を満たす要素だけを集めた新しい文字列を返します。
		/// @tparam Fty 条件を記述した関数の型
		/// @param f 条件を記述した関数
		/// @return 指定した条件を満たす要素を集めた新しい文字列
		template <class Fty>
		[[nodiscard]]
		constexpr String filter(Fty f) const
			requires std::predicate<Fty&, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	find_if
		//
		////////////////////////////////////////////////////////////////

		/// @brief 最初に条件を満たす要素へのポインタを返します。見つからない場合は nullptr を返します。
		/// @tparam Fty 条件を記述した関数の型
		/// @param f 条件を記述した関数
		/// @return 最初に条件を満たす要素へのポインタ。見つからない場合は nullptr
		/// @remark 結果は元の文字列を借用します。この StringView オブジェクト自体の寿命には依存しません。
		template <class Fty>
		[[nodiscard]]
		constexpr const value_type* find_if(Fty f) const
			requires std::predicate<Fty&, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	get_if
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定位置の要素へのポインタを返します。範囲外では nullptr を返します。
		/// @param index インデックス
		/// @return 指定位置の要素へのポインタ。範囲外の場合は nullptr
		/// @remark 結果は元の文字列を借用します。この StringView オブジェクト自体の寿命には依存しません。
		[[nodiscard]]
		constexpr const value_type* get_if(size_type index) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	indexOf_if
		//
		////////////////////////////////////////////////////////////////

		/// @brief 最初に条件を満たす要素の位置を返します。見つからない場合は none を返します。
		/// @tparam Fty 条件を記述した関数の型
		/// @param f 条件を記述した関数
		/// @return 最初に条件を満たす要素のインデックス。見つからない場合は none
		template <class Fty>
		[[nodiscard]]
		constexpr std::optional<size_type> indexOf_if(Fty f) const
			requires std::predicate<Fty&, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	isSorted
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列が昇順にソートされているかを返します。
		/// @return 文字列が昇順にソートされている場合 true, それ以外の場合は false
		[[nodiscard]]
		constexpr bool isSorted() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	layout
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した文字数で改行するようにした新しい文字列を返します。
		/// @param width 1 行の文字数
		/// @return 新しい文字列
		/// @remark 入力に含まれる `\r` は除去されます。`width` に 0 を指定した場合は 1 として扱われます。
		[[nodiscard]]
		String layout(size_type width) const;

		////////////////////////////////////////////////////////////////
		//
		//	leftPadded
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列の左を埋め文字で埋めた新しい文字列を返します。
		/// @param length 文字列の左を埋め文字で埋めた後の文字列の長さ
		/// @param fillChar 埋め文字
		/// @remark 元の文字列の長さが `length` より大きい場合、元の文字列のコピーが返ります。
		/// @return 新しい文字列
		[[nodiscard]]
		String leftPadded(size_type length, value_type fillChar = U' ') const;

		////////////////////////////////////////////////////////////////
		//
		//	levenshteinDistanceFrom
		//
		////////////////////////////////////////////////////////////////

		/// @brief 別の文字列とのレーベンシュタイン距離を計算して返します。
		/// @param other 別の文字列
		/// @return 別の文字列とのレーベンシュタイン距離
		/// @remark `.levenshteinDistanceTo(other)` と同じです。
		[[nodiscard]]
		size_type levenshteinDistanceFrom(StringView other) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	levenshteinDistanceTo
		//
		////////////////////////////////////////////////////////////////

		/// @brief 別の文字列とのレーベンシュタイン距離を計算して返します。
		/// @param other 別の文字列
		/// @return 別の文字列とのレーベンシュタイン距離
		/// @remark `.levenshteinDistanceFrom(other)` と同じです。
		[[nodiscard]]
		size_type levenshteinDistanceTo(StringView other) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	lowercase, lowercased
		//
		////////////////////////////////////////////////////////////////

		/// @brief 英字をすべて小文字にした新しい文字列を返します。
		/// @return 新しい文字列
		[[nodiscard]]
		String lowercased() const;

		////////////////////////////////////////////////////////////////
		//
		//	leftTrimmed
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列の先頭から ASCII の空白・制御文字を除いた新しい文字列を返します。
		/// @return 新しい文字列
		/// @remark 除去対象は ASCII の空白および制御文字（U+0000..U+0020, U+007F..U+009F）です。全角空白（U+3000）などは含まれません。
		[[nodiscard]]
		String leftTrimmed() const;

		/// @brief 文字列の先頭から指定した文字を除いた新しい文字列を返します。
		/// @param chars 除く文字の集合
		/// @return 新しい文字列
		[[nodiscard]]
		String leftTrimmed(StringView chars) const;

		////////////////////////////////////////////////////////////////
		//
		//	map
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列の各要素に関数を適用した戻り値からなる配列を返します。
		/// @tparam Fty 各文字に適用する関数の型
		/// @param f 各文字を受け取り、配列に格納できる値を返す関数
		/// @return 各文字に `f` を適用した結果の配列
		template <class Fty>
		[[nodiscard]]
		constexpr auto map(Fty f) const
			requires std::invocable<Fty&, const value_type&>
			&& std::is_object_v<std::decay_t<std::invoke_result_t<Fty&, const value_type&>>>
			&& std::constructible_from<std::decay_t<std::invoke_result_t<Fty&, const value_type&>>, std::invoke_result_t<Fty&, const value_type&>>
			&& std::move_constructible<std::decay_t<std::invoke_result_t<Fty&, const value_type&>>>;

		////////////////////////////////////////////////////////////////
		//
		//	none
		//
		////////////////////////////////////////////////////////////////

		/// @brief 条件を満たす要素が存在しないかを返します。
		/// @tparam Fty 条件を記述した関数の型
		/// @param f 条件を記述した関数
		/// @return 条件を満たす要素数が 0 個の場合 true, それ以外の場合は false
		template <class Fty>
		[[nodiscard]]
		constexpr bool none(Fty f) const
			requires std::predicate<Fty&, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	repeat
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列を指定した回数繰り返した新しい文字列を返します。
		/// @param count 繰り返す回数
		/// @return 新しい文字列
		[[nodiscard]]
		String repeat(size_t count) const;

		////////////////////////////////////////////////////////////////
		//
		//	replaced
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した文字を置換した新しい文字列を返します。
		/// @param oldChar 置換対象の文字
		/// @param newChar 置換後の文字
		/// @return 新しい文字列
		[[nodiscard]]
		String replaced(value_type oldChar, value_type newChar) const;

		/// @brief 指定した文字列を置換した新しい文字列を返します。
		/// @param oldStr 置換対象の文字列
		/// @param newStr 置換後の文字列
		/// @return 新しい文字列
		[[nodiscard]]
		String replaced(StringView oldStr, StringView newStr) const;

		////////////////////////////////////////////////////////////////
		//
		//	replaced_if
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した条件を満たす要素を別の文字に置き換えた新しい文字列を返します。
		/// @tparam Fty 条件を記述した関数の型
		/// @param f 条件を記述した関数
		/// @param newChar 置換後の文字
		/// @return 新しい文字列
		template <class Fty>
		[[nodiscard]]
		constexpr String replaced_if(Fty f, value_type newChar) const
			requires std::predicate<Fty&, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	replacedFirst
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した正規表現にマッチする最初の部分文字列を置換した新しい文字列を返します。
		/// @param regexp 置換対象の正規表現
		/// @param replacement マッチした部分文字列を置換する文字列
		/// @return 新しい文字列
		/// @see RegExp::replaceFirst()
		[[nodiscard]]
		String replacedFirst(const RegExp& regexp, StringView replacement) const;

		////////////////////////////////////////////////////////////////
		//
		//	replacedAll
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した正規表現にマッチする部分文字列を置換した新しい文字列を返します。
		/// @param regexp 置換対象の正規表現
		/// @param replacement マッチした部分文字列を置換する文字列
		/// @return 新しい文字列
		/// @see RegExp::replaceAll()
		[[nodiscard]]
		String replacedAll(const RegExp& regexp, StringView replacement) const;

		/// @brief 指定した正規表現にマッチする部分文字列を置換した新しい文字列を返します。
		/// @param regexp 置換対象の正規表現
		/// @param replacementFunc マッチした部分文字列を置換する関数
		/// @return 新しい文字列
		/// @see RegExp::replaceAll()
		[[nodiscard]]
		String replacedAll(const RegExp& regexp, FunctionRef<String(const MatchResults&)> replacementFunc) const;

		////////////////////////////////////////////////////////////////
		//
		//	reversed
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列を反転した文字列を返します。
		/// @return 新しい文字列
		[[nodiscard]]
		String reversed() const;

		////////////////////////////////////////////////////////////////
		//
		//	reverse_each
		//
		////////////////////////////////////////////////////////////////

		/// @brief 各要素を引数にして関数を呼び出します。順番は後ろからです。
		/// @tparam Fty 呼び出す関数の型
		/// @param f 呼び出す関数
		template <class Fty>
		constexpr void reverse_each(Fty f) const
			requires std::invocable<Fty&, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	reverse_view
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列の逆順ビューを返します。
		/// @return 文字列の逆順ビュー
		/// @remark 結果は元の文字列を借用します。この StringView オブジェクト自体の寿命には依存しません。
		[[nodiscard]]
		constexpr auto reverse_view() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	rightPadded
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列の右を埋め文字で埋めた新しい文字列を返します。
		/// @param length 文字列の右を埋め文字で埋めた後の文字列の長さ
		/// @param fillChar 埋め文字
		/// @remark 元の文字列の長さが `length` より大きい場合、元の文字列のコピーが返ります。
		/// @return 新しい文字列
		[[nodiscard]]
		String rightPadded(size_type length, value_type fillChar = U' ') const;

		////////////////////////////////////////////////////////////////
		//
		//	rightTrimmed
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列の末尾から ASCII の空白・制御文字を除いた新しい文字列を返します。
		/// @return 新しい文字列
		/// @remark 除去対象は ASCII の空白および制御文字（U+0000..U+0020, U+007F..U+009F）です。全角空白（U+3000）などは含まれません。
		[[nodiscard]]
		String rightTrimmed() const;

		/// @brief 文字列の末尾から指定した文字を除いた新しい文字列を返します。
		/// @param chars 除く文字の集合
		/// @return 新しい文字列
		[[nodiscard]]
		String rightTrimmed(StringView chars) const;

		////////////////////////////////////////////////////////////////
		//
		//	rotated
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した位置を中心に前半と後半を入れ替えた新しい文字列を返します。
		/// @param index 入れ替える位置
		/// @remark index が文字列の長さ以上の場合、入れ替えは行われません。
		/// @return 新しい文字列
		[[nodiscard]]
		String rotated(size_type index) const;

		////////////////////////////////////////////////////////////////
		//
		//	rsorted
		//
		////////////////////////////////////////////////////////////////

		/// @brief 要素を降順にソートした新しい文字列を返します。
		/// @return 新しい文字列
		[[nodiscard]]
		String rsorted() const;

		////////////////////////////////////////////////////////////////
		//
		//	shuffled
		//
		////////////////////////////////////////////////////////////////

		/// @brief 要素をシャッフルした新しい文字列を返します。
		/// @return 新しい文字列
		[[nodiscard]]
		String shuffled() const;

		/// @brief 指定された乱数生成器を使って要素をシャッフルした新しい文字列を返します。
		/// @param urbg 乱数生成器
		/// @return 新しい文字列
		[[nodiscard]]
		String shuffled(Concept::UniformRandomBitGenerator auto&& urbg) const;

		////////////////////////////////////////////////////////////////
		//
		//	sorted
		//
		////////////////////////////////////////////////////////////////

		/// @brief 要素を昇順にソートした新しい文字列を返します。
		/// @return 新しい文字列
		[[nodiscard]]
		String sorted() const;

		////////////////////////////////////////////////////////////////
		//
		//	sorted_by
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した比較関数を用いて要素を昇順にソートした新しい文字列を返します。
		/// @tparam Fty 比較関数の型
		/// @param f 比較関数
		/// @return 新しい文字列
		template <class Fty>
		[[nodiscard]]
		String sorted_by(Fty f) const
			requires std::strict_weak_order<Fty&, const value_type&, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	split
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した区切り文字で文字列を分割した結果を String の配列で返します。
		/// @param ch 区切り文字
		/// @return 分割された文字列
		[[nodiscard]]
		Array<String, std::allocator<String>> split(value_type ch) const;

		////////////////////////////////////////////////////////////////
		//
		//	splitView
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した区切り文字で文字列を分割した結果を StringView の配列で返します。
		/// @param ch 区切り文字
		/// @return 分割された文字列
		/// @remark 結果は元の文字列を借用します。この StringView オブジェクト自体の寿命には依存しません。
		[[nodiscard]]
		Array<StringView, std::allocator<StringView>> splitView(value_type ch) const;

		////////////////////////////////////////////////////////////////
		//
		//	splitAt
		//
		////////////////////////////////////////////////////////////////

		struct SplitResult;

		/// @brief 指定した位置で文字列を 2 つに分割します。
		/// @param pos 後半の先頭位置（0 から始まる UTF-32 コード単位のインデックス）
		/// @return 前半と後半の文字列ビュー。pos が文字列の長さ以上の場合は `{ *this, U"" }`
		/// @remark 結果は元の文字列を借用します。この StringView オブジェクト自体の寿命には依存しません。
		[[nodiscard]]
		constexpr SplitResult splitAt(size_type pos) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	splitLines
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列を行ごとに分割します。
		/// @return 分割された各行（改行文字を含まない）の配列。空文字列の場合は空の配列
		/// @remark `\r\n`, `\n`, `\r` を改行として扱います。結果は元の文字列を借用し、この StringView オブジェクト自体の寿命には依存しません。
		[[nodiscard]]
		Array<StringView, std::allocator<StringView>> splitLines() const;

		////////////////////////////////////////////////////////////////
		//
		//	swapcased
		//
		////////////////////////////////////////////////////////////////

		/// @brief 英字の大文字と小文字を入れ替えた文字列を返します。
		/// @return 新しい文字列
		[[nodiscard]]
		String swapcased() const;

		////////////////////////////////////////////////////////////////
		//
		//	tail
		//
		////////////////////////////////////////////////////////////////

		/// @brief 末尾の最大 n 個の要素からなる新しい文字列を返します。
		/// @param n 取り出す最大要素数
		/// @return 新しい文字列
		[[nodiscard]]
		constexpr String tail(size_type n) const;

		////////////////////////////////////////////////////////////////
		//
		//	take
		//
		////////////////////////////////////////////////////////////////

		/// @brief 先頭から最大 n 個の要素からなる新しい文字列を返します。
		/// @param n 取り出す最大要素数
		/// @return 新しい文字列
		[[nodiscard]]
		constexpr String take(size_type n) const;

		////////////////////////////////////////////////////////////////
		//
		//	take_while
		//
		////////////////////////////////////////////////////////////////

		/// @brief 先頭から条件を満たし続ける間の要素からなる新しい文字列を返します。
		/// @tparam Fty 条件を記述した関数の型
		/// @param f 条件を記述した関数
		/// @return 新しい文字列
		template <class Fty>
		[[nodiscard]]
		constexpr String take_while(Fty f) const
			requires std::predicate<Fty&, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	trimmed
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列の先頭と末尾から ASCII の空白・制御文字を除いた新しい文字列を返します。
		/// @return 新しい文字列
		/// @remark 除去対象は ASCII の空白および制御文字（U+0000..U+0020, U+007F..U+009F）です。全角空白（U+3000）などは含まれません。
		[[nodiscard]]
		String trimmed() const;

		/// @brief 文字列の先頭と末尾から指定した文字を除いた新しい文字列を返します。
		/// @param chars 除く文字の集合
		/// @return 新しい文字列
		[[nodiscard]]
		String trimmed(StringView chars) const;

		////////////////////////////////////////////////////////////////
		//
		//	uppercased
		//
		////////////////////////////////////////////////////////////////

		/// @brief 英字をすべて大文字にした新しい文字列を返します。
		/// @return 新しい文字列
		[[nodiscard]]
		String uppercased() const;

		////////////////////////////////////////////////////////////////
		//
		//	stable_uniqued
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列をソートせずに、重複する文字を削除した新しい文字列を返します。
		/// @return 新しい文字列
		[[nodiscard]]
		String stable_uniqued() const;

		////////////////////////////////////////////////////////////////
		//
		//	sorted_and_uniqued
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列をソートしたあとに重複する文字を削除した新しい文字列を返します。
		/// @return 新しい文字列
		[[nodiscard]]
		String sorted_and_uniqued() const;

		////////////////////////////////////////////////////////////////
		//
		//	uniqued_consecutive
		//
		////////////////////////////////////////////////////////////////

		/// @brief 同じ文字が連続する場合、その先頭以外を除去した新しい文字列を返します。
		/// @return 新しい文字列
		[[nodiscard]]
		String uniqued_consecutive() const;

		////////////////////////////////////////////////////////////////
		//
		//	values_at
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したインデックスの文字からなる新しい文字列を返します。
		/// @param indices インデックス
		/// @remark `StringView{ U"abcde" }.values_at({0, 3, 4}); // U"ade"`
		/// @return 新しい文字列
		/// @throw std::out_of_range indices のいずれかが文字列の長さ以上の場合
		[[nodiscard]]
		String values_at(std::initializer_list<size_type> indices) const;

		////////////////////////////////////////////////////////////////
		//
		//	without
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した文字を文字列から削除した新しい文字列を返します。
		/// @param ch 削除する文字
		/// @return 新しい文字列
		[[nodiscard]]
		String without(value_type ch) const;

		/// @brief 指定した文字列を削除した新しい文字列を返します。
		/// @param s 削除する文字列
		/// @return 新しい文字列
		[[nodiscard]]
		String without(StringView s) const;

		////////////////////////////////////////////////////////////////
		//
		//	without_at
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したインデックスにある要素を文字列から削除した新しい文字列を返します。
		/// @param index インデックス
		/// @return 新しい文字列
		/// @throw std::out_of_range index が文字列の長さ以上の場合
		[[nodiscard]]
		String without_at(size_type index) const;

		////////////////////////////////////////////////////////////////
		//
		//	without_if
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した条件を満たす要素を削除した新しい文字列を返します。
		/// @tparam Fty 条件を記述した関数の型
		/// @param f 条件を記述した関数
		/// @return 新しい文字列
		template <class Fty>
		[[nodiscard]]
		constexpr String without_if(Fty f) const
			requires std::predicate<Fty&, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	xml_escaped
		//
		////////////////////////////////////////////////////////////////

		/// @brief XML エスケープした文字列を返します。
		/// @remark `&quot;`, `&apos;`, `&amp;`, `&gt;`, `&lt;`（`"`, `'`, `&`, `>`, `<`）のエスケープを行います。
		/// @return 新しい文字列
		[[nodiscard]]
		String xml_escaped() const;

		////////////////////////////////////////////////////////////////
		//
		//	operator ==, operator <=>
		//
		////////////////////////////////////////////////////////////////

		/// @brief 2 つのビューが表す文字列を、大文字と小文字を区別して比較します。
		/// @param lhs 比較する文字列ビュー
		/// @param rhs 比較するもう一方の文字列ビュー
		/// @return 長さと各位置の文字がすべて一致する場合は `true`
		/// @remark ビューの範囲に含まれるヌル文字も比較します。
		/// @see case_insensitive_equals()
		[[nodiscard]]
		friend constexpr bool operator ==(StringView lhs, StringView rhs) noexcept
		{
			if (std::is_constant_evaluated())
			{
				return (lhs.m_view == rhs.m_view);
			}
			else
			{
				const size_t length = lhs.m_view.size();

				if (length != rhs.m_view.size())
				{
					return false;
				}

				const char32* const p1 = lhs.m_view.data();
				const char32* const p2 = rhs.m_view.data();

				if ((length == 0) || (p1 == p2))
				{
					return true;
				}

			# if SIV3D_INTRINSIC(SSE)
				return StringView::StringEquals(p1, p2, length);
			# else
				return (std::memcmp(p1, p2, (length * sizeof(char32))) == 0);
			# endif
			}
		}

		/// @brief 2 つのビューが表す文字列を UTF-32 のコード単位の辞書順で比較します。
		/// @return 左辺が先なら `less`、等しければ `equal`、後なら `greater`
		[[nodiscard]]
		friend constexpr auto operator <=>(StringView, StringView) noexcept = default;

		////////////////////////////////////////////////////////////////
		//
		//	swap
		//
		////////////////////////////////////////////////////////////////

		/// @brief 参照先と長さを交換します。元の文字列は変更しません。
		/// @param lhs 交換する文字列ビュー
		/// @param rhs 交換するもう一方の文字列ビュー
		friend constexpr void swap(StringView& lhs, StringView& rhs) noexcept
		{
			lhs.swap(rhs);
		}

		////////////////////////////////////////////////////////////////
		//
		//	operator +
		//
		////////////////////////////////////////////////////////////////

		/// @brief 二つの文字列ビューを連結した新しい文字列を返します。
		/// @param lhs 左側の文字列ビュー
		/// @param rhs 右側の文字列ビュー
		/// @return 連結された新しい文字列
		friend String operator +(StringView lhs, StringView rhs);

		/// @brief 文字列ビューと C スタイル文字列を連結した新しい文字列を返します。
		/// @param lhs 左側の文字列ビュー
		/// @param rhs 右側の C スタイル文字列
		/// @return 連結された新しい文字列
		friend String operator +(StringView lhs, const value_type* rhs);

		/// @brief 文字列ビューと文字を連結した新しい文字列を返します。
		/// @param lhs 左側の文字列ビュー
		/// @param rhs 右側の文字
		/// @return 連結された新しい文字列
		friend String operator +(StringView lhs, value_type rhs);

		/// @brief C スタイル文字列と文字列ビューを連結した新しい文字列を返します。
		/// @param lhs 左側の C スタイル文字列
		/// @param rhs 右側の文字列ビュー
		/// @return 連結された新しい文字列
		friend String operator +(const value_type* lhs, StringView rhs);

		/// @brief 文字と文字列ビューを連結した新しい文字列を返します。
		/// @param lhs 左側の文字
		/// @param rhs 右側の文字列ビュー
		/// @return 連結された新しい文字列
		friend String operator +(value_type lhs, StringView rhs);

		////////////////////////////////////////////////////////////////
		//
		//	operator <<
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列ビューを出力ストリームに出力します。
		/// @param output 出力ストリーム
		/// @param value 出力する文字列ビュー
		/// @return 出力ストリーム
		friend std::ostream& operator <<(std::ostream& output, const StringView& value);

		/// @brief 文字列ビューを出力ストリームに出力します。
		/// @param output ワイド文字出力ストリーム
		/// @param value 出力する文字列ビュー
		/// @return 出力ストリーム
		friend std::wostream& operator <<(std::wostream& output, const StringView& value);

		/// @brief 文字列ビューを出力ストリームに出力します。
		/// @param output char32 出力ストリーム
		/// @param value 出力する文字列ビュー
		/// @return 出力ストリーム
		friend std::basic_ostream<char32>& operator <<(std::basic_ostream<char32>& output, const StringView& value);

		////////////////////////////////////////////////////////////////
		//
		//	Formatter
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列ビューをフォーマットします。
		/// @param formatData フォーマットデータ
		/// @param s フォーマットする文字列ビュー
		friend void Formatter(FormatData& formatData, StringView s);

		////////////////////////////////////////////////////////////////
		//
		//	StringEquals
		//
		////////////////////////////////////////////////////////////////

		/// @brief 二つの文字列が等しいかを比較します。
		/// @param s1 第一の文字列
		/// @param s2 第二の文字列
		/// @param length 比較する文字数
		/// @return 文字列が等しい場合 true, それ以外の場合は false
		static bool StringEquals(const char32* s1, const char32* s2, size_t length) noexcept;

	private:

		[[noreturn]]
		static void ThrowAtOutOfRange();

		[[noreturn]]
		static void ThrowSubstrOutOfRange();

		[[noreturn]]
		static void ThrowChoiceOutOfRange();

		[[noreturn]]
		static void ThrowValuesAtOutOfRange();

		[[noreturn]]
		static void ThrowWithoutAtOutOfRange();

		[[noreturn]]
		static void ThrowRepeatLengthError();

		string_view_type m_view;
	};

	/// @brief StringView::splitAt() で分割した 2 つの文字列ビュー
	struct StringView::SplitResult
	{
		/// @brief 分割位置より前の文字列ビュー
		StringView prefix;

		/// @brief 分割位置から末尾までの文字列ビュー
		StringView suffix;

		/// @brief 前半と後半がそれぞれ等しいかを返します。
		[[nodiscard]]
		constexpr bool operator ==(const SplitResult&) const = default;
	};

	inline namespace Literals
	{
		inline namespace StringViewLiterals
		{
			////////////////////////////////////////////////////////////////
			//
			//	_sv
			//
			////////////////////////////////////////////////////////////////

			/// @brief 文字列リテラルから StringView オブジェクトを作成します。
			/// @param s 文字列リテラル
			/// @param length 文字列の長さ
			/// @return StringView オブジェクト
			/// @remark 使用例: auto sv = U"Hello"_sv;
			[[nodiscard]]
			inline constexpr StringView operator ""_sv(const char32_t* s, size_t length) noexcept;
		}
	}

	/// @brief ファイルパスを参照する `StringView` の別名
	using FilePathView = StringView;
}

////////////////////////////////////////////////////////////////
//
//	std::hash
//
////////////////////////////////////////////////////////////////

template <>
struct std::hash<s3d::StringView>
{
	[[nodiscard]]
	size_t operator ()(const s3d::StringView& value) const noexcept
	{
		return value.hash();
	}
};

template <>
inline constexpr bool std::ranges::enable_view<s3d::StringView> = true;

template <>
inline constexpr bool std::ranges::enable_borrowed_range<s3d::StringView> = true;

# include "detail/StringView.ipp"

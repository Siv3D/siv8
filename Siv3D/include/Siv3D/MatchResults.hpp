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
# include "Common.hpp"
# include "String.hpp"
# include "Array.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	MatchResults
	//
	////////////////////////////////////////////////////////////////

	/// @brief 正規表現の 1 回分の照合結果
	/// @remark 要素 0 は一致全体、要素 1 以降は番号順のキャプチャです。一致に参加しなかったグループも、空文字列に一致したグループも空の StringView になります。
	/// @remark 各要素は入力文字列を所有しません。ビューを使い終えるまで入力文字列を保持し、変更しないでください。
	class MatchResults
	{
	public:

		using container			= Array<StringView>;
		using value_type		= StringView;
		using const_reference	= const value_type&;
		using reference			= const_reference;
		using const_iterator	= typename container::const_iterator;
		using iterator			= const_iterator;
		using difference_type	= StringView::difference_type;
		using size_type			= typename container::size_type;
		using allocator_type	= typename container::allocator_type;
		using char_type			= StringView::value_type;
		using string_type		= String;

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 一致がないことを表す空の結果を作成します。
		[[nodiscard]]
		MatchResults() = default;

		/// @brief ビューの配列をムーブして照合結果を作成します。
		/// @param matches 一致全体と各キャプチャのビューを順に格納した配列
		[[nodiscard]]
		explicit MatchResults(container&& matches) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	size
		//
		////////////////////////////////////////////////////////////////

		/// @brief 結果の要素数を返します。
		/// @return 一致全体を含む要素数。一致しなければ 0
		[[nodiscard]]
		size_type size() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	empty
		//
		////////////////////////////////////////////////////////////////

		/// @brief 一致がなかったかを返します。
		/// @return 要素がなければ true。長さ 0 の一致がある場合は false
		[[nodiscard]]
		bool empty() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isEmpty
		//
		////////////////////////////////////////////////////////////////

		/// @brief 一致がなかったかを返します。
		/// @return empty() の戻り値
		[[nodiscard]]
		bool isEmpty() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator bool
		//
		////////////////////////////////////////////////////////////////

		/// @brief 一致があったかを返します。
		/// @return 長さ 0 の一致を含め、一致があれば true、それ以外の場合は false
		[[nodiscard]]
		explicit operator bool() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator []
		//
		////////////////////////////////////////////////////////////////

		/// @brief 一致全体またはキャプチャを取得します。
		/// @param index 要素のインデックス。size() 未満である必要があります。
		/// @return 指定したビューへの参照
		[[nodiscard]]
		const_reference operator [](size_type index) const& noexcept SIV3D_LIFETIMEBOUND;

		/// @brief 一時的な照合結果から一致全体またはキャプチャのビューを値で取得します。
		/// @param index 要素のインデックス。size() 未満である必要があります。
		/// @return 入力文字列を参照するビュー
		[[nodiscard]]
		value_type operator [](size_type index) const&& noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	begin, end
		//
		////////////////////////////////////////////////////////////////

		/// @brief 先頭を指すイテレータを返します。
		[[nodiscard]]
		const_iterator begin() const& noexcept SIV3D_LIFETIMEBOUND;

		const_iterator begin() const&& = delete;

		/// @brief 末尾の次を指すイテレータを返します。
		[[nodiscard]]
		const_iterator end() const& noexcept SIV3D_LIFETIMEBOUND;

		const_iterator end() const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	cbegin, cend
		//
		////////////////////////////////////////////////////////////////

		/// @brief 先頭を指すイテレータを返します。
		[[nodiscard]]
		const_iterator cbegin() const& noexcept SIV3D_LIFETIMEBOUND;

		const_iterator cbegin() const&& = delete;

		/// @brief 末尾の次を指すイテレータを返します。
		[[nodiscard]]
		const_iterator cend() const& noexcept SIV3D_LIFETIMEBOUND;

		const_iterator cend() const&& = delete;

	private:

		container m_matches;
	};
}

# include "detail/MatchResults.ipp"

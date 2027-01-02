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
# include "Geometry2D/Geometry2DConcepts.hpp"
# include "Array.hpp"
# include "ArrayAlgorithm.hpp"
# include "ArrayRandom.hpp"
# include "Brush2D.hpp"
# include "Polygon.hpp"

namespace s3d
{
	/// @brief 複数の多角形
	/// @remark 幾何判定に使う場合、面積を持つ要素同士の内部は重ねず、境界の共有は有限個の点に限ります。辺を共有する構成の判定結果は保証しません。
	/// @remark 要素を所有します。ポインタ・イテレータ・span の取得は左辺値に限定され、元の要素の寿命と無効化規則に従います。
	/// @remark 右辺値の要素アクセスは値を返し、const 右辺値からの借用はできません。
	class MultiPolygon
	{
	public:

		using container_type			= Array<Polygon>;

		/// @brief 配列の要素の型
		using value_type				= container_type::value_type;

		/// @brief 要素のポインタ型
		using pointer					= container_type::pointer;
		
		/// @brief 要素の const ポインタ型
		using const_pointer				= container_type::const_pointer;
		
		/// @brief 要素の参照型
		using reference					= container_type::reference;
		
		/// @brief 要素の const 参照型
		using const_reference			= container_type::const_reference;
		
		/// @brief イテレータ型
		using iterator					= container_type::iterator;
		
		/// @brief const イテレータ型
		using const_iterator			= container_type::const_iterator;
		
		/// @brief リバース・イテレータ型
		using reverse_iterator			= container_type::reverse_iterator;
		
		/// @brief const リバース・イテレータ型
		using const_reverse_iterator	= container_type::const_reverse_iterator;
		
		/// @brief 要素の個数を表現する型
		using size_type					= container_type::size_type;
		
		/// @brief 2 つの要素間の距離を表現する型
		using difference_type			= container_type::difference_type;
		
		/// @brief アロケータの型
		using allocator_type			= container_type::allocator_type;

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デフォルトコンストラクタ
		[[nodiscard]]
		MultiPolygon() = default;

		/// @brief コピーコンストラクタ
		/// @param other コピーする配列
		[[nodiscard]]
		MultiPolygon(const MultiPolygon& other) = default;

		/// @brief ムーブコンストラクタ
		/// @param other ムーブする配列
		[[nodiscard]]
		MultiPolygon(MultiPolygon&& other) = default;

		/// @brief Array からのコピーで多角形の配列を作成します。
		/// @param other コピーする配列
		[[nodiscard]]
		MultiPolygon(const container_type& other);

		/// @brief Array からのムーブで多角形の配列を作成します。
		/// @param other ムーブする配列
		[[nodiscard]]
		MultiPolygon(container_type&& other);

		/// @brief count 個の空の Polygon からなる多角形の配列を作成します。
		/// @param count 個数
		[[nodiscard]]
		explicit MultiPolygon(size_type count);

		/// @brief イテレータが指す範囲の要素から多角形の配列を作成します。
		/// @tparam Iterator イテレータ
		/// @param first 範囲の開始位置を指すイテレータ
		/// @param last 範囲の終端位置を指すイテレータ
		template <std::input_iterator Iterator>
		[[nodiscard]]
		MultiPolygon(Iterator first, Iterator last);

		/// @brief 初期化リストから多角形の配列を作成します。
		/// @param init 初期化リスト
		[[nodiscard]]
		MultiPolygon(std::initializer_list<value_type> init);

		/// @brief 範囲から多角形の配列を作成します。
		/// @tparam Range 多角形の範囲
		/// @param tag 範囲から作成することを示すタグ
		/// @param range 多角形の範囲
		template <Concept::ContainerCompatibleRange<Polygon> Range>
		[[nodiscard]]
		MultiPolygon(std::from_range_t tag, Range&& range);

		/// @brief 空の多角形の配列を作成し、`reserve()` します。
		/// @param size `reserve()` するサイズ
		[[nodiscard]]
		explicit MultiPolygon(Arg::reserve_<size_type> size);

		////////////////////////////////////////////////////////////////
		//
		//	operator =
		//
		////////////////////////////////////////////////////////////////

		/// @brief コピー代入演算子
		/// @param other コピーする多角形の配列
		/// @return *this
		MultiPolygon& operator =(const MultiPolygon& other);

		/// @brief ムーブ代入演算子
		/// @param other ムーブする多角形の配列
		/// @return *this
		MultiPolygon& operator =(MultiPolygon&& other) noexcept;

		/// @brief コピー代入演算子
		/// @param other コピーする配列
		/// @return *this
		MultiPolygon& operator =(const container_type& other);

		/// @brief ムーブ代入演算子
		/// @param other ムーブする配列
		/// @return *this
		MultiPolygon& operator =(container_type&& other) noexcept;

		/// @brief リストから多角形の配列を代入します。
		/// @param list 多角形のリスト
		/// @return *this
		MultiPolygon& operator =(std::initializer_list<value_type> list);

		////////////////////////////////////////////////////////////////
		//
		//	assign
		//
		////////////////////////////////////////////////////////////////

		/// @brief イテレータが指す範囲の要素から配列を作成します。
		/// @tparam Iterator イテレータ
		/// @param first 範囲の開始位置を指すイテレータ
		/// @param last 範囲の終端位置を指すイテレータ
		/// @return *this
		template <std::input_iterator Iterator>
		MultiPolygon& assign(Iterator first, Iterator last) &;

		/// @brief 操作後のオブジェクトをムーブして返します。
		template <std::input_iterator Iterator>
		MultiPolygon assign(Iterator first, Iterator last) &&;

		/// @brief リストから配列を作成します。
		/// @param list リスト
		/// @return *this
		MultiPolygon& assign(std::initializer_list<value_type> list) &;

		/// @brief 操作後のオブジェクトをムーブして返します。
		MultiPolygon assign(std::initializer_list<value_type> list) &&;

		////////////////////////////////////////////////////////////////
		//
		//	assign_range
		//
		////////////////////////////////////////////////////////////////

		/// @brief 範囲から配列を作成します。
		/// @tparam Range 範囲の型
		/// @param range 範囲
		/// @return *this
		template <Concept::ContainerCompatibleRange<Polygon> Range>
		MultiPolygon& assign_range(Range&& range) &;

		/// @brief 操作後のオブジェクトをムーブして返します。
		template <Concept::ContainerCompatibleRange<Polygon> Range>
		MultiPolygon assign_range(Range&& range) &&;

		////////////////////////////////////////////////////////////////
		//
		//	get_allocator
		//
		////////////////////////////////////////////////////////////////

		/// @brief アロケータを返します。
		/// @return アロケータ
		[[nodiscard]]
		allocator_type get_allocator() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	asArray
		//
		////////////////////////////////////////////////////////////////

		/// @brief Array への const 参照を返します。
		/// @return Array への const 参照
		[[nodiscard]]
		const container_type& asArray() const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void asArray() const&& = delete;

		/// @brief Array を返します。
		/// @return Array
		[[nodiscard]]
		container_type asArray() && noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	at
		//
		////////////////////////////////////////////////////////////////

		/// @brief 要素にアクセスします。
		/// @param index 要素へのインデックス
		/// @return 要素への参照
		/// @throw std::out_of_range 範囲外アクセスの場合 throw
		const value_type& at(size_type index) const&;

		/// @brief const 右辺値からの借用を禁止します。
		void at(size_type index) const&& = delete;

		/// @brief 要素にアクセスします。
		/// @param index 要素へのインデックス
		/// @return 要素への参照
		/// @throw std::out_of_range 範囲外アクセスの場合 throw
		value_type& at(size_type index)&;

		/// @brief 要素にアクセスします。
		/// @param index 要素へのインデックス
		/// @return 要素
		/// @throw std::out_of_range 範囲外アクセスの場合 throw
		value_type at(size_type index)&&;

		////////////////////////////////////////////////////////////////
		//
		//	operator []
		//
		////////////////////////////////////////////////////////////////

		/// @brief 要素にアクセスします。
		/// @param index 要素へのインデックス
		/// @return 要素への参照
		[[nodiscard]]
		const value_type& operator [](size_type index) const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void operator [](size_type index) const&& = delete;

		/// @brief 要素にアクセスします。
		/// @param index 要素へのインデックス
		/// @return 要素への参照
		[[nodiscard]]
		value_type& operator [](size_type index) & noexcept;

		/// @brief 要素にアクセスします。
		/// @param index 要素へのインデックス
		/// @return 要素
		[[nodiscard]]
		value_type operator [](size_type index) && noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	front
		//
		////////////////////////////////////////////////////////////////

		/// @brief 先頭の要素への参照を返します。
		/// @return 先頭の要素への参照
		[[nodiscard]]
		reference front() & noexcept;

		/// @brief 先頭の要素への参照を返します。
		/// @return 先頭の要素への参照
		[[nodiscard]]
		const_reference front() const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void front() const&& = delete;

		/// @brief 先頭の要素を返します。
		/// @return 先頭の要素
		[[nodiscard]]
		value_type front() && noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	back
		//
		////////////////////////////////////////////////////////////////

		/// @brief 末尾の要素への参照を返します。
		/// @return 末尾の要素への参照
		[[nodiscard]]
		reference back() & noexcept;

		/// @brief 末尾の要素への参照を返します。
		/// @return 末尾の要素への参照
		[[nodiscard]]
		const_reference back() const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void back() const&& = delete;

		/// @brief 末尾の要素を返します。
		/// @return 末尾の要素
		[[nodiscard]]
		value_type back() && noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	data
		//
		////////////////////////////////////////////////////////////////

		/// @brief 先頭の要素を指すポインタを返します。
		/// @return 先頭の要素を指すポインタ
		[[nodiscard]]
		value_type* data() & noexcept;

		/// @brief 先頭の要素を指すポインタを返します。
		/// @return 先頭の要素を指すポインタ
		[[nodiscard]]
		const value_type* data() const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void data() const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	begin, end
		//
		////////////////////////////////////////////////////////////////

		/// @brief 配列の先頭位置を指すイテレータを返します。
		/// @return 配列の先頭位置を指すイテレータ
		[[nodiscard]]
		iterator begin() & noexcept;

		/// @brief 配列の終端位置を指すイテレータを返します。
		/// @remark 有効な範囲は [begin, end) であるため、この位置に要素は存在しません
		/// @return 配列の終端位置を指すイテレータ
		[[nodiscard]]
		iterator end() & noexcept;

		/// @brief 配列の先頭位置を指すイテレータを返します。
		/// @return 配列の先頭位置を指すイテレータ
		[[nodiscard]]
		const_iterator begin() const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void begin() const&& = delete;

		/// @brief 配列の終端位置を指すイテレータを返します。
		/// @remark 有効な範囲は [begin, end) であるため、この位置に要素は存在しません
		/// @return 配列の終端位置を指すイテレータ
		[[nodiscard]]
		const_iterator end() const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void end() const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	cbegin, cend
		//
		////////////////////////////////////////////////////////////////

		/// @brief 配列の先頭位置を指すイテレータを返します。
		/// @return 配列の先頭位置を指すイテレータ
		[[nodiscard]]
		const_iterator cbegin() const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void cbegin() const&& = delete;

		/// @brief 配列の終端位置を指すイテレータを返します。
		/// @remark 有効な範囲は [begin, end) であるため、この位置に要素は存在しません
		/// @return 配列の終端位置を指すイテレータ
		[[nodiscard]]
		const_iterator cend() const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void cend() const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	rbegin, rend
		//
		////////////////////////////////////////////////////////////////

		/// @brief 配列の末尾位置を指すリバース・イテレータを返します。
		/// @return 配列の末尾位置を指すリバース・イテレータ
		[[nodiscard]]
		reverse_iterator rbegin() & noexcept;

		/// @brief 配列の先端位置を指すリバース・イテレータを返します。
		/// @remark 有効な範囲は [rbegin, rend) であるため、この位置に要素は存在しません
		/// @return 配列の先端位置を指すリバース・イテレータ
		[[nodiscard]]
		reverse_iterator rend() & noexcept;

		/// @brief 配列の末尾位置を指すリバース・イテレータを返します。
		/// @return 配列の末尾位置を指すリバース・イテレータ
		[[nodiscard]]
		const_reverse_iterator rbegin() const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void rbegin() const&& = delete;

		/// @brief 配列の先端位置を指すリバース・イテレータを返します。
		/// @remark 有効な範囲は [rbegin, rend) であるため、この位置に要素は存在しません
		/// @return 配列の先端位置を指すリバース・イテレータ
		[[nodiscard]]
		const_reverse_iterator rend() const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void rend() const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	crbegin, crend
		//
		////////////////////////////////////////////////////////////////

		/// @brief 配列の末尾位置を指すリバース・イテレータを返します。
		/// @return 配列の末尾位置を指すリバース・イテレータ
		[[nodiscard]]
		const_reverse_iterator crbegin() const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void crbegin() const&& = delete;

		/// @brief 配列の先端位置を指すリバース・イテレータを返します。
		/// @remark 有効な範囲は [rbegin, rend) であるため、この位置に要素は存在しません
		/// @return 配列の先端位置を指すリバース・イテレータ
		[[nodiscard]]
		const_reverse_iterator crend() const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void crend() const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	empty
		//
		////////////////////////////////////////////////////////////////

		/// @brief 配列が空であるかを返します。
		/// @return 配列が空である場合 true, それ以外の場合は false
		[[nodiscard]]
		bool empty() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isEmpty
		//
		////////////////////////////////////////////////////////////////

		/// @brief 配列が空であるかを返します。
		/// @remark `empty()` と同じです。
		/// @return 配列が空である場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isEmpty() const noexcept;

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
		bool indexInBounds(size_type index) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator bool
		//
		////////////////////////////////////////////////////////////////

		/// @brief 配列が要素を持っているかを返します。
		/// @return 配列が要素を持っている場合 true, それ以外の場合は false
		[[nodiscard]]
		explicit operator bool() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	size
		//
		////////////////////////////////////////////////////////////////

		/// @brief 配列の要素数を返します。
		/// @return 配列の要素数
		[[nodiscard]]
		size_t size() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	ssize
		//
		////////////////////////////////////////////////////////////////

		/// @brief 配列の要素数を符号付き整数型で返します。
		/// @return 配列の要素数
		[[nodiscard]]
		isize ssize() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	max_size
		//
		////////////////////////////////////////////////////////////////

		/// @brief 配列の要素数の最大値を返します。
		/// @return 配列の要素数の最大値
		[[nodiscard]]
		size_t max_size() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	reserve
		//
		////////////////////////////////////////////////////////////////

		/// @brief 要素数 n までメモリの再確保無しで格納できるよう、必要に応じてメモリを再確保します。
		/// @param n メモリを確保する要素数
		void reserve(size_type n);

		////////////////////////////////////////////////////////////////
		//
		//	capacity
		//
		////////////////////////////////////////////////////////////////

		/// @brief メモリの再確保無しで格納できる要素数を返します。
		/// @return メモリの再確保無しで格納できる要素数
		[[nodiscard]]
		size_t capacity() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	shrink_to_fit
		//
		////////////////////////////////////////////////////////////////

		/// @brief 使用するメモリ量を現在のサイズまで切り詰めます。
		/// @remark この関数の呼び出しの後で capacity() == size() になるとは限りません。
		void shrink_to_fit();

		////////////////////////////////////////////////////////////////
		//
		//	clear
		//
		////////////////////////////////////////////////////////////////

		/// @brief 配列の要素を削除し、空の配列にします。
		void clear() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	release
		//
		////////////////////////////////////////////////////////////////

		/// @brief 配列の要素をすべて消去し、メモリも解放します。
		void release();

		////////////////////////////////////////////////////////////////
		//
		//	insert
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した位置に要素を挿入します。
		/// @param pos 挿入する位置
		/// @param value 挿入する値
		/// @return 挿入された要素を指すイテレータ
		iterator insert(const_iterator pos, const value_type& value) &;

		/// @brief 指定した位置に要素を挿入します。
		/// @param pos 挿入する位置
		/// @param value 挿入する値
		/// @return 挿入された要素を指すイテレータ
		iterator insert(const_iterator pos, value_type&& value) &;

		/// @brief 指定した位置にイテレータが指す範囲の要素を挿入します。
		/// @tparam Iterator イテレータ
		/// @param pos 挿入する位置
		/// @param first 範囲の開始位置を指すイテレータ
		/// @param last 範囲の終端位置を指すイテレータ
		/// @return 挿入された要素の先頭を指すイテレータ
		template <std::input_iterator Iterator>
		iterator insert(const_iterator pos, Iterator first, Iterator last) &;

		/// @brief 指定した位置にリストの要素を挿入します。
		/// @param pos 挿入する位置
		/// @param list リスト
		/// @return 挿入された要素の先頭を指すイテレータ
		iterator insert(const_iterator pos, std::initializer_list<value_type> list) &;

		////////////////////////////////////////////////////////////////
		//
		//	insert_range
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した位置に範囲の要素を挿入します。
		/// @param pos 挿入する位置
		/// @param range 挿入する要素の範囲
		/// @return 挿入された要素の先頭を指すイテレータ
		template <Concept::ContainerCompatibleRange<Polygon> Range>
		iterator insert_range(const_iterator pos, Range&& range) &;

		////////////////////////////////////////////////////////////////
		//
		//	emplace
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した位置に要素を構築して挿入します。
		/// @tparam Args 構築する要素の引数の型
		/// @param pos 挿入する位置
		/// @param args 構築する要素の引数
		/// @return 挿入された要素を指すイテレータ
		template <class... Args>
		iterator emplace(const_iterator pos, Args&&... args) &;

		////////////////////////////////////////////////////////////////
		//
		//	append_range
		//
		////////////////////////////////////////////////////////////////

		/// @brief 範囲の要素を配列の末尾に追加します。
		/// @tparam Range 範囲の型
		/// @param range 範囲
		template <Concept::ContainerCompatibleRange<Polygon> Range>
		void append_range(Range&& range);

		////////////////////////////////////////////////////////////////
		//
		//	erase
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した位置の要素を削除します。
		/// @param pos 削除する要素の位置
		/// @return 削除した要素の次の要素を指すイテレータ
		iterator erase(const_iterator pos) &;

		/// @brief 指定した範囲の要素を削除します。
		/// @param first 削除する範囲の開始位置
		/// @param last 削除する範囲の終端位置
		/// @return 削除された範囲の次を指すイテレータ
		iterator erase(const_iterator first, const_iterator last) &;

		////////////////////////////////////////////////////////////////
		//
		//	erase_at
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したインデックスの要素を削除します。
		/// @param index 削除する要素のインデックス
		/// @return *this
		MultiPolygon& erase_at(size_type index) &;

		/// @brief 指定したインデックスの要素を削除します。
		/// @param index 削除する要素のインデックス
		/// @return 削除後の配列
		MultiPolygon erase_at(size_type index) &&;

		////////////////////////////////////////////////////////////////
		//
		//	erase_at_unstable
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したインデックスの要素を削除します。削除後の順序は保証されません。
		/// @param index 削除する要素のインデックス
		/// @return *this
		MultiPolygon& erase_at_unstable(size_type index) &;

		/// @brief 指定したインデックスの要素を削除します。削除後の順序は保証されません。
		/// @param index 削除する要素のインデックス
		/// @return 削除後の MultiPolygon
		[[nodiscard]]
		MultiPolygon erase_at_unstable(size_type index) &&;

		////////////////////////////////////////////////////////////////
		//
		//	erase_all_if
		//
		////////////////////////////////////////////////////////////////

		/// @brief 条件を満たすすべての要素を削除します。
		/// @tparam Fty 要素が条件を満たすかを判定する関数オブジェクトの型
		/// @param f 要素が条件を満たすかを判定する関数オブジェクト
		/// @return 削除した要素の個数
		template <class Fty>
		size_type erase_all_if(Fty f) requires std::predicate<Fty&, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	erase_all_if_unstable
		//
		////////////////////////////////////////////////////////////////

		/// @brief 条件を満たすすべての要素を削除します。削除後の順序は保証されません。
		/// @tparam Fty 要素が条件を満たすかを判定する関数オブジェクトの型
		/// @param f 要素が条件を満たすかを判定する関数オブジェクト
		/// @return 削除した要素の個数
		template <class Fty>
		size_type erase_all_if_unstable(Fty f)
			requires std::predicate<Fty&, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	erase_first_if
		//
		////////////////////////////////////////////////////////////////

		/// @brief 条件を満たす最初の要素を削除します。
		/// @tparam Fty 要素が条件を満たすかを判定する関数オブジェクトの型
		/// @param f 要素が条件を満たすかを判定する関数オブジェクト
		/// @return 要素を削除した場合 true, それ以外の場合は false
		template <class Fty>
		bool erase_first_if(Fty f) requires std::predicate<Fty&, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	erase_first_if_unstable
		//
		////////////////////////////////////////////////////////////////

		/// @brief 条件を満たす最初の要素を削除します。削除後の順序は保証されません。
		/// @tparam Fty 要素が条件を満たすかを判定する関数オブジェクトの型
		/// @param f 要素が条件を満たすかを判定する関数オブジェクト
		/// @return 要素を削除した場合 true, それ以外の場合は false
		template <class Fty>
		bool erase_first_if_unstable(Fty f)
			requires std::predicate<Fty&, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	push_back
		//
		////////////////////////////////////////////////////////////////

		/// @brief 配列の末尾に要素を追加します。
		/// @param value 追加する値
		void push_back(const value_type& value);

		/// @brief 配列の末尾に要素をムーブして追加します。
		/// @param value 追加する値
		void push_back(value_type&& value);

		////////////////////////////////////////////////////////////////
		//
		//	emplace_back
		//
		////////////////////////////////////////////////////////////////

		/// @brief 配列の末尾に要素を構築して追加します。
		/// @tparam Args 構築する要素の引数の型
		/// @param args 構築する要素の引数
		/// @return 追加された要素への参照
		template <class... Args>
		reference emplace_back(Args&&... args) &;

		////////////////////////////////////////////////////////////////
		//
		//	pop_back
		//
		////////////////////////////////////////////////////////////////

		/// @brief 配列の末尾の要素を削除します。
		/// @remark 配列が空の時に呼んではいけません。
		void pop_back();

		////////////////////////////////////////////////////////////////
		//
		//	resize
		//
		////////////////////////////////////////////////////////////////

		/// @brief 配列の要素数を変更します。
		/// @param count 新しい要素数
		void resize(size_type count);

		////////////////////////////////////////////////////////////////
		//
		//	swap
		//
		////////////////////////////////////////////////////////////////

		/// @brief 他の配列と要素を入れ替えます。
		/// @param other 入れ替える配列
		void swap(MultiPolygon& other) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	push_front
		//
		////////////////////////////////////////////////////////////////

		/// @brief 配列の先頭に要素を追加します。
		/// @param value 追加する値
		void push_front(const value_type& value);

		/// @brief 配列の先頭に要素を追加します。
		/// @param value 追加する値
		void push_front(value_type&& value);

		////////////////////////////////////////////////////////////////
		//
		//	emplace_front
		//
		////////////////////////////////////////////////////////////////

		/// @brief 配列の先頭に要素を構築して追加します。
		/// @tparam Args 構築する要素の引数の型
		/// @param args 構築する要素の引数
		/// @return 追加された要素への参照
		template <class... Args>
		reference emplace_front(Args&&... args) &;

		////////////////////////////////////////////////////////////////
		//
		//	pop_front
		//
		////////////////////////////////////////////////////////////////

		/// @brief 配列の先頭から要素を削除します。
		void pop_front();

		////////////////////////////////////////////////////////////////
		//
		//	pop_front_N
		//
		////////////////////////////////////////////////////////////////

		/// @brief 配列の先頭から指定した個数の要素を削除します。
		/// @param n 削除する個数
		/// @remark n が `size()` より多い場合はすべての要素を削除します。
		void pop_front_N(size_type n);

		////////////////////////////////////////////////////////////////
		//
		//	pop_back_N
		//
		////////////////////////////////////////////////////////////////

		/// @brief 配列の末尾から指定した個数の要素を削除します。
		/// @param n 削除する個数
		/// @remark n が `size()` より多い場合はすべての要素を削除します。
		void pop_back_N(size_type n);

		////////////////////////////////////////////////////////////////
		//
		//	operator <<
		//
		////////////////////////////////////////////////////////////////

		/// @brief 配列の末尾に要素を追加します。
		/// @param value 追加する値
		/// @return *this
		MultiPolygon& operator <<(const value_type& value) &;

		/// @brief 操作後のオブジェクトをムーブして返します。
		MultiPolygon operator <<(const value_type& value) &&;

		/// @brief 配列の末尾に要素をムーブして追加します。
		/// @param value 追加する値
		/// @return *this
		MultiPolygon& operator <<(value_type&& value) &;

		/// @brief 操作後のオブジェクトをムーブして返します。
		MultiPolygon operator <<(value_type&& value) &&;

		////////////////////////////////////////////////////////////////
		//
		//	subspan
		//
		////////////////////////////////////////////////////////////////

		/// @brief 部分配列を指す span を返します。
		/// @param pos 部分配列の開始位置
		/// @param count 部分配列の要素数
		/// @return 部分配列を指す span
		[[nodiscard]]
		std::span<value_type> subspan(size_type pos, size_type count) & noexcept;

		/// @brief 部分配列を指す span を返します。
		/// @param pos 部分配列の開始位置
		/// @param count 部分配列の要素数
		/// @return 部分配列を指す span
		[[nodiscard]]
		std::span<const value_type> subspan(size_type pos, size_type count) const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void subspan(size_type pos, size_type count) const&& = delete;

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
		bool all(Fty f) const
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
		template <class Fty>
		[[nodiscard]]
		bool any(Fty f) const
			requires std::predicate<Fty&, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	append
		//
		////////////////////////////////////////////////////////////////

		/// @brief 配列の末尾に別の MultiPolygon の要素を追加します。
		/// @param other 追加する MultiPolygon。自分自身を指定した場合は、元の要素を複製して追加します。
		/// @return *this
		MultiPolygon& append(const MultiPolygon& other) &;

		/// @brief 操作後のオブジェクトをムーブして返します。
		MultiPolygon append(const MultiPolygon& other) &&;

		/// @brief 配列の末尾に別の MultiPolygon の要素をムーブして追加します。
		/// @param other 追加する MultiPolygon。自分自身を指定した場合は何も追加しません。
		/// @return *this
		MultiPolygon& append(MultiPolygon&& other) &;

		/// @brief 操作後のオブジェクトをムーブして返します。
		MultiPolygon append(MultiPolygon&& other) &&;

		/// @brief 配列の末尾に別の配列の要素を追加します。
		/// @param other 追加する配列
		/// @return *this
		MultiPolygon& append(const container_type& other) &;

		/// @brief 操作後のオブジェクトをムーブして返します。
		MultiPolygon append(const container_type& other) &&;

		/// @brief 配列の末尾に指定した範囲の要素を追加します。
		/// @tparam Iterator イテレータの型
		/// @param first 範囲の先頭を指すイテレータ
		/// @param last 範囲の終端を指すイテレータ
		/// @return *this
		template <std::input_iterator Iterator>
		MultiPolygon& append(Iterator first, Iterator last) &;

		/// @brief 操作後のオブジェクトをムーブして返します。
		template <std::input_iterator Iterator>
		MultiPolygon append(Iterator first, Iterator last) &&;

		/// @brief 配列の末尾にリストの要素を追加します。
		/// @param list 追加する要素のリスト
		/// @return *this
		MultiPolygon& append(std::initializer_list<value_type> list) &;

		/// @brief 操作後のオブジェクトをムーブして返します。
		MultiPolygon append(std::initializer_list<value_type> list) &&;

		/// @brief 配列の末尾に count 個の value を追加します。
		/// @param count 追加する要素数
		/// @param value 追加する値
		/// @return *this
		MultiPolygon& append(size_type count, const value_type& value) &;

		/// @brief 操作後のオブジェクトをムーブして返します。
		MultiPolygon append(size_type count, const value_type& value) &&;

		/// @brief 配列の要素をムーブして末尾に追加します。
		/// @return *this
		MultiPolygon& append(container_type&& other) &;

		/// @brief 配列の要素をムーブして末尾に追加します。
		/// @return 操作後のオブジェクト
		MultiPolygon append(container_type&& other) &&;

		////////////////////////////////////////////////////////////////
		//
		//	choice
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形の配列から要素を 1 つランダムに返します。
		/// @return ランダムに選ばれた要素への参照
		[[nodiscard]]
		value_type& choice() &;

		/// @brief 多角形の配列から要素を 1 つランダムに返します。
		/// @return ランダムに選ばれた要素への参照
		[[nodiscard]]
		const value_type& choice() const&;

		/// @brief 選択した要素をムーブして返します。空の場合は std::out_of_range を送出します。
		[[nodiscard]]
		value_type choice() &&
		{
			return std::move(m_polygons).choice();
		}

		void choice() const&& = delete;

		/// @brief 指定した乱数エンジンを用いて、多角形の配列から要素を 1 つランダムに返します。
		/// @param urbg 使用する乱数エンジン
		/// @return ランダムに選ばれた要素への参照
		[[nodiscard]]
		value_type& choice(Concept::UniformRandomBitGenerator auto&& urbg) &;

		/// @brief 指定した乱数エンジンを用いて、多角形の配列から要素を 1 つランダムに返します。
		/// @param urbg 使用する乱数エンジン
		/// @return ランダムに選ばれた要素への参照
		[[nodiscard]]
		const value_type& choice(Concept::UniformRandomBitGenerator auto&& urbg) const&;

		/// @brief 選択した要素をムーブして返します。空の場合は std::out_of_range を送出します。
		[[nodiscard]]
		value_type choice(Concept::UniformRandomBitGenerator auto&& urbg) &&
		{
			return std::move(m_polygons).choice(std::forward<decltype(urbg)>(urbg));
		}

		void choice(Concept::UniformRandomBitGenerator auto&& urbg) const&& = delete;

		/// @brief 多角形の配列から指定した個数だけ重複なくランダムに選んで返します。
		/// @param n 選択する個数
		/// @return ランダムに選ばれた要素の MultiPolygon
		[[nodiscard]]
		MultiPolygon choice(size_t n) const;

		/// @brief 指定した乱数エンジンを用いて、多角形の配列から指定した個数だけ重複なくランダムに選んで返します。
		/// @param n 選択する個数
		/// @param urbg 使用する乱数エンジン
		/// @return ランダムに選ばれた要素の MultiPolygon
		[[nodiscard]]
		MultiPolygon choice(size_t n, Concept::UniformRandomBitGenerator auto&& urbg) const;

		////////////////////////////////////////////////////////////////
		//
		//	chunk
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形の配列を指定した個数の要素を持つグループに分割します。最後のグループの要素数は n 個未満になることがあります。
		/// @param n 1 つのグループが持つ要素数
		/// @return 分割された MultiPolygon のグループ
		[[nodiscard]]
		Array<MultiPolygon> chunk(size_type n) const;

		////////////////////////////////////////////////////////////////
		//
		//	contains_if
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した条件を満たす要素があるかを返します。
		/// @tparam Fty 条件を記述した関数の型
		/// @param f 条件を記述した関数
		/// @return 条件を満たす要素が 1 つでもあれば true, それ以外の場合は false
		template <class Fty>
		[[nodiscard]]
		bool contains_if(Fty f) const
			requires std::predicate<Fty&, const value_type&>;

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
		isize count_if(Fty f) const
			requires std::predicate<Fty&, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	drop
		//
		////////////////////////////////////////////////////////////////

		/// @brief 先頭の Min(n, size()) 個を除いた列を返します。
		/// @remark 右辺値では元の記憶領域を再利用します。
		[[nodiscard]]
		MultiPolygon drop(size_type n) const&;

		/// @brief 先頭の Min(n, size()) 個を除いた列を返します。
		/// @remark 元の記憶領域を再利用します。
		[[nodiscard]]
		MultiPolygon drop(size_type n) &&;

		////////////////////////////////////////////////////////////////
		//
		//	drop_while
		//
		////////////////////////////////////////////////////////////////

		/// @brief 先頭から条件を満たす間の要素を除いた列を返します。
		/// @remark 右辺値では元の記憶領域を再利用します。
		template <class Fty>
		[[nodiscard]]
		MultiPolygon drop_while(Fty f) const&
			requires std::predicate<Fty&, const value_type&>;

		/// @brief 先頭から条件を満たす間の要素を除いた列を返します。
		/// @remark 元の記憶領域を再利用します。
		template <class Fty>
		[[nodiscard]]
		MultiPolygon drop_while(Fty f) &&
			requires std::predicate<Fty&, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	each
		//
		////////////////////////////////////////////////////////////////

		/// @brief すべての要素を順番に引数にして関数を呼び出します。
		/// @tparam Fty 呼び出す関数の型
		/// @param f 呼び出す関数
		template <class Fty>
		void each(Fty f)
			requires std::invocable<Fty&, value_type&>;

		/// @brief すべての要素を順番に引数にして関数を呼び出します。
		/// @tparam Fty 呼び出す関数の型
		/// @param f 呼び出す関数
		template <class Fty>
		void each(Fty f) const
			requires std::invocable<Fty&, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	each_index
		//
		////////////////////////////////////////////////////////////////

		/// @brief すべての要素とそのインデックスを順番に引数にして関数を呼び出します。
		/// @tparam Fty 呼び出す関数の型
		/// @param f 呼び出す関数
		template <class Fty>
		void each_index(Fty f)
			requires std::invocable<Fty&, size_t, value_type&>;

		/// @brief すべての要素とそのインデックスを順番に引数にして関数を呼び出します。
		/// @tparam Fty 呼び出す関数の型
		/// @param f 呼び出す関数
		template <class Fty>
		void each_index(Fty f) const
			requires std::invocable<Fty&, size_t, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	each_sindex
		//
		////////////////////////////////////////////////////////////////

		/// @brief すべての要素とその符号付きインデックスを順番に引数にして関数を呼び出します。
		/// @tparam Fty 呼び出す関数の型
		/// @param f 呼び出す関数
		template <class Fty>
		void each_sindex(Fty f)
			requires std::invocable<Fty&, isize, value_type&>;

		/// @brief すべての要素とその符号付きインデックスを順番に引数にして関数を呼び出します。
		/// @tparam Fty 呼び出す関数の型
		/// @param f 呼び出す関数
		template <class Fty>
		void each_sindex(Fty f) const
			requires std::invocable<Fty&, isize, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	fetch
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したインデックスの要素を返します。範囲外の場合はデフォルト値を返します。
		/// @tparam U デフォルト値の型
		/// @param index インデックス
		/// @param defaultValue 範囲外の場合に返すデフォルト値
		/// @return 指定したインデックスの要素、範囲外の場合は defaultValue
		template <class U>
		[[nodiscard]]
		value_type fetch(size_type index, U&& defaultValue) const
			noexcept(std::is_nothrow_constructible_v<value_type, U> && std::is_nothrow_copy_constructible_v<value_type>)
			requires std::constructible_from<value_type, U>;

		////////////////////////////////////////////////////////////////
		//
		//	fill
		//
		////////////////////////////////////////////////////////////////

		/// @brief すべての要素に同じ値を代入します。
		/// @param value 代入する値
		/// @return *this
		MultiPolygon& fill(const value_type& value) &;

		/// @brief 操作後のオブジェクトをムーブして返します。
		MultiPolygon fill(const value_type& value) &&;

		////////////////////////////////////////////////////////////////
		//
		//	filter
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した条件を満たす要素だけを集めた新しい MultiPolygon を返します。
		/// @tparam Fty 条件を記述した関数の型
		/// @param f 条件を記述した関数
		/// @return 条件を満たす要素を集めた新しい MultiPolygon
		template <class Fty>
		[[nodiscard]]
		MultiPolygon filter(Fty f) const&
			requires std::predicate<Fty&, const value_type&>;
		/// @brief 条件を満たす要素を順序を保って残し、元の記憶領域を再利用します。
		template <class Fty>
		[[nodiscard]]
		MultiPolygon filter(Fty f) &&
			requires std::predicate<Fty&, const value_type&>;


		////////////////////////////////////////////////////////////////
		//
		//	find_if
		//
		////////////////////////////////////////////////////////////////

		/// @brief 最初に条件を満たす要素へのポインタを返します。見つからない場合は nullptr を返します。
		template <class Fty>
		[[nodiscard]]
		value_type* find_if(Fty f) &
			requires std::predicate<Fty&, const value_type&>;

		/// @brief 最初に条件を満たす要素へのポインタを返します。見つからない場合は nullptr を返します。
		template <class Fty>
		[[nodiscard]]
		const value_type* find_if(Fty f) const&
			requires std::predicate<Fty&, const value_type&>;

		template <class Fty>
		void find_if(Fty) const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	fold_left
		//
		////////////////////////////////////////////////////////////////

		/// @brief 要素を左から順番に関数へ適用し、1 つの値にまとめます。
		/// @tparam R 初期値の型
		/// @tparam Fty 適用する関数の型
		/// @param init 初期値
		/// @param f 適用する関数
		/// @return まとめられた値
		template <class R, class Fty>
		auto fold_left(R init, Fty f) const;

		////////////////////////////////////////////////////////////////
		//
		//	get_if
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定位置の要素へのポインタを返します。範囲外では nullptr を返します。
		[[nodiscard]]
		value_type* get_if(size_type index) & noexcept;

		/// @brief 指定位置の要素へのポインタを返します。範囲外では nullptr を返します。
		[[nodiscard]]
		const value_type* get_if(size_type index) const& noexcept;

		void get_if(size_type) const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	indexOf_if
		//
		////////////////////////////////////////////////////////////////

		/// @brief 最初に条件を満たす要素の位置を返します。見つからない場合は none を返します。
		template <class Fty>
		[[nodiscard]]
		Optional<size_type> indexOf_if(Fty f) const
			requires std::predicate<Fty&, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	map
		//
		////////////////////////////////////////////////////////////////

		/// @brief 各多角形に関数を適用して新しい配列を作成します。
		/// @tparam Fty 各要素に適用する関数の型
		/// @param f 各多角形の const 参照を受け取り、配列に格納できる値を返す関数
		/// @return 適用結果を元の順序で値として格納した配列
		/// @remark `&Polygon::area` のようなメンバポインタも指定できます。
		template <class Fty>
		[[nodiscard]]
		auto map(Fty f) const
			requires detail::ArrayMapFunction<Fty, value_type>;

		////////////////////////////////////////////////////////////////
		//
		//	none
		//
		////////////////////////////////////////////////////////////////

		/// @brief 条件を満たす要素が存在しないかを返します。
		/// @tparam Fty 条件を記述した関数の型
		/// @param f 条件を記述した関数
		/// @return 条件を満たす要素が存在しなければ true, それ以外の場合は false
		template <class Fty>
		[[nodiscard]]
		bool none(Fty f) const
			requires std::predicate<Fty&, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	slice
		//
		////////////////////////////////////////////////////////////////

		/// @brief index から末尾までを返します。index > size() は std::out_of_range を送出します。
		/// @remark 右辺値では元の記憶領域を再利用します。
		[[nodiscard]]
		MultiPolygon slice(size_type index) const&;

		/// @brief 指定した範囲を返します。不正な範囲では std::out_of_range を送出します。
		/// @remark 元の記憶領域を再利用します。
		[[nodiscard]]
		MultiPolygon slice(size_type index) &&;

		/// @brief 指定した範囲の要素からなる新しい MultiPolygon を返します。
		/// @param index 開始インデックス
		/// @param length 要素数
		/// @return 新しい MultiPolygon
		[[nodiscard]]
		MultiPolygon slice(size_type index, size_type length) const&;

		/// @brief 指定した範囲の要素からなる新しい MultiPolygon を返します。
		/// @param index 開始インデックス
		/// @param length 要素数
		/// @return 新しい MultiPolygon
		[[nodiscard]]
		MultiPolygon slice(size_type index, size_type length) &&;

		////////////////////////////////////////////////////////////////
		//
		//	head_span
		//
		////////////////////////////////////////////////////////////////

		/// @brief 先頭から最大 n 個の要素を参照する span を返します。
		[[nodiscard]]
		std::span<value_type> head_span(size_type n) & noexcept;

		/// @brief 先頭から最大 n 個の要素を参照する span を返します。
		[[nodiscard]]
		std::span<const value_type> head_span(size_type n) const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void head_span(size_type n) const&& = delete;

		/// @brief 先頭から最大 n 個の要素を参照する span を返します。
		/// @param n 参照する最大要素数
		/// @return 先頭から最大 n 個の要素を参照する `std::span`
		std::span<value_type> head_span(size_type n) && = delete;

		////////////////////////////////////////////////////////////////
		//
		//	head_view
		//
		////////////////////////////////////////////////////////////////

		/// @brief 先頭から最大 n 個の要素を参照するビューを返します。
		[[nodiscard]]
		auto head_view(size_type n) & noexcept;

		/// @brief 先頭から最大 n 個の要素を参照するビューを返します。
		[[nodiscard]]
		auto head_view(size_type n) const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void head_view(size_type n) const&& = delete;

		/// @brief 先頭から最大 n 個の要素を保持するビューを返します。
		[[nodiscard]]
		auto head_view(size_type n) && noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	in_groups
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形の配列を指定したグループ数に分割します。
		/// @param group グループ数
		/// @remark group が要素数より大きい場合、空のグループは作られず、返されるグループ数は要素数になります。
		/// @return 分割した MultiPolygon のグループ
		[[nodiscard]]
		Array<MultiPolygon> in_groups(size_type group) const;

		////////////////////////////////////////////////////////////////
		//
		//	tail
		//
		////////////////////////////////////////////////////////////////

		/// @brief 末尾の最大 n 個の要素を含む新しい MultiPolygon を返します。
		/// @param n 取り出す最大要素数
		/// @return 新しい MultiPolygon
		[[nodiscard]]
		MultiPolygon tail(size_type n) const&;

		/// @brief 末尾の最大 n 個の要素を含む新しい MultiPolygon を返します。
		/// @param n 取り出す最大要素数
		/// @return 新しい MultiPolygon
		[[nodiscard]]
		MultiPolygon tail(size_type n) &&;

		////////////////////////////////////////////////////////////////
		//
		//	tail_span
		//
		////////////////////////////////////////////////////////////////

		/// @brief 末尾の最大 n 個の要素を参照する span を返します。
		[[nodiscard]]
		std::span<value_type> tail_span(size_type n) & noexcept;

		/// @brief 末尾の最大 n 個の要素を参照する span を返します。
		[[nodiscard]]
		std::span<const value_type> tail_span(size_type n) const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void tail_span(size_type n) const&& = delete;

		/// @brief 末尾の最大 n 個の要素を参照する span を返します。
		/// @param n 参照する最大要素数
		/// @return 末尾の最大 n 個の要素を参照する `std::span`
		std::span<value_type> tail_span(size_type n) && = delete;

		////////////////////////////////////////////////////////////////
		//
		//	tail_view
		//
		////////////////////////////////////////////////////////////////

		/// @brief 末尾の最大 n 個の要素を参照するビューを返します。
		[[nodiscard]]
		auto tail_view(size_type n) & noexcept;

		/// @brief 末尾の最大 n 個の要素を参照するビューを返します。
		[[nodiscard]]
		auto tail_view(size_type n) const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void tail_view(size_type n) const&& = delete;

		/// @brief 末尾の最大 n 個の要素を保持するビューを返します。
		[[nodiscard]]
		auto tail_view(size_type n) && noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	take
		//
		////////////////////////////////////////////////////////////////

		/// @brief 先頭から最大 n 個の要素を含む新しい MultiPolygon を返します。
		/// @param n 取り出す最大要素数
		/// @return 新しい MultiPolygon
		[[nodiscard]]
		MultiPolygon take(size_type n) const&;

		/// @brief 先頭から最大 n 個の要素を含む新しい MultiPolygon を返します。
		/// @param n 取り出す最大要素数
		/// @return 新しい MultiPolygon
		[[nodiscard]]
		MultiPolygon take(size_type n) &&;

		////////////////////////////////////////////////////////////////
		//
		//	take_while
		//
		////////////////////////////////////////////////////////////////

		/// @brief 先頭から条件を満たさなくなる直前までの要素からなる新しい MultiPolygon を返します。
		template <class Fty>
		[[nodiscard]]
		MultiPolygon take_while(Fty f) const&
			requires std::predicate<Fty&, const value_type&>;

		/// @brief 先頭から条件を満たさなくなる直前までの要素からなる新しい MultiPolygon を返します。
		template <class Fty>
		[[nodiscard]]
		MultiPolygon take_while(Fty f) &&
			requires std::predicate<Fty&, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	values_at
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したインデックスの要素からなる新しい MultiPolygon を返します。
		/// @param indices インデックス
		/// @return 新しい MultiPolygon
		[[nodiscard]]
		MultiPolygon values_at(std::initializer_list<size_type> indices) const;

		////////////////////////////////////////////////////////////////
		//
		//	without_at
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したインデックスの要素を除いた新しい MultiPolygon を返します。
		[[nodiscard]]
		MultiPolygon without_at(size_type index) const&;

		/// @brief 指定したインデックスの要素を除いた新しい MultiPolygon を返します。
		[[nodiscard]]
		MultiPolygon without_at(size_type index) &&;

		////////////////////////////////////////////////////////////////
		//
		//	without_if
		//
		////////////////////////////////////////////////////////////////

		/// @brief 条件を満たす要素を除いた新しい MultiPolygon を返します。
		/// @tparam Fty 条件を記述した関数の型
		/// @param f 条件を記述した関数
		/// @return 条件を満たす要素を除いた MultiPolygon
		template <class Fty>
		[[nodiscard]]
		MultiPolygon without_if(Fty f) const&
			requires std::predicate<Fty&, const value_type&>;

		/// @brief 条件を満たす要素を除いた新しい MultiPolygon を返します。
		/// @tparam Fty 条件を記述した関数の型
		/// @param f 条件を記述した関数
		/// @return 条件を満たす要素を除いた MultiPolygon
		template <class Fty>
		[[nodiscard]]
		MultiPolygon without_if(Fty f) &&
			requires std::predicate<Fty&, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	replace_if, replaced_if
		//
		////////////////////////////////////////////////////////////////

		/// @brief 条件を満たすすべての要素を別の値に置き換えます。
		/// @tparam Fty 条件を記述した関数の型
		/// @param f 条件を記述した関数
		/// @param newValue 新しい値
		/// @return *this
		template <class Fty>
		MultiPolygon& replace_if(Fty f, const value_type& newValue) &
			requires std::predicate<Fty&, const value_type&>;

		/// @brief 条件を満たすすべての要素を別の値に置き換えた MultiPolygon を返します。
		/// @tparam Fty 条件を記述した関数の型
		/// @param f 条件を記述した関数
		/// @param newValue 新しい値
		/// @return 置き換え後の MultiPolygon
		template <class Fty>
		[[nodiscard]]
		MultiPolygon replace_if(Fty f, const value_type& newValue) &&
			requires std::predicate<Fty&, const value_type&>;

		/// @brief 条件を満たすすべての要素を別の値に置き換えた MultiPolygon を返します。
		/// @tparam Fty 条件を記述した関数の型
		/// @param f 条件を記述した関数
		/// @param newValue 新しい値
		/// @return 置き換え後の MultiPolygon
		template <class Fty>
		[[nodiscard]]
		MultiPolygon replaced_if(Fty f, const value_type& newValue) const&
			requires std::predicate<Fty&, const value_type&>;

		/// @brief 条件を満たすすべての要素を別の値に置き換えた MultiPolygon を返します。
		/// @tparam Fty 条件を記述した関数の型
		/// @param f 条件を記述した関数
		/// @param newValue 新しい値
		/// @return 置き換え後の MultiPolygon
		template <class Fty>
		[[nodiscard]]
		MultiPolygon replaced_if(Fty f, const value_type& newValue) &&
			requires std::predicate<Fty&, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	reverse, reversed
		//
		////////////////////////////////////////////////////////////////

		/// @brief 要素を逆順に並び替えます。
		/// @return *this
		MultiPolygon& reverse() &;

		/// @brief 要素を逆順に並び替えた MultiPolygon を返します。
		/// @return 逆順に並び替えた MultiPolygon
		[[nodiscard]]
		MultiPolygon reverse() &&;

		/// @brief 要素を逆順に並び替えた MultiPolygon を返します。
		/// @return 逆順に並び替えた MultiPolygon
		[[nodiscard]]
		MultiPolygon reversed() const&;

		/// @brief 要素を逆順に並び替えた MultiPolygon を返します。
		/// @return 逆順に並び替えた MultiPolygon
		[[nodiscard]]
		MultiPolygon reversed() &&;

		////////////////////////////////////////////////////////////////
		//
		//	reverse_each
		//
		////////////////////////////////////////////////////////////////

		/// @brief すべての要素を逆順に引数にして関数を呼び出します。
		/// @tparam Fty 呼び出す関数の型
		/// @param f 呼び出す関数
		template <class Fty>
		void reverse_each(Fty f)
			requires std::invocable<Fty&, value_type&>;

		/// @brief すべての要素を逆順に引数にして関数を呼び出します。
		/// @tparam Fty 呼び出す関数の型
		/// @param f 呼び出す関数
		template <class Fty>
		void reverse_each(Fty f) const
			requires std::invocable<Fty&, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	reverse_view
		//
		////////////////////////////////////////////////////////////////

		/// @brief 要素を逆順に参照するビューを返します。
		/// @return 要素を逆順に参照するビュー
		[[nodiscard]]
		auto reverse_view() &;

		/// @brief 要素を逆順に参照するビューを返します。
		/// @return 要素を逆順に参照するビュー
		[[nodiscard]]
		auto reverse_view() const&;

		/// @brief const 右辺値からの借用を禁止します。
		void reverse_view() const&& = delete;

		/// @brief 要素を逆順に保持するビューを返します。
		/// @return 要素を逆順に保持するビュー
		[[nodiscard]]
		auto reverse_view() &&;

		////////////////////////////////////////////////////////////////
		//
		//	shuffle, shuffled
		//
		////////////////////////////////////////////////////////////////

		/// @brief 要素の並び順をランダムにシャッフルします。
		/// @return *this
		MultiPolygon& shuffle() &;

		/// @brief 要素の並び順をランダムにシャッフルした MultiPolygon を返します。
		/// @return シャッフルした MultiPolygon
		[[nodiscard]]
		MultiPolygon shuffle() &&;

		/// @brief 要素の並び順をランダムにシャッフルした MultiPolygon を返します。
		/// @return シャッフルした MultiPolygon
		[[nodiscard]]
		MultiPolygon shuffled() const&;

		/// @brief 要素の並び順をランダムにシャッフルした MultiPolygon を返します。
		/// @return シャッフルした MultiPolygon
		[[nodiscard]]
		MultiPolygon shuffled() &&;

		/// @brief 指定した乱数エンジンを用いて要素をシャッフルします。
		/// @param urbg 使用する乱数エンジン
		/// @return *this
		MultiPolygon& shuffle(Concept::UniformRandomBitGenerator auto&& urbg) &;

		/// @brief 指定した乱数エンジンを用いて要素をシャッフルした MultiPolygon を返します。
		/// @param urbg 使用する乱数エンジン
		/// @return シャッフルした MultiPolygon
		[[nodiscard]]
		MultiPolygon shuffle(Concept::UniformRandomBitGenerator auto&& urbg) &&;

		/// @brief 指定した乱数エンジンを用いて要素をシャッフルした MultiPolygon を返します。
		/// @param urbg 使用する乱数エンジン
		/// @return シャッフルした MultiPolygon
		[[nodiscard]]
		MultiPolygon shuffled(Concept::UniformRandomBitGenerator auto&& urbg) const&;

		/// @brief 指定した乱数エンジンを用いて要素をシャッフルした MultiPolygon を返します。
		/// @param urbg 使用する乱数エンジン
		/// @return シャッフルした MultiPolygon
		[[nodiscard]]
		MultiPolygon shuffled(Concept::UniformRandomBitGenerator auto&& urbg) &&;

		////////////////////////////////////////////////////////////////
		//
		//	sort_by, sorted_by
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した比較関数を用いて要素を並び替えます。
		/// @tparam Fty 比較に使用する関数の型
		/// @param f 比較に使用する関数
		/// @return *this
		template <class Fty>
		MultiPolygon& sort_by(Fty f) &
			requires std::strict_weak_order<Fty&, const value_type&, const value_type&>;

		/// @brief 指定した比較関数を用いて要素を並び替えた MultiPolygon を返します。
		/// @tparam Fty 比較に使用する関数の型
		/// @param f 比較に使用する関数
		/// @return 並び替えた MultiPolygon
		template <class Fty>
		[[nodiscard]]
		MultiPolygon sort_by(Fty f) &&
			requires std::strict_weak_order<Fty&, const value_type&, const value_type&>;

		/// @brief 指定した比較関数を用いて要素を並び替えた MultiPolygon を返します。
		/// @tparam Fty 比較に使用する関数の型
		/// @param f 比較に使用する関数
		/// @return 並び替えた MultiPolygon
		template <class Fty>
		[[nodiscard]]
		MultiPolygon sorted_by(Fty f) const&
			requires std::strict_weak_order<Fty&, const value_type&, const value_type&>;

		/// @brief 指定した比較関数を用いて要素を並び替えた MultiPolygon を返します。
		/// @tparam Fty 比較に使用する関数の型
		/// @param f 比較に使用する関数
		/// @return 並び替えた MultiPolygon
		template <class Fty>
		[[nodiscard]]
		MultiPolygon sorted_by(Fty f) &&
			requires std::strict_weak_order<Fty&, const value_type&, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	stable_sort_by, stable_sorted_by
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した比較関数を用いて要素を相対順序を保ちながら並び替えます。
		/// @tparam Fty 比較に使用する関数の型
		/// @param f 比較に使用する関数
		/// @return *this
		template <class Fty>
		MultiPolygon& stable_sort_by(Fty f) &
			requires std::strict_weak_order<Fty&, const value_type&, const value_type&>;

		/// @brief 指定した比較関数を用いて要素を相対順序を保ちながら並び替えた MultiPolygon を返します。
		/// @tparam Fty 比較に使用する関数の型
		/// @param f 比較に使用する関数
		/// @return 安定ソートした MultiPolygon
		template <class Fty>
		[[nodiscard]]
		MultiPolygon stable_sort_by(Fty f) &&
			requires std::strict_weak_order<Fty&, const value_type&, const value_type&>;

		/// @brief 指定した比較関数を用いて要素を相対順序を保ちながら並び替えた MultiPolygon を返します。
		/// @tparam Fty 比較に使用する関数の型
		/// @param f 比較に使用する関数
		/// @return 安定ソートした MultiPolygon
		template <class Fty>
		[[nodiscard]]
		MultiPolygon stable_sorted_by(Fty f) const&
			requires std::strict_weak_order<Fty&, const value_type&, const value_type&>;

		/// @brief 指定した比較関数を用いて要素を相対順序を保ちながら並び替えた MultiPolygon を返します。
		/// @tparam Fty 比較に使用する関数の型
		/// @param f 比較に使用する関数
		/// @return 安定ソートした MultiPolygon
		template <class Fty>
		[[nodiscard]]
		MultiPolygon stable_sorted_by(Fty f) &&
			requires std::strict_weak_order<Fty&, const value_type&, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	operator >>
		//
		////////////////////////////////////////////////////////////////

		/// @brief 各要素に関数を適用します。
		/// @tparam Fty 各要素に適用する関数の型
		/// @param f 各要素に適用する関数
		/// @remark Fty が戻り値を持たない場合は `.each(f)`、戻り値を持つ場合は `.map(f)` と同じです。
		/// @return 各要素に関数を適用した結果の配列。Fty が戻り値を持たない場合は void
		template <class Fty>
		auto operator >>(Fty f) const
			requires std::invocable<Fty&, const value_type&>;

		////////////////////////////////////////////////////////////////
		//
		//	movedBy
		//
		////////////////////////////////////////////////////////////////

		/// @brief 平行移動した多角形を返します。
		/// @param x X 方向の移動量
		/// @param y Y 方向の移動量
		/// @return 平行移動した多角形
		[[nodiscard]]
		MultiPolygon movedBy(double x, double y) const&;

		/// @brief 平行移動した多角形を返します。
		/// @param x X 方向の移動量
		/// @param y Y 方向の移動量
		/// @return 平行移動した多角形
		[[nodiscard]]
		MultiPolygon movedBy(double x, double y) && noexcept;

		/// @brief 平行移動した多角形を返します。
		/// @param v 移動量
		/// @return 平行移動した多角形
		[[nodiscard]]
		MultiPolygon movedBy(Vec2 v) const&;

		/// @brief 平行移動した多角形を返します。
		/// @param v 移動量
		/// @return 平行移動した多角形
		[[nodiscard]]
		MultiPolygon movedBy(Vec2 v) && noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	moveBy
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形を平行移動します。
		/// @param x X 方向の移動量
		/// @param y Y 方向の移動量
		/// @return *this
		MultiPolygon& moveBy(double x, double y) & noexcept;

		/// @brief 操作後のオブジェクトをムーブして返します。
		MultiPolygon moveBy(double x, double y) && noexcept;

		/// @brief 多角形を平行移動します。
		/// @param v 移動量
		/// @return *this
		MultiPolygon& moveBy(Vec2 v) & noexcept;

		/// @brief 操作後のオブジェクトをムーブして返します。
		MultiPolygon moveBy(Vec2 v) && noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withOffset
		//
		////////////////////////////////////////////////////////////////

		/// @brief 平行移動した多角形の配列を返します。
		/// @param x X 方向の移動量
		/// @param y Y 方向の移動量
		/// @return 平行移動した多角形の配列
		MultiPolygon withOffset(double x, double y) const&;

		/// @brief 平行移動した多角形の配列を返します。
		/// @param x X 方向の移動量
		/// @param y Y 方向の移動量
		/// @return 平行移動した多角形の配列
		MultiPolygon withOffset(double x, double y) && noexcept;

		/// @brief 平行移動した多角形の配列を返します。
		/// @param v 移動量
		/// @return 平行移動した多角形の配列
		MultiPolygon withOffset(Vec2 v) const&;

		/// @brief 平行移動した多角形の配列を返します。
		/// @param v 移動量
		/// @return 平行移動した多角形の配列
		MultiPolygon withOffset(Vec2 v) && noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withOffsetX, withOffsetY
		//
		////////////////////////////////////////////////////////////////

		/// @brief X 方向に平行移動した多角形の配列を返します。
		/// @param x X 方向の移動量
		/// @return X 方向に平行移動した多角形の配列
		MultiPolygon withOffsetX(double x) const&;

		/// @brief X 方向に平行移動した多角形の配列を返します。
		/// @param x X 方向の移動量
		/// @return X 方向に平行移動した多角形の配列
		MultiPolygon withOffsetX(double x) && noexcept;

		/// @brief Y 方向に平行移動した多角形の配列を返します。
		/// @param y Y 方向の移動量
		/// @return Y 方向に平行移動した多角形の配列
		MultiPolygon withOffsetY(double y) const&;

		/// @brief Y 方向に平行移動した多角形の配列を返します。
		/// @param y Y 方向の移動量
		/// @return Y 方向に平行移動した多角形の配列
		MultiPolygon withOffsetY(double y) && noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	rotated
		//
		////////////////////////////////////////////////////////////////

		/// @brief 原点 (0, 0) を中心に回転した多角形の配列を返します。
		/// @param angle 回転角度（ラジアン）
		/// @return 回転した多角形の配列
		[[nodiscard]]
		MultiPolygon rotated(double angle) const&;

		/// @brief 原点 (0, 0) を中心に回転した多角形の配列を返します。
		/// @param angle 回転角度（ラジアン）
		/// @return 回転した多角形の配列
		[[nodiscard]]
		MultiPolygon rotated(double angle)&&;

		////////////////////////////////////////////////////////////////
		//
		//	rotatedAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した座標を中心に回転した多角形の配列を返します。
		/// @param pos 回転の中心座標
		/// @param angle 回転角度（ラジアン）
		/// @return 回転した多角形の配列
		[[nodiscard]]
		MultiPolygon rotatedAt(Vec2 pos, double angle) const&;

		/// @brief 指定した座標を中心に回転した多角形の配列を返します。
		/// @param pos 回転の中心座標
		/// @param angle 回転角度（ラジアン）
		/// @return 回転した多角形の配列
		[[nodiscard]]
		MultiPolygon rotatedAt(Vec2 pos, double angle)&&;

		////////////////////////////////////////////////////////////////
		//
		//	rotate
		//
		////////////////////////////////////////////////////////////////

		/// @brief 原点 (0, 0) を中心に多角形の配列を回転します。
		/// @param angle 回転角度（ラジアン）
		/// @return *this
		MultiPolygon& rotate(double angle) &;

		/// @brief 操作後のオブジェクトをムーブして返します。
		MultiPolygon rotate(double angle) &&;

		////////////////////////////////////////////////////////////////
		//
		//	rotateAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した座標を中心に多角形の配列を回転します。
		/// @param pos 回転の中心座標
		/// @param angle 回転角度（ラジアン）
		/// @return *this
		MultiPolygon& rotateAt(Vec2 pos, double angle) &;

		/// @brief 操作後のオブジェクトをムーブして返します。
		MultiPolygon rotateAt(Vec2 pos, double angle) &&;

		////////////////////////////////////////////////////////////////
		//
		//	transformed
		//
		////////////////////////////////////////////////////////////////

		/// @brief 回転と平行移動を適用した多角形の配列を返します。
		/// @param s 回転角度の sin
		/// @param c 回転角度の cos
		/// @param pos 平行移動量
		/// @return 変換後の多角形の配列
		[[nodiscard]]
		MultiPolygon transformed(double s, double c, const Vec2& pos) const&;

		/// @brief 回転と平行移動を適用した多角形の配列を返します。
		/// @param s 回転角度の sin
		/// @param c 回転角度の cos
		/// @param pos 平行移動量
		/// @return 変換後の多角形の配列
		[[nodiscard]]
		MultiPolygon transformed(double s, double c, const Vec2& pos)&&;

		////////////////////////////////////////////////////////////////
		//
		//	transform
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形の配列に回転と平行移動を適用します。
		/// @param s 回転角度の sin
		/// @param c 回転角度の cos
		/// @param pos 平行移動量
		/// @return *this
		MultiPolygon& transform(double s, double c, const Vec2& pos) &;

		/// @brief 操作後のオブジェクトをムーブして返します。
		MultiPolygon transform(double s, double c, const Vec2& pos) &&;

		////////////////////////////////////////////////////////////////
		//
		//	scaledFromOrigin
		//
		////////////////////////////////////////////////////////////////

		/// @brief 原点 (0, 0) を中心に拡大・縮小した多角形を返します。
		/// @param s 拡大率
		/// @return 拡大・縮小した多角形
		[[nodiscard]]
		MultiPolygon scaledFromOrigin(double s) const&;

		/// @brief 原点 (0, 0) を中心に拡大・縮小した多角形を返します。
		/// @param s 拡大率
		/// @return 拡大・縮小した多角形
		[[nodiscard]]
		MultiPolygon scaledFromOrigin(double s)&&;

		/// @brief 原点 (0, 0) を中心に拡大・縮小した多角形を返します。
		/// @param sx X 方向の拡大率
		/// @param sy Y 方向の拡大率
		/// @return 拡大・縮小した多角形
		[[nodiscard]]
		MultiPolygon scaledFromOrigin(double sx, double sy) const&;

		/// @brief 原点 (0, 0) を中心に拡大・縮小した多角形を返します。
		/// @param sx X 方向の拡大率
		/// @param sy Y 方向の拡大率
		/// @return 拡大・縮小した多角形
		[[nodiscard]]
		MultiPolygon scaledFromOrigin(double sx, double sy)&&;

		/// @brief 原点 (0, 0) を中心に拡大・縮小した多角形を返します。
		/// @param s 拡大率
		/// @return 拡大・縮小した多角形
		[[nodiscard]]
		MultiPolygon scaledFromOrigin(Vec2 s) const&;

		/// @brief 原点 (0, 0) を中心に拡大・縮小した多角形を返します。
		/// @param s 拡大率
		/// @return 拡大・縮小した多角形
		[[nodiscard]]
		MultiPolygon scaledFromOrigin(Vec2 s)&&;

		////////////////////////////////////////////////////////////////
		//
		//	scaleFromOrigin
		//
		////////////////////////////////////////////////////////////////

		/// @brief 原点 (0, 0) を中心に拡大・縮小します。
		/// @param s 拡大率
		/// @return *this
		MultiPolygon& scaleFromOrigin(double s) &;

		/// @brief 操作後のオブジェクトをムーブして返します。
		MultiPolygon scaleFromOrigin(double s) &&;

		/// @brief 原点 (0, 0) を中心に拡大・縮小します。
		/// @param sx X 方向の拡大率
		/// @param sy Y 方向の拡大率
		/// @return *this
		MultiPolygon& scaleFromOrigin(double sx, double sy) &;

		/// @brief 操作後のオブジェクトをムーブして返します。
		MultiPolygon scaleFromOrigin(double sx, double sy) &&;

		/// @brief 原点 (0, 0) を中心に拡大・縮小します。
		/// @param s 拡大率
		/// @return *this
		MultiPolygon& scaleFromOrigin(Vec2 s) &;

		/// @brief 操作後のオブジェクトをムーブして返します。
		MultiPolygon scaleFromOrigin(Vec2 s) &&;

		////////////////////////////////////////////////////////////////
		//
		//	scaledFrom
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した位置を中心に拡大・縮小した多角形を返します。
		/// @param pos 拡大・縮小の中心位置
		/// @param s 拡大率
		/// @return 拡大・縮小した多角形
		[[nodiscard]]
		MultiPolygon scaledFrom(Vec2 pos, double s) const&;

		/// @brief 指定した位置を中心に拡大・縮小した多角形を返します。
		/// @param pos 拡大・縮小の中心位置
		/// @param s 拡大率
		/// @return 拡大・縮小した多角形
		[[nodiscard]]
		MultiPolygon scaledFrom(Vec2 pos, double s)&&;

		/// @brief 指定した位置を中心に拡大・縮小した多角形を返します。
		/// @param pos 拡大・縮小の中心位置
		/// @param sx X 方向の拡大率
		/// @param sy Y 方向の拡大率
		/// @return 拡大・縮小した多角形
		[[nodiscard]]
		MultiPolygon scaledFrom(Vec2 pos, double sx, double sy) const&;

		/// @brief 指定した位置を中心に拡大・縮小した多角形を返します。
		/// @param pos 拡大・縮小の中心位置
		/// @param sx X 方向の拡大率
		/// @param sy Y 方向の拡大率
		/// @return 拡大・縮小した多角形
		[[nodiscard]]
		MultiPolygon scaledFrom(Vec2 pos, double sx, double sy)&&;

		/// @brief 指定した位置を中心に拡大・縮小した多角形を返します。
		/// @param pos 拡大・縮小の中心位置
		/// @param s 拡大率
		/// @return 拡大・縮小した多角形
		[[nodiscard]]
		MultiPolygon scaledFrom(Vec2 pos, Vec2 s) const&;

		/// @brief 指定した位置を中心に拡大・縮小した多角形を返します。
		/// @param pos 拡大・縮小の中心位置
		/// @param s 拡大率
		/// @return 拡大・縮小した多角形
		[[nodiscard]]
		MultiPolygon scaledFrom(Vec2 pos, Vec2 s)&&;

		////////////////////////////////////////////////////////////////
		//
		//	scaleFrom
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した位置を中心に拡大・縮小します。
		/// @param pos 拡大・縮小の中心位置
		/// @param s 拡大率
		/// @return *this
		MultiPolygon& scaleFrom(Vec2 pos, double s) &;

		/// @brief 操作後のオブジェクトをムーブして返します。
		MultiPolygon scaleFrom(Vec2 pos, double s) &&;

		/// @brief 指定した位置を中心に拡大・縮小します。
		/// @param pos 拡大・縮小の中心位置
		/// @param sx X 方向の拡大率
		/// @param sy Y 方向の拡大率
		/// @return *this
		MultiPolygon& scaleFrom(Vec2 pos, double sx, double sy) &;

		/// @brief 操作後のオブジェクトをムーブして返します。
		MultiPolygon scaleFrom(Vec2 pos, double sx, double sy) &&;

		/// @brief 指定した位置を中心に拡大・縮小します。
		/// @param pos 拡大・縮小の中心位置
		/// @param s 拡大率
		/// @return *this
		MultiPolygon& scaleFrom(Vec2 pos, Vec2 s) &;

		/// @brief 操作後のオブジェクトをムーブして返します。
		MultiPolygon scaleFrom(Vec2 pos, Vec2 s) &&;

		////////////////////////////////////////////////////////////////
		//
		//	boundingRect
		//
		////////////////////////////////////////////////////////////////

		/// @brief すべての多角形を含む最小の長方形を返します。
		/// @return すべての多角形を含む最小の長方形。空の多角形しかない場合は空の RectF
		[[nodiscard]]
		RectF boundingRect() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	area
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形の配列面積を返します。
		/// @return 多角形の配列の面積
		[[nodiscard]]
		double area() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	perimeter
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形の配列の、穴を含めた輪郭の長さを返します。
		/// @return 多角形の配列の、穴を含めた輪郭の長さ
		[[nodiscard]]
		double perimeter() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	centroid
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形の配列の重心の座標を返します。
		/// @return 多角形の配列の重心の座標、面積を持たない場合は none
		[[nodiscard]]
		Optional<Vec2> centroid() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	simplified
		//
		////////////////////////////////////////////////////////////////

		/// @brief 各多角形を単純化した、新しい多角形の配列を返します。
		/// @param maxDistance 単純化の許容誤差
		/// @return 各多角形を単純化した、新しい多角形の配列
		/// @remark 空の要素は空のまま保持されます。
		[[nodiscard]]
		MultiPolygon simplified(double maxDistance = 2.0) const;

		////////////////////////////////////////////////////////////////
		//
		//	intersects
		//
		////////////////////////////////////////////////////////////////

		/// @brief 別の図形と交差しているかを返します。
		/// @tparam Shape2DType 別の図形の型
		/// @param other 別の図形
		/// @return 別の図形と交差している場合 true, それ以外の場合は false
		/// @see @ref geometry2d_queries
		template <class Shape2DType>
		[[nodiscard]]
		constexpr bool intersects(const Shape2DType& other) const;

		////////////////////////////////////////////////////////////////
		//
		//	overlaps
		//
		////////////////////////////////////////////////////////////////

		/// @brief 別の図形と交差する領域が面積を持つかを返します。
		/// @tparam Shape2DType `Geometry2D::Overlaps(*this, other)` が呼び出せる型
		/// @param other 別の図形
		/// @return 別の図形と交差する領域が面積を持つ場合 true, それ以外の場合は false
		/// @see @ref geometry2d_queries
		template <class Shape2DType>
			requires detail::SupportsOverlaps<MultiPolygon, Shape2DType>
		[[nodiscard]]
		constexpr bool overlaps(const Shape2DType& other) const;

		////////////////////////////////////////////////////////////////
		//
		//	contains
		//
		////////////////////////////////////////////////////////////////

		/// @brief 一つの要素が別の図形全体を含んでいるかを返します。
		/// @tparam Shape2DType `Geometry2D::Contains(*this, other)` が呼び出せる型
		/// @param other 別の図形
		/// @return いずれか一つの要素が other 全体を含む場合 true, それ以外の場合は false
		/// @see @ref geometry2d_queries
		template <class Shape2DType>
			requires detail::SupportsContains<MultiPolygon, Shape2DType>
		[[nodiscard]]
		constexpr bool contains(const Shape2DType& other) const;

		////////////////////////////////////////////////////////////////
		//
		//	intersectsAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 別の図形との孤立した交点を返します。
		/// @tparam Shape2DType 別の図形の型
		/// @param other 別の図形
		/// @return 交点の配列、または none。空配列を含む返り値の意味は @ref geometry2d_intersection_points を参照。
		template <class Shape2DType>
		[[nodiscard]]
		Optional<Array<Vec2>> intersectsAt(const Shape2DType& other) const;

		////////////////////////////////////////////////////////////////
		//
		//	leftClicked, leftPressed, leftReleased
		//
		////////////////////////////////////////////////////////////////

		/// @brief いずれかの多角形が現在のフレームで左クリックされ始めたかを返します。
		/// @return いずれかの多角形が現在のフレームで左クリックされ始めた場合 true, それ以外の場合は false
		[[nodiscard]]
		bool leftClicked() const noexcept;

		/// @brief いずれかの多角形が左クリックされているかを返します。
		/// @return いずれかの多角形が左クリックされている場合 true, それ以外の場合は false
		[[nodiscard]]
		bool leftPressed() const noexcept;

		/// @brief 現在のフレームでいずれかの多角形への左クリックが離されたかを返します。
		/// @return 現在のフレームでいずれかの多角形への左クリックが離された場合 true, それ以外の場合は false
		[[nodiscard]]
		bool leftReleased() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	rightClicked, rightPressed, rightReleased
		//
		////////////////////////////////////////////////////////////////

		/// @brief いずれかの多角形が現在のフレームで右クリックされ始めたかを返します。
		/// @return いずれかの多角形が現在のフレームで右クリックされ始めた場合 true, それ以外の場合は false
		[[nodiscard]]
		bool rightClicked() const noexcept;

		/// @brief いずれかの多角形が右クリックされているかを返します。
		/// @return いずれかの多角形が右クリックされている場合 true, それ以外の場合は false
		[[nodiscard]]
		bool rightPressed() const noexcept;

		/// @brief 現在のフレームでいずれかの多角形への右クリックが離されたかを返します。
		/// @return 現在のフレームでいずれかの多角形への右クリックが離された場合 true, それ以外の場合は false
		[[nodiscard]]
		bool rightReleased() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	mouseOver
		//
		////////////////////////////////////////////////////////////////

		/// @brief いずれかの多角形上にマウスカーソルがあるかを返します。
		/// @return いずれかの多角形上にマウスカーソルがある場合 true, それ以外の場合は false
		[[nodiscard]]
		bool mouseOver() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	paint
		//
		////////////////////////////////////////////////////////////////

		/// @brief すべての多角形を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const MultiPolygon& paint(ImagePaintTarget dst, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief すべての多角形を移動させた位置で Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param offset 座標のオフセット
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const MultiPolygon& paint(ImagePaintTarget dst, const Vec2& offset, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwrite
		//
		////////////////////////////////////////////////////////////////

		/// @brief すべての多角形を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const MultiPolygon& overwrite(MutableImageView dst, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief すべての多角形を移動させた位置で Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param offset 座標のオフセット
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const MultiPolygon& overwrite(MutableImageView dst, const Vec2& offset, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	paintFrame
		//
		////////////////////////////////////////////////////////////////

		/// @brief すべての多角形の枠を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const MultiPolygon& paintFrame(ImagePaintTarget dst, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief すべての多角形の枠を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param thickness 枠の太さ（ピクセル）
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const MultiPolygon& paintFrame(ImagePaintTarget dst, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief すべての多角形の枠を移動させた位置で Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param offset 座標のオフセット
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const MultiPolygon& paintFrame(ImagePaintTarget dst, const Vec2& offset, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief すべての多角形の枠を移動させた位置で Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param offset 座標のオフセット
		/// @param thickness 枠の太さ（ピクセル）
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const MultiPolygon& paintFrame(ImagePaintTarget dst, const Vec2& offset, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwriteFrame
		//
		////////////////////////////////////////////////////////////////

		/// @brief すべての多角形の枠を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const MultiPolygon& overwriteFrame(MutableImageView dst, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief すべての多角形の枠を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param thickness 枠の太さ（ピクセル）
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const MultiPolygon& overwriteFrame(MutableImageView dst, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief すべての多角形の枠を移動させた位置で Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param offset 座標のオフセット
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const MultiPolygon& overwriteFrame(MutableImageView dst, const Vec2& offset, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief すべての多角形の枠を移動させた位置で Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param offset 座標のオフセット
		/// @param thickness 枠の太さ（ピクセル）
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const MultiPolygon& overwriteFrame(MutableImageView dst, const Vec2& offset, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	draw
		//
		////////////////////////////////////////////////////////////////

		/// @brief すべての多角形を描画します。
		/// @param color 色
		/// @return *this
		const MultiPolygon& draw(const ColorF& color = Palette::White) const;

		/// @brief すべての多角形を移動させた位置に描画します。
		/// @param offset 座標のオフセット
		/// @param color 色
		/// @return *this
		const MultiPolygon& draw(const Vec2& offset, const ColorF& color = Palette::White) const;

		/// @brief すべての多角形を描画します。
		/// @param brush 模様またはグラデーション
		/// @return *this
		const MultiPolygon& draw(const Brush2D& brush) const;

		/// @brief すべての多角形を移動させた位置に描画します。
		/// @param offset 座標のオフセット
		/// @param brush 模様またはグラデーション
		/// @return *this
		const MultiPolygon& draw(const Vec2& offset, const Brush2D& brush) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawTransformed
		//
		////////////////////////////////////////////////////////////////

		/// @brief すべての多角形を回転 + 移動して描画します。
		/// @param angle 回転角度（ラジアン）
		/// @param pos 位置
		/// @param color 色
		/// @return *this
		const MultiPolygon& drawTransformed(double angle, const Vec2& pos, const ColorF& color = Palette::White) const;

		/// @brief すべての多角形を回転 + 移動して描画します。
		/// @param s 回転角度のサイン
		/// @param c 回転角度のコサイン
		/// @param pos 位置
		/// @param color 色
		/// @return *this
		const MultiPolygon& drawTransformed(double s, double c, const Vec2& pos, const ColorF& color = Palette::White) const;

		/// @brief すべての多角形を回転 + 移動して描画します。
		/// @param angle 回転角度（ラジアン）
		/// @param pos 位置
		/// @param brush 模様またはグラデーション
		/// @return *this
		const MultiPolygon& drawTransformed(double angle, const Vec2& pos, const Brush2D& brush) const;

		/// @brief すべての多角形を回転 + 移動して描画します。
		/// @param s 回転角度のサイン
		/// @param c 回転角度のコサイン
		/// @param pos 位置
		/// @param brush 模様またはグラデーション
		/// @return *this
		const MultiPolygon& drawTransformed(double s, double c, const Vec2& pos, const Brush2D& brush) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawFrame
		//
		////////////////////////////////////////////////////////////////

		/// @brief すべての多角形の枠を描画します。
		/// @param thickness 枠の太さ（ピクセル）
		/// @param color 色
		/// @return *this
		const MultiPolygon& drawFrame(double thickness = 1.0, const ColorF& color = Palette::White) const;

		/// @brief すべての多角形の枠を移動させた位置に描画します。
		/// @param offset 座標のオフセット
		/// @param thickness 枠の太さ（ピクセル）
		/// @param color 色
		/// @return *this
		const MultiPolygon& drawFrame(const Vec2& offset, double thickness = 1.0, const ColorF& color = Palette::White) const;

		/// @brief すべての多角形の枠を描画します。
		/// @param thickness 枠の太さ（ピクセル）
		/// @param brush 模様またはグラデーション
		/// @return *this
		const MultiPolygon& drawFrame(double thickness, const Brush2D& brush) const;

		/// @brief すべての多角形の枠を移動させた位置に描画します。
		/// @param offset 座標のオフセット
		/// @param thickness 枠の太さ（ピクセル）
		/// @param brush 模様またはグラデーション
		/// @return *this
		const MultiPolygon& drawFrame(const Vec2& offset, double thickness, const Brush2D& brush) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawWireframe
		//
		////////////////////////////////////////////////////////////////

		/// @brief すべての多角形をワイヤフレーム表示で描画します。
		/// @param thickness ワイヤフレームの太さ（ピクセル）
		/// @param color 色
		/// @return *this
		const MultiPolygon& drawWireframe(double thickness = 1.0, const ColorF& color = Palette::White) const;

		/// @brief すべての多角形を移動させた位置にワイヤフレーム表示で描画します。
		/// @param offset 座標のオフセット
		/// @param thickness ワイヤフレームの太さ（ピクセル）
		/// @param color 色
		/// @return *this
		const MultiPolygon& drawWireframe(const Vec2& offset, double thickness = 1.0, const ColorF& color = Palette::White) const;

		/// @brief すべての多角形をワイヤフレーム表示で描画します。
		/// @param thickness ワイヤフレームの太さ（ピクセル）
		/// @param brush 模様またはグラデーション
		/// @return *this
		const MultiPolygon& drawWireframe(double thickness, const Brush2D& brush) const;

		/// @brief すべての多角形を移動させた位置にワイヤフレーム表示で描画します。
		/// @param offset 座標のオフセット
		/// @param thickness ワイヤフレームの太さ（ピクセル）
		/// @param brush 模様またはグラデーション
		/// @return *this
		const MultiPolygon& drawWireframe(const Vec2& offset, double thickness, const Brush2D& brush) const;

		////////////////////////////////////////////////////////////////
		//
		//	swap
		//
		////////////////////////////////////////////////////////////////

		/// @brief 2 つの配列を入れ替えます。
		/// @param lhs 一方の配列
		/// @param rhs もう一方の配列
		friend void swap(MultiPolygon& lhs, MultiPolygon& rhs) noexcept
		{
			lhs.swap(rhs);
		}

		////////////////////////////////////////////////////////////////
		//
		//	Formatter
		//
		////////////////////////////////////////////////////////////////

		/// @brief MultiPolygon を文字列に変換します。
		/// @param formatData 文字列バッファ
		/// @param value MultiPolygon
		/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
		friend void Formatter(FormatData& formatData, const MultiPolygon& value);

	private:

		container_type m_polygons;
	};
}

////////////////////////////////////////////////////////////////
//
//	fmt
//
////////////////////////////////////////////////////////////////

template <>
struct fmt::formatter<s3d::MultiPolygon, s3d::char32>
{
	std::u32string tag;

	s3d::ParseContext::iterator parse(s3d::ParseContext& ctx);

	s3d::BufferContext::iterator format(const s3d::MultiPolygon& value, s3d::BufferContext& ctx) const;
};

# include "detail/MultiPolygon.ipp"

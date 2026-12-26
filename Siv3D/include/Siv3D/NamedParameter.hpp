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
# include <cstddef>
# include <memory>
# include <type_traits>
# include <utility>
# include "Platform.hpp"

namespace s3d
{
	template <class Tag>
	struct NamedParameterHelper;

	namespace detail
	{
		// The index distinguishes arguments of the same type, as in Arg::center(x, y).
		template <std::size_t I, class Type>
		struct NamedArgSlot
		{
			Type value;
		};

		template <class Indices, class... Args>
		struct NamedArgsStorage;

		template <std::size_t... I, class... Args>
		struct NamedArgsStorage<std::index_sequence<I...>, Args...> : NamedArgSlot<I, Args>...
		{
			constexpr NamedArgsStorage() = default;

			template <class... U>
			explicit constexpr NamedArgsStorage(std::in_place_t, U&&... args)
				: NamedArgSlot<I, Args>{ Args(std::forward<U>(args)) }... {}

			template <class Type, class Self>
			[[nodiscard]]
			constexpr Type make(this Self&& self)
			{
				return Type(std::forward<Self>(self).NamedArgSlot<I, Args>::value...);
			}
		};

		// Keep the index sequence out of template argument deduction for named parameters.
		template <class... Args>
		struct NamedArgs : NamedArgsStorage<std::index_sequence_for<Args...>, Args...>
		{
			using NamedArgsStorage<std::index_sequence_for<Args...>, Args...>::NamedArgsStorage;
		};
	}

	////////////////////////////////////////////////////////////////
	//
	//	NamedParameter
	//
	////////////////////////////////////////////////////////////////

	/// @brief タグで用途を区別する名前付き引数
	/// @tparam Tag 引数名を識別するタグ
	/// @tparam Type 保持する値の型
	/// @remark `Arg::center = pos` は値を渡し、`Arg::center(10, 20)` は受け取り側の型を構築する引数を渡します。
	/// 例えば `Arg::center_<Vec2>` で後者を受け取ると、2 つの座標から `Vec2` を構築します。
	/// @remark `FunctionRef` などの参照先の寿命は延長されません。ジェネレータを繰り返し使う場合は
	/// `auto gen = (Arg::generator = [n = 42] { return n; });` のように関数オブジェクトを保持し、呼び出しごとに `gen` を渡してください。
	template <class Tag, class Type>
	class NamedParameter
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 保持する値を値初期化します。
		[[nodiscard]]
		NamedParameter() requires std::default_initializable<Type> = default;

		/// @brief 値をコピーして名前付き引数を作成します。
		/// @param value 保持する値
		[[nodiscard]]
		constexpr NamedParameter(const Type& value) noexcept(std::is_nothrow_copy_constructible_v<Type>)
			requires std::is_copy_constructible_v<Type>;

		/// @brief 値をムーブして名前付き引数を作成します。
		/// @param value 保持する値
		[[nodiscard]]
		constexpr NamedParameter(Type&& value) noexcept(std::is_nothrow_move_constructible_v<Type>)
			requires std::is_move_constructible_v<Type>;

		/// @brief 同じタグの引数が保持する値を `const U&` から `Type` に変換します。
		/// @param other 変換元の名前付き引数
		template <class U>
			requires (not std::same_as<Type, U> && std::convertible_to<const U&, Type>)
		[[nodiscard]]
		constexpr NamedParameter(const NamedParameter<Tag, U>& other);

		/// @brief 同じタグの引数が保持する値を `U&` から `Type` に変換します。
		/// @param other 変換元の名前付き引数。例えば状態を更新するラムダを `FunctionRef` として渡せます。
		template <class U>
			requires (not std::same_as<Type, U> && std::convertible_to<U&, Type>)
		[[nodiscard]]
		constexpr NamedParameter(NamedParameter<Tag, U>& other);

		/// @brief 同じタグの引数が保持する値を右辺値として `Type` に変換します。
		/// @param other 変換元の名前付き引数。保持する値はムーブされることがあります。
		template <class U>
			requires (not std::same_as<Type, U> && std::convertible_to<U&&, Type>)
		[[nodiscard]]
		constexpr NamedParameter(NamedParameter<Tag, U>&& other);

		/// @brief 同じタグの引数に保存された各要素を `const` 参照で渡して `Type` を直接構築します。
		/// @param other 構築に使う引数列を保持した名前付き引数
		template <class... Args>
			requires (not std::same_as<Type, detail::NamedArgs<Args...>> && std::constructible_from<Type, const Args&...>)
		[[nodiscard]]
		constexpr NamedParameter(const NamedParameter<Tag, detail::NamedArgs<Args...>>& other);

		/// @brief 同じタグの引数に保存された各要素を左辺値として渡して `Type` を直接構築します。
		/// @param other 構築に使う引数列を保持した名前付き引数
		template <class... Args>
			requires (not std::same_as<Type, detail::NamedArgs<Args...>> && std::constructible_from<Type, Args&...>)
		[[nodiscard]]
		constexpr NamedParameter(NamedParameter<Tag, detail::NamedArgs<Args...>>& other);

		/// @brief 同じタグの引数に保存された各要素を右辺値として渡して `Type` を直接構築します。
		/// @param other 構築に使う引数列を保持した名前付き引数。各要素はムーブされることがあります。
		template <class... Args>
			requires (not std::same_as<Type, detail::NamedArgs<Args...>> && std::constructible_from<Type, Args&&...>)
		[[nodiscard]]
		constexpr NamedParameter(NamedParameter<Tag, detail::NamedArgs<Args...>>&& other);

		////////////////////////////////////////////////////////////////
		//
		//	operator ->, operator *, value
		//
		////////////////////////////////////////////////////////////////

		/// @brief 保持する値へのポインタを返します。
		/// @return 保持する値へのポインタ
		[[nodiscard]]
		constexpr const Type* operator ->() const& noexcept SIV3D_LIFETIMEBOUND;

		constexpr const Type* operator ->() const&& = delete;

		/// @brief 保持する値を参照します。
		/// @return 保持する値への const 参照
		[[nodiscard]]
		constexpr const Type& operator *() const& noexcept SIV3D_LIFETIMEBOUND;

		/// @brief 一時引数から値を取り出します。
		/// @return 保持していた値
		[[nodiscard]]
		constexpr Type operator *() && noexcept(std::is_nothrow_move_constructible_v<Type>)
			requires std::is_move_constructible_v<Type>;

		constexpr Type operator *() const&& = delete;

		/// @brief 保持する値を参照します。
		/// @return 保持する値への const 参照
		[[nodiscard]]
		constexpr const Type& value() const& noexcept SIV3D_LIFETIMEBOUND;

		/// @brief 一時引数から値を取り出します。
		/// @return 保持していた値
		[[nodiscard]]
		constexpr Type value() && noexcept(std::is_nothrow_move_constructible_v<Type>)
			requires std::is_move_constructible_v<Type>;

		constexpr Type value() const&& = delete;

	private:

		template <class, class>
		friend class NamedParameter;

		friend struct NamedParameterHelper<Tag>;

		template <class... Args>
		constexpr NamedParameter(std::in_place_t, Args&&... args);

		Type m_value{};
	};

	////////////////////////////////////////////////////////////////
	//
	//	NamedParameterHelper
	//
	////////////////////////////////////////////////////////////////

	/// @brief 名前付き引数を作成するためのオブジェクト
	/// @tparam Tag 引数名を識別するタグ
	template <class Tag>
	struct NamedParameterHelper
	{
		/// @brief このタグで `Type` の値を保持する名前付き引数の型
		template <class Type>
		using named_argument_type = NamedParameter<Tag, Type>;

		/// @brief `Arg::center = pos` のように指定した値を保持します。
		/// @param value 保存する値
		/// @return 値をコピーまたはムーブした名前付き引数
		/// @remark 受け取り側の型が異なる場合は、その型へ暗黙に変換できる値を渡します。
		template <class Type>
			requires std::constructible_from<std::decay_t<Type>, Type>
		[[nodiscard]]
		constexpr named_argument_type<std::decay_t<Type>> operator =(Type&& value) const;

		/// @brief `Arg::center(x, y)` のように渡した引数を保存し、受け取り側で値を直接構築できるようにします。
		/// @param args 値の構築に使う引数
		/// @return 各引数をコピーまたはムーブして保持する名前付き引数
		/// @remark `explicit` コンストラクタも使えます。例えば `Arg::top(0.5)` を `Arg::top_<ColorF>` で受け取ると、明るさ 0.5 のグレーになります。
		template <class... Args>
			requires (std::constructible_from<std::decay_t<Args>, Args> && ...)
		[[nodiscard]]
		constexpr named_argument_type<detail::NamedArgs<std::decay_t<Args>...>> operator ()(Args&&... args) const;
	};
}

# include "detail/NamedParameter.ipp"

/// @brief 名前付き引数を作るオブジェクトと、受け取る側で使う型の別名を定義します。
/// @param name 引数名。例えば名前空間内で `SIV3D_NAMED_PARAMETER(month);` と書くと、`month = 3` と `month_<int32>` が使えます。
# define SIV3D_NAMED_PARAMETER(name) \
inline constexpr auto name = s3d::NamedParameterHelper<struct name##_tag>{};\
template <class Type> using name##_ = s3d::NamedParameter<struct name##_tag, Type>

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
# include <memory>
# include <tuple>
# include <type_traits>
# include <utility>
# include "Platform.hpp"

namespace s3d
{
	template <class Tag>
	struct NamedParameterHelper;

	////////////////////////////////////////////////////////////////
	//
	//	NamedParameter
	//
	////////////////////////////////////////////////////////////////

	/// @brief タグで用途を区別する名前付き引数
	/// @tparam Tag 引数名を識別するタグ
	/// @tparam Type 保持する値の型
	/// @remark 同じタグの引数から値を変換できます。例えば `Arg::center(10, 20)` は
	/// `Arg::center_<Vec2>` に渡すときに 2 つの座標から Vec2 を構築します。
	/// @remark FunctionRef などの参照先の寿命は延長されません。ジェネレータを保存する場合は
	/// `auto gen = (Arg::generator = [n = 42] { return n; });` のように関数オブジェクトを保持してください。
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

		/// @brief 同じタグの引数から暗黙に変換できる値を受け取ります。
		/// @param other 変換元の名前付き引数
		template <class U>
			requires (not std::same_as<Type, U> && std::convertible_to<const U&, Type>)
		[[nodiscard]]
		constexpr NamedParameter(const NamedParameter<Tag, U>& other);

		template <class U>
			requires (not std::same_as<Type, U> && std::convertible_to<U&, Type>)
		[[nodiscard]]
		constexpr NamedParameter(NamedParameter<Tag, U>& other);

		template <class U>
			requires (not std::same_as<Type, U> && std::convertible_to<U&&, Type>)
		[[nodiscard]]
		constexpr NamedParameter(NamedParameter<Tag, U>&& other);

		/// @brief 同じタグの引数に保存された引数列から値を直接構築します。
		/// @param other 構築に使う引数列を保持した名前付き引数
		template <class... Args>
			requires (not std::same_as<Type, std::tuple<Args...>> && std::constructible_from<Type, const Args&...>)
		[[nodiscard]]
		constexpr NamedParameter(const NamedParameter<Tag, std::tuple<Args...>>& other);

		template <class... Args>
			requires (not std::same_as<Type, std::tuple<Args...>> && std::constructible_from<Type, Args&...>)
		[[nodiscard]]
		constexpr NamedParameter(NamedParameter<Tag, std::tuple<Args...>>& other);

		template <class... Args>
			requires (not std::same_as<Type, std::tuple<Args...>> && std::constructible_from<Type, Args&&...>)
		[[nodiscard]]
		constexpr NamedParameter(NamedParameter<Tag, std::tuple<Args...>>&& other);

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
		template <class Type>
		using named_argument_type = NamedParameter<Tag, Type>;

		/// @brief `Arg::center = pos` のように指定した値を保持します。
		/// @param value 保存する値
		/// @return 値をコピーまたはムーブした名前付き引数
		template <class Type>
			requires std::constructible_from<std::decay_t<Type>, Type>
		[[nodiscard]]
		constexpr named_argument_type<std::decay_t<Type>> operator =(Type&& value) const;

		/// @brief `Arg::center(x, y)` のように渡した引数を保存し、受け取り側で値を直接構築できるようにします。
		/// @param args 値の構築に使う引数
		/// @return 引数を 1 つの場合もタプルで保持する名前付き引数
		template <class... Args>
			requires (std::constructible_from<std::decay_t<Args>, Args> && ...)
		[[nodiscard]]
		constexpr named_argument_type<std::tuple<std::decay_t<Args>...>> operator ()(Args&&... args) const;
	};
}

# include "detail/NamedParameter.ipp"

# define SIV3D_NAMED_PARAMETER(name) \
inline constexpr auto name = s3d::NamedParameterHelper<struct name##_tag>{};\
template <class Type> using name##_ = s3d::NamedParameter<struct name##_tag, Type>

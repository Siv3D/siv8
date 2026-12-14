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
# include <functional>
# include <type_traits>
# include <utility>

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	UniqueResource
	//
	////////////////////////////////////////////////////////////////

	/// @brief ハンドルなどのリソースを単独で所有し、破棄時に解放します。
	/// @tparam Resource リソースの型
	/// @tparam Deleter リソースを受け取り、例外を送出せずに解放する関数オブジェクトの型
	/// @remark リソースと解放関数は例外を送出せずにムーブできる型を使用してください。
	template <class Resource, class Deleter>
	class UniqueResource
	{
	public:

		UniqueResource(const UniqueResource&) = delete;

		UniqueResource& operator =(const UniqueResource&) = delete;

		/// @brief リソースを所有しない状態で作成します。
		[[nodiscard]]
		UniqueResource() = default;

		/// @brief 構築に成功するとリソースの所有権を取得します。
		/// @remark 解放関数の構築に失敗した場合、リソースは移動しません。
		/// @param resource 所有するリソース
		/// @param deleter 解放関数
		template <class R, class D>
		[[nodiscard]]
		explicit UniqueResource(R&& resource, D&& deleter)
			noexcept(std::is_nothrow_constructible_v<Resource, R> && std::is_nothrow_constructible_v<Deleter, D>);

		/// @brief 所有権と解放関数を移します。
		[[nodiscard]]
		UniqueResource(UniqueResource&& other) noexcept
			requires (std::is_nothrow_move_constructible_v<Resource> && std::is_nothrow_move_constructible_v<Deleter>);

		~UniqueResource();

		/// @brief 現在のリソースを解放してから所有権と解放関数を移します。自己代入では何もしません。
		UniqueResource& operator =(UniqueResource&& other) noexcept
			requires (std::is_nothrow_move_assignable_v<Resource> && std::is_nothrow_move_assignable_v<Deleter>);

		/// @brief リソースを所有している場合に解放します。
		void reset() noexcept;

		/// @brief 現在のリソースを解放してから新しいリソースを所有します。
		/// @param other 現在の解放関数で解放できる別のリソース
		void reset(Resource&& other) noexcept
			requires (std::is_nothrow_move_assignable_v<Resource>);

		/// @brief リソースを解放せずに所有権を放棄します。
		void release() noexcept;

		/// @brief 保持している値への参照を返します。所有権の有無は判定できません。
		[[nodiscard]]
		const Resource& get() const noexcept;

		/// @brief 解放関数への参照を返します。
		[[nodiscard]]
		const Deleter& get_deleter() const noexcept;

		/// @brief ポインタが指すオブジェクトへの参照を返します。
		[[nodiscard]]
		std::add_lvalue_reference_t<std::remove_pointer_t<Resource>> operator *() const noexcept
			requires (std::is_pointer_v<Resource> && (not std::is_void_v<std::remove_pointer_t<Resource>>));

		/// @brief 保持しているポインタまたはポインタのように扱えるリソースを返します。
		[[nodiscard]]
		Resource operator ->() const noexcept(std::is_nothrow_copy_constructible_v<Resource>)
			requires (std::is_pointer_v<Resource> || (std::is_copy_constructible_v<Resource> && requires(const Resource& r) { r.operator ->(); }));

	private:

		// 解放関数のコピーが失敗しても、呼び出し側にリソースを残す。
		[[no_unique_address]] Deleter m_deleter{};

		Resource m_resource{};

		bool m_active = false;
	};

	template <class Resource, class Deleter>
	UniqueResource(Resource, Deleter) -> UniqueResource<Resource, Deleter>;

	/// @brief リソースを所有する UniqueResource を作成します。
	/// @param r 所有するリソース
	/// @param d 解放関数
	template <class Resource, class Deleter>
	[[nodiscard]]
	UniqueResource<std::decay_t<Resource>, std::decay_t<Deleter>> MakeUniqueResource(Resource&& r, Deleter&& d)
		noexcept(std::is_nothrow_constructible_v<std::decay_t<Resource>, Resource> && std::is_nothrow_constructible_v<std::decay_t<Deleter>, Deleter>);

	/// @brief 有効なリソースだけを所有する UniqueResource を作成します。
	/// @param r リソース
	/// @param invalid この値と等しいリソースには解放関数を呼びません。
	/// @param d 解放関数
	template <class Resource, class Deleter, class Invalid = std::decay_t<Resource>>
	[[nodiscard]]
	UniqueResource<std::decay_t<Resource>, std::decay_t<Deleter>> MakeUniqueResourceChecked(Resource&& r, const Invalid& invalid, Deleter&& d)
		noexcept(noexcept(MakeUniqueResource(std::forward<Resource>(r), std::forward<Deleter>(d))) && noexcept(static_cast<bool>(std::as_const(r) == invalid)));
}

# include "detail/UniqueResource.ipp"

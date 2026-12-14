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

namespace s3d
{		
	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	template <class Resource, class Deleter>
	template <class R, class D>
	inline UniqueResource<Resource, Deleter>::UniqueResource(R&& resource, D&& deleter)
		noexcept(std::is_nothrow_constructible_v<Resource, R> && std::is_nothrow_constructible_v<Deleter, D>)
		: m_deleter(std::forward<D>(deleter))
		, m_resource(std::forward<R>(resource))
		, m_active{ true } {}

	template <class Resource, class Deleter>
	inline UniqueResource<Resource, Deleter>::UniqueResource(UniqueResource&& other) noexcept
		requires (std::is_nothrow_move_constructible_v<Resource> && std::is_nothrow_move_constructible_v<Deleter>)
		: m_deleter(std::move(other.m_deleter))
		, m_resource(std::move(other.m_resource))
		, m_active{ std::exchange(other.m_active, false) }
	{
		if constexpr (std::is_scalar_v<Resource>)
		{
			other.m_resource = {};
		}
	}
		
	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	template <class Resource, class Deleter>
	inline UniqueResource<Resource, Deleter>::~UniqueResource()
	{
		reset();
	}
		
	////////////////////////////////////////////////////////////////
	//
	//	operator =
	//
	////////////////////////////////////////////////////////////////

	template <class Resource, class Deleter>
	inline UniqueResource<Resource, Deleter>& UniqueResource<Resource, Deleter>::operator =(UniqueResource&& other) noexcept
		requires (std::is_nothrow_move_assignable_v<Resource> && std::is_nothrow_move_assignable_v<Deleter>)
	{
		if (this != &other)
		{
			reset();
			m_resource = std::move(other.m_resource);
			m_deleter = std::move(other.m_deleter);
			m_active = std::exchange(other.m_active, false);

			if constexpr (std::is_scalar_v<Resource>)
			{
				other.m_resource = {};
			}
		}

		return *this;
	}
		
	////////////////////////////////////////////////////////////////
	//
	//	reset
	//
	////////////////////////////////////////////////////////////////

	template <class Resource, class Deleter>
	inline void UniqueResource<Resource, Deleter>::reset() noexcept
	{
		if (std::exchange(m_active, false))
		{
			std::invoke(m_deleter, get());
		}
	}

	template <class Resource, class Deleter>
	inline void UniqueResource<Resource, Deleter>::reset(Resource&& other) noexcept
		requires (std::is_nothrow_move_assignable_v<Resource>)
	{
		reset();
		m_resource = std::move(other);
		m_active = true;
	}
		
	////////////////////////////////////////////////////////////////
	//
	//	release
	//
	////////////////////////////////////////////////////////////////

	template <class Resource, class Deleter>
	inline void UniqueResource<Resource, Deleter>::release() noexcept
	{
		m_active = false;
	}
		
	////////////////////////////////////////////////////////////////
	//
	//	get
	//
	////////////////////////////////////////////////////////////////

	template <class Resource, class Deleter>
	inline const Resource& UniqueResource<Resource, Deleter>::get() const noexcept
	{
		return m_resource;
	}
		
	////////////////////////////////////////////////////////////////
	//
	//	get_deleter
	//
	////////////////////////////////////////////////////////////////

	template <class Resource, class Deleter>
	inline const Deleter& UniqueResource<Resource, Deleter>::get_deleter() const noexcept
	{
		return m_deleter;
	}
		
	////////////////////////////////////////////////////////////////
	//
	//	operator *
	//
	////////////////////////////////////////////////////////////////

	template <class Resource, class Deleter>
	inline std::add_lvalue_reference_t<std::remove_pointer_t<Resource>> UniqueResource<Resource, Deleter>::operator *() const noexcept
		requires (std::is_pointer_v<Resource> && (not std::is_void_v<std::remove_pointer_t<Resource>>))
	{
		return *m_resource;
	}
		
	////////////////////////////////////////////////////////////////
	//
	//	operator ->
	//
	////////////////////////////////////////////////////////////////

	template <class Resource, class Deleter>
	inline Resource UniqueResource<Resource, Deleter>::operator ->() const noexcept(std::is_nothrow_copy_constructible_v<Resource>)
		requires (std::is_pointer_v<Resource> || (std::is_copy_constructible_v<Resource> && requires(const Resource& r) { r.operator ->(); }))
	{
		return m_resource;
	}
		
	////////////////////////////////////////////////////////////////
	//
	//	MakeUniqueResource
	//
	////////////////////////////////////////////////////////////////

	template <class Resource, class Deleter>
	inline UniqueResource<std::decay_t<Resource>, std::decay_t<Deleter>> MakeUniqueResource(Resource&& r, Deleter&& d)
		noexcept(std::is_nothrow_constructible_v<std::decay_t<Resource>, Resource> && std::is_nothrow_constructible_v<std::decay_t<Deleter>, Deleter>)
	{
		return UniqueResource<std::decay_t<Resource>, std::decay_t<Deleter>>{ std::forward<Resource>(r), std::forward<Deleter>(d) };
	}
		
	////////////////////////////////////////////////////////////////
	//
	//	MakeUniqueResourceChecked
	//
	////////////////////////////////////////////////////////////////

	template <class Resource, class Deleter, class Invalid>
	inline UniqueResource<std::decay_t<Resource>, std::decay_t<Deleter>> MakeUniqueResourceChecked(Resource&& r, const Invalid& invalid, Deleter&& d)
		noexcept(noexcept(MakeUniqueResource(std::forward<Resource>(r), std::forward<Deleter>(d))) && noexcept(static_cast<bool>(std::as_const(r) == invalid)))
	{
		const bool isInvalid = static_cast<bool>(std::as_const(r) == invalid);
		auto ur = MakeUniqueResource(std::forward<Resource>(r), std::forward<Deleter>(d));

		if (isInvalid)
		{
			ur.release();
		}

		return ur;
	}
}

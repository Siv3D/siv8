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

namespace s3d
{
	namespace detail
	{
		template <class Context, class F>
		inline std::function<bool(const Context&)> MakeP2Callback(F&& f)
		{
			if constexpr (std::is_pointer_v<std::decay_t<F>>)
			{
				return f;
			}
			else
			{
				// Always call the const overload, even if the callable also has a mutable overload.
				return [callback = std::forward<F>(f)](const Context& context) noexcept -> bool
				{
					return std::invoke(callback, context);
				};
			}
		}
	}

	inline P2World::P2World(const std::same_as<Hertz> auto frequency)
		: P2World{ P2WorldSettings{ .frequency = frequency } } {}

	// Defaulting Gravity accepts { x, y } while P2World{ {} } prefers the non-template settings constructor.
	template <std::same_as<Vec2> Gravity>
	inline P2World::P2World(const Gravity gravity)
		: P2World{ P2WorldSettings{ .gravity = gravity } } {}

	inline P2World::P2World(const Concept::Arithmetic auto gravityY)
		: P2World{ Vec2{ 0, gravityY } } {}

	inline void P2World::setGravity(const Concept::Arithmetic auto gravityY)
	{
		setGravity({ 0, gravityY });
	}

	template <class F> requires detail::P2Callback<F, P2ContactContext>
	inline void P2World::setContactRule(F&& rule)
	{
		registerContactRule(detail::MakeP2Callback<P2ContactContext>(std::forward<F>(rule)));
	}

	template <class F> requires detail::P2Callback<F, P2FilterContext>
	inline void P2World::setCustomFilter(F&& filter)
	{
		registerCustomFilter(detail::MakeP2Callback<P2FilterContext>(std::forward<F>(filter)));
	}
}

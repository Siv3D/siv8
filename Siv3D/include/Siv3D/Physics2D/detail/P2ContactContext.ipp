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

namespace s3d::detail
{
	template <P2EventTarget Target>
	[[nodiscard]]
	constexpr auto P2TargetID(const Target& target) noexcept
	{
		if constexpr (std::same_as<Target, P2BodyID> || std::same_as<Target, P2ShapeID>)
		{
			return target;
		}
		else
		{
			return target.id();
		}
	}

	[[nodiscard]]
	constexpr bool P2Matches(const P2ShapeInfo& side, const P2BodyID id) noexcept
	{
		return (side.body == id);
	}

	[[nodiscard]]
	constexpr bool P2Matches(const P2ShapeInfo& side, const P2ShapeID id) noexcept
	{
		return (side.shape == id);
	}
}

namespace s3d
{
	constexpr P2BodyIDPair P2BodyIDPair::Ordered(const P2BodyID first, const P2BodyID second) noexcept
	{
		return (second.localID() < first.localID()) ? P2BodyIDPair{ second, first } : P2BodyIDPair{ first, second };
	}

	constexpr bool P2FilterContext::hasTag(const uint64 tag) const noexcept
	{
		return ((a.tag == tag) || (b.tag == tag));
	}

	constexpr bool P2FilterContext::isTagPair(const uint64 first, const uint64 second) const noexcept
	{
		return (((a.tag == first) && (b.tag == second))
			|| ((a.tag == second) && (b.tag == first)));
	}

	constexpr P2BodyIDPair P2FilterContext::bodyPair() const noexcept
	{
		return P2BodyIDPair::Ordered(a.body, b.body);
	}

	template <detail::P2EventTarget First, detail::P2EventTarget Second>
	constexpr bool P2FilterContext::isPair(const First& first, const Second& second) const noexcept
	{
		const auto x = detail::P2TargetID(first);
		const auto y = detail::P2TargetID(second);
		return ((detail::P2Matches(a, x) && detail::P2Matches(b, y))
			|| (detail::P2Matches(b, x) && detail::P2Matches(a, y)));
	}

	template <detail::P2EventTarget Target>
	constexpr Optional<P2ShapeInfo> P2FilterContext::other(const Target& target) const noexcept
	{
		const auto id = detail::P2TargetID(target);
		if (detail::P2Matches(a, id))
		{
			return b;
		}
		if (detail::P2Matches(b, id))
		{
			return a;
		}
		return none;
	}

	template <detail::P2EventTarget Target>
	constexpr P2BodyID P2FilterContext::otherBody(const Target& target) const noexcept
	{
		const auto id = detail::P2TargetID(target);
		if (detail::P2Matches(a, id))
		{
			return b.body;
		}
		return detail::P2Matches(b, id) ? a.body : P2BodyID{};
	}

	template <detail::P2EventTarget Target>
	constexpr Vec2 P2ContactPair::normalFrom(const Target& target) const noexcept
	{
		const auto id = detail::P2TargetID(target);
		if (detail::P2Matches(a, id))
		{
			return normal;
		}
		return detail::P2Matches(b, id) ? -normal : Vec2{ 0, 0 };
	}
}

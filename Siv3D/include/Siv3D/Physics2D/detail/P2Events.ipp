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

# include "P2EventIterator.hpp"

namespace s3d
{
	template <detail::P2EventTarget Target>
	auto P2StepEvents::contactBegins(const Target& target) const noexcept
	{
		return detail::P2FilterEvents(contactBegins(), target);
	}

	template <detail::P2EventTarget First, detail::P2EventTarget Second>
	auto P2StepEvents::contactBegins(const First& first, const Second& second) const noexcept
	{
		return detail::P2FilterEvents(contactBegins(), first, second);
	}

	template <detail::P2EventTarget Target>
	auto P2StepEvents::contactEnds(const Target& target) const noexcept
	{
		return detail::P2FilterEvents(contactEnds(), target);
	}

	template <detail::P2EventTarget First, detail::P2EventTarget Second>
	auto P2StepEvents::contactEnds(const First& first, const Second& second) const noexcept
	{
		return detail::P2FilterEvents(contactEnds(), first, second);
	}

	template <detail::P2EventTarget Target>
	auto P2StepEvents::hits(const Target& target) const noexcept
	{
		return detail::P2FilterEvents(hits(), target);
	}

	template <detail::P2EventTarget First, detail::P2EventTarget Second>
	auto P2StepEvents::hits(const First& first, const Second& second) const noexcept
	{
		return detail::P2FilterEvents(hits(), first, second);
	}

	template <detail::P2EventTarget Target>
	auto P2StepEvents::sensorBegins(const Target& sensor) const noexcept
	{
		return detail::P2FilterEvents(sensorBegins(), sensor);
	}

	template <detail::P2EventTarget First, detail::P2EventTarget Second>
	auto P2StepEvents::sensorBegins(const First& sensor, const Second& visitor) const noexcept
	{
		return detail::P2FilterEvents(sensorBegins(), sensor, visitor);
	}

	template <detail::P2EventTarget Target>
	auto P2StepEvents::sensorEnds(const Target& sensor) const noexcept
	{
		return detail::P2FilterEvents(sensorEnds(), sensor);
	}

	template <detail::P2EventTarget First, detail::P2EventTarget Second>
	auto P2StepEvents::sensorEnds(const First& sensor, const Second& visitor) const noexcept
	{
		return detail::P2FilterEvents(sensorEnds(), sensor, visitor);
	}
}

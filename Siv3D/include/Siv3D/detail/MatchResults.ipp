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

	inline MatchResults::MatchResults(container&& matches) noexcept
		: m_matches{ std::move(matches) } {}

	////////////////////////////////////////////////////////////////
	//
	//	size
	//
	////////////////////////////////////////////////////////////////

	inline MatchResults::size_type MatchResults::size() const noexcept
	{
		return m_matches.size();
	}

	////////////////////////////////////////////////////////////////
	//
	//	empty
	//
	////////////////////////////////////////////////////////////////

	inline bool MatchResults::empty() const noexcept
	{
		return m_matches.empty();
	}

	////////////////////////////////////////////////////////////////
	//
	//	isEmpty
	//
	////////////////////////////////////////////////////////////////

	inline bool MatchResults::isEmpty() const noexcept
	{
		return m_matches.empty();
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator bool
	//
	////////////////////////////////////////////////////////////////

	inline MatchResults::operator bool() const noexcept
	{
		return (not m_matches.empty());
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator []
	//
	////////////////////////////////////////////////////////////////

	inline MatchResults::const_reference MatchResults::operator [](const size_type index) const& noexcept SIV3D_LIFETIMEBOUND
	{
		return m_matches[index];
	}

	inline MatchResults::value_type MatchResults::operator [](const size_type index) const&& noexcept
	{
		return m_matches[index];
	}

	////////////////////////////////////////////////////////////////
	//
	//	begin, end
	//
	////////////////////////////////////////////////////////////////

	inline MatchResults::const_iterator MatchResults::begin() const& noexcept SIV3D_LIFETIMEBOUND
	{
		return m_matches.begin();
	}

	inline MatchResults::const_iterator MatchResults::end() const& noexcept SIV3D_LIFETIMEBOUND
	{
		return m_matches.end();
	}

	////////////////////////////////////////////////////////////////
	//
	//	cbegin, cend
	//
	////////////////////////////////////////////////////////////////

	inline MatchResults::const_iterator MatchResults::cbegin() const& noexcept SIV3D_LIFETIMEBOUND
	{
		return m_matches.cbegin();
	}

	inline MatchResults::const_iterator MatchResults::cend() const& noexcept SIV3D_LIFETIMEBOUND
	{
		return m_matches.cend();
	}
}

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

# include "Siv3DTest.hpp"

namespace
{
	template <class L, class R>
	concept CanCompareFlags = requires(L lhs, R rhs)
	{
		lhs == rhs;
		lhs != rhs;
	};
}

TEST_CASE("YesNo")
{
	using Flag = YesNo<struct FlagTag>;
	using Other = YesNo<struct OtherTag>;

	static_assert(std::is_trivially_copyable_v<Flag>);
	static_assert(not std::is_default_constructible_v<Flag>);
	static_assert(std::is_nothrow_constructible_v<Flag, const bool&>);
	static_assert(not std::is_convertible_v<bool, Flag>);
	static_assert(not std::is_convertible_v<Flag, bool>);
	static_assert(not std::is_constructible_v<Flag, int32>);
	static_assert(not std::is_constructible_v<Flag, double>);
	static_assert(not std::is_constructible_v<Flag, const char*>);
	static_assert(not std::is_constructible_v<Flag, Other>);
	static_assert(not std::is_constructible_v<Flag, decltype(Other::Yes)>);
	static_assert(not CanCompareFlags<Flag, bool>);
	static_assert(not CanCompareFlags<Flag, Other>);
	static_assert(not CanCompareFlags<Flag, decltype(Other::No)>);
	static_assert(not CanCompareFlags<decltype(Flag::Yes), decltype(Other::Yes)>);

	constexpr Flag yes = Flag::Yes;
	constexpr Flag no{ false };
	static_assert(yes && (not no));
	static_assert(yes.getBool() && (not no.getBool()));
	static_assert(YesNo{ yes } == Flag{ true });
	static_assert(yes != no);
	static_assert(yes == Flag::Yes);
	static_assert(Flag::No == no);
	static_assert(Flag::Yes != Flag::No);
	static_assert(Flag::No == Flag::No);

	constexpr auto isClosed = [](CloseRing flag = CloseRing::No) { return flag.getBool(); };
	static_assert(not isClosed());
	static_assert(isClosed(CloseRing::Yes));
	static_assert(not std::is_invocable_v<decltype(isClosed), bool>);
	static_assert(not std::is_invocable_v<decltype(isClosed), decltype(CloseEnds::Yes)>);

	CloseRing ring = CloseRing::No;
	for (const bool closed : { true, false })
	{
		const auto selected = closed ? CloseRing::Yes : CloseRing::No;
		CHECK(selected.getBool() == closed);
		CHECK(static_cast<bool>(selected) == closed);
		ring = selected;
		CHECK(ring == CloseRing{ closed });
		CHECK(isClosed(ring) == closed);
	}
}

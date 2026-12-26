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
	namespace Params
	{
		SIV3D_NAMED_PARAMETER(month);
		SIV3D_NAMED_PARAMETER(day);
		SIV3D_NAMED_PARAMETER(name);
		SIV3D_NAMED_PARAMETER(data);
	}

	constexpr int32 DateCode(Params::month_<int32> month, Params::day_<int32> day)
	{
		return (month.value() * 100 + *day);
	}

	constexpr int32 DateCode(Params::day_<int32> day, Params::month_<int32> month)
	{
		return DateCode(month, day);
	}

	constexpr int32 DateCode(int32 month, int32 day)
	{
		return (month * 100 + day);
	}

	struct Item
	{
		int32 id;

		explicit constexpr Item(const int32 value) noexcept
			: id{ value } {}

		explicit constexpr Item(const Item&) = default;

		const Item* operator &() const = delete;
	};

	template <class T>
	concept HasValue = requires(T&& arg) { std::forward<T>(arg).value(); };

	template <class T>
	concept HasDereference = requires(T&& arg) { *std::forward<T>(arg); };

	template <class T>
	concept HasArrow = requires(T&& arg) { std::forward<T>(arg).operator ->(); };

	template <class T>
	concept CanStore = requires(T&& value)
	{
		Params::data = std::forward<T>(value);
		Params::data(std::forward<T>(value));
	};
}

TEST_CASE("NamedParameter")
{
	using Month = Params::month_<int32>;
	using Day = Params::day_<int32>;
	static_assert(std::is_trivially_copyable_v<Month>);
	static_assert(std::same_as<Month, decltype(Params::month = 1)>);
	static_assert(not std::same_as<decltype(Params::month(1)), Month>);
	static_assert(std::is_convertible_v<decltype(Params::month(1)), Month>);
	static_assert(std::same_as<Month, decltype(Params::month)::named_argument_type<int32>>);
	static_assert(not std::is_constructible_v<Month, Day>);
	static_assert(not std::is_convertible_v<decltype(Params::day(2)), Month>);
	static_assert(not std::is_assignable_v<Month&, Day>);
	static_assert(Month{}.value() == 0);
	static_assert(DateCode(3, 12) == 312);
	static_assert(DateCode(Params::month = 3, Params::day = 12) == 312);
	static_assert(DateCode(Params::day = 12u, Params::month = 3u) == 312);
	static_assert(DateCode(Params::month(3u), Params::day(12u)) == 312);
	static_assert(DateCode(Params::day(12), Params::month(3)) == 312);

	constexpr auto month = (Params::month = 3u);
	constexpr auto day = Params::day(12u);
	static_assert(DateCode(month, day) == 312);
	static_assert(DateCode(day, month) == 312);

	using Data = Params::data_<Item>;
	static_assert(not std::is_default_constructible_v<Data>);
	static_assert(not std::is_convertible_v<decltype(Params::data = 7), Data>);
	static_assert(std::is_convertible_v<decltype(Params::data(7)), Data>);
	constexpr Data data = Params::data(7);
	static_assert(data->id == 7);
	static_assert(data.operator ->() == std::addressof(data.value()));
	static_assert(std::addressof(*data) == std::addressof(data.value()));
	constexpr Item item{ 8 };
	constexpr auto args = Params::data(item);
	constexpr Data copied = args;
	static_assert(copied->id == 8);

	const auto length = [](const Params::name_<std::string>& name) { return name->size(); };
	CHECK(length(Params::name = "Siv3D") == 5);
	CHECK(length(Params::name("Siv3D")) == 5);
	CHECK(length(Params::name(5, 'a')) == 5);
	CHECK(length(Params::name()) == 0);
}

TEST_CASE("NamedParameter.argument forwarding")
{
	struct Digits
	{
		enum class Source { ConstLvalue, Lvalue, Rvalue };

		int32 number;
		Source source;

		explicit Digits(const int32& a, const int32& b, const int32& c)
			: number{ (a * 100 + b * 10 + c) }, source{ Source::ConstLvalue } {}

		explicit Digits(int32& a, int32& b, int32& c)
			: Digits(std::as_const(a), b, c) { source = Source::Lvalue; }

		explicit Digits(int32&& a, int32&& b, int32&& c)
			: Digits(std::as_const(a), b, c) { source = Source::Rvalue; }

		Digits(std::initializer_list<int32>) = delete;
	};

	auto args = Params::data(1, 2, 3);
	const Params::data_<Digits> read = std::as_const(args);
	const Params::data_<Digits> writable = args;
	const Params::data_<Digits> moved = std::move(args);
	CHECK(read->number == 123);
	CHECK(read->source == Digits::Source::ConstLvalue);
	CHECK(writable->number == 123);
	CHECK(writable->source == Digits::Source::Lvalue);
	CHECK(moved->number == 123);
	CHECK(moved->source == Digits::Source::Rvalue);
}

TEST_CASE("NamedParameter.ownership")
{
	struct Immovable
	{
		Immovable() = default;
		Immovable(const Immovable&) = delete;
	};

	using Fixed = Params::data_<Immovable>;
	static_assert(std::default_initializable<Fixed>);
	static_assert(HasValue<Fixed&> && HasDereference<Fixed&>);
	static_assert(not HasValue<Fixed> && not HasDereference<Fixed>);

	using Ptr = std::unique_ptr<int32>;
	using Data = Params::data_<Ptr>;
	static_assert(std::same_as<decltype(std::declval<Data&>().value()), const Ptr&>);
	static_assert(std::same_as<decltype(*std::declval<const Data&>()), const Ptr&>);
	static_assert(std::same_as<decltype(std::declval<Data>().value()), Ptr>);
	static_assert(std::same_as<decltype(*std::declval<Data>()), Ptr>);
	static_assert(not HasValue<const Data>);
	static_assert(not HasDereference<const Data>);
	static_assert(HasArrow<const Data&> && (not HasArrow<Data>) && (not HasArrow<const Data>));
	static_assert(CanStore<Ptr> && (not CanStore<Ptr&>));
	static_assert(not std::is_copy_constructible_v<Data>);
	static_assert(std::is_nothrow_move_constructible_v<Data>);
	static_assert(not std::is_constructible_v<Data, const Ptr&>);

	std::string text = "first";
	const auto saved = (Params::name = text);
	const auto args = Params::name(text);
	text = "second";
	CHECK(*saved == "first");
	const Params::name_<std::string> copied = args;
	CHECK(copied.value() == "first");

	const auto& owned = (Params::data = std::make_unique<int32>(10)).value();
	const auto& dereferenced = *(Params::data = std::make_unique<int32>(11));
	REQUIRE(owned);
	REQUIRE(dereferenced);
	CHECK(*owned == 10);
	CHECK(*dereferenced == 11);

	using Shared = Params::data_<std::shared_ptr<int32>>;
	static_assert(std::is_convertible_v<Data, Shared>);
	static_assert(not std::is_convertible_v<Data&, Shared>);
	static_assert(not std::is_convertible_v<const Data&, Shared>);
	auto original = (Params::data = std::make_unique<int32>(12));
	const auto* originalAddress = original.value().get();
	const Shared shared = std::move(original);
	REQUIRE(shared.value().get() == originalAddress);
	CHECK(**shared == 12);

	auto argument = std::make_unique<int32>(13);
	const auto* argumentAddress = argument.get();
	auto argsToMove = Params::data(std::move(argument));
	CHECK_FALSE(argument);
	static_assert(std::is_convertible_v<decltype(argsToMove), Data>);
	static_assert(not std::is_convertible_v<decltype(argsToMove)&, Data>);
	static_assert(not std::is_convertible_v<const decltype(argsToMove)&, Data>);
	const Data moved = std::move(argsToMove);
	REQUIRE(moved.value().get() == argumentAddress);
	CHECK(**moved == 13);
}

TEST_CASE("NamedParameter.generators")
{
	using Generator = Arg::generator_<FunctionRef<int32()>>;
	static_assert(not std::is_default_constructible_v<Generator>);
	auto counter = [n = 0]() mutable { return ++n; };
	auto saved = (Arg::generator = counter);
	auto args = Arg::generator(counter);
	static_assert(std::is_convertible_v<decltype(saved)&, Generator>);
	static_assert(std::is_convertible_v<decltype(args)&, Generator>);
	static_assert(not std::is_convertible_v<const decltype(saved)&, Generator>);
	static_assert(not std::is_convertible_v<const decltype(args)&, Generator>);

	CHECK(Array<int32>(2, saved) == Array<int32>{ 1, 2 });
	CHECK(Array<int32>(2, saved) == Array<int32>{ 3, 4 });
	CHECK(Array<int32>(2, args) == Array<int32>{ 1, 2 });
	CHECK(Array<int32>(2, args) == Array<int32>{ 3, 4 });
	CHECK(counter() == 1);

	const auto byReference = Arg::generator(std::ref(counter));
	CHECK(Array<int32>(2, byReference) == Array<int32>{ 2, 3 });
	CHECK(counter() == 4);

	auto makeCounter = [] { return [n = std::make_unique<int32>(0)]() mutable { return ++*n; }; };
	CHECK(Array<int32>(2, Arg::generator = makeCounter()) == Array<int32>{ 1, 2 });
	CHECK(Array<int32>(2, Arg::generator(makeCounter())) == Array<int32>{ 1, 2 });
}

TEST_CASE("NamedParameter.geometry")
{
	constexpr Rect rect{ Arg::center(20, 30), 10, 12 };
	static_assert(rect.pos == Point{ 15, 24 });
	static_assert(rect.size == Size{ 10, 12 });
	static_assert(Rect{ Arg::center = Point{ 20, 30 }, 10, 12 } == rect);
	static_assert(std::same_as<decltype(rect.stretched(Arg::top(1))), Rect>);
	static_assert(std::same_as<decltype(rect.stretched(Arg::left(1.5))), RectF>);
	CHECK(rect.stretched(Arg::top(1)) == rect.stretched(Arg::top = 1));
	CHECK(rect.stretched(Arg::right(-2)) == rect.stretched(Arg::right = -2));
	CHECK(rect.stretched(Arg::bottom(2.5)) == rect.stretched(Arg::bottom = 2.5));
	CHECK(rect.stretched(Arg::left(-1.5)) == rect.stretched(Arg::left = -1.5));

	constexpr Arg::top_<ColorF> gray = Arg::top(0.5);
	constexpr Arg::bottom_<ColorF> transparent = Arg::bottom(*gray, 0.0);
	static_assert(gray->r == 0.5 && transparent->r == 0.5 && transparent->a == 0.0);
	static_assert(not std::is_convertible_v<decltype(Arg::top = 0.5), Arg::top_<ColorF>>);

	constexpr Arg::start_<ColorF> start = Arg::start(0.2, 0.2, 0.8);
	static_assert(*start == ColorF{ 0.2, 0.2, 0.8, 1.0 });
	static_assert(requires (double t)
	{
		{ Circle{ 140, 440, 80 }.drawArc(LineCap::Round, (t * 90_deg), 240_deg, 20, 20,
			Arg::start(0.2, 0.2, 0.8), Arg::end(0.2, 1.0, 0.5)) } -> std::same_as<const Circle&>;
		{ Circle{ 140, 440, 30 }.draw(Arg::left(0.2, 1.0, 0.5), Arg::right(0.2, 0.2, 0.8)) } -> std::same_as<const Circle&>;
	});
}

TEST_CASE("NamedParameter.capacity and sample rate")
{
	static_assert(Arg::reserve_<size_t>{ Arg::reserve = 64 }.value() == 64);
	static_assert(Arg::reserve_<size_t>{ Arg::reserve(SIZE_MAX) }.value() == SIZE_MAX);
	static_assert(Arg::reserve_<size_t>{ Arg::reserve = SIZE_MAX }.value() == SIZE_MAX);
	static_assert(Wave{ Arg::sampleRate = 0 }.sampleRate() == Wave::MinSampleRate);
	static_assert(Wave{ Arg::sampleRate = 44100 }.sampleRate() == 44100);
	static_assert(Wave{ Arg::sampleRate(48000u) }.sampleRate() == 48000u);
	static_assert(Wave{ Arg::sampleRate(UINT32_MAX) }.sampleRate() == Wave::MaxSampleRate);
	static_assert(Arg::angle_<double>{ Arg::angle = -1 }.value() == -1.0);

	for (const int32 n : { 0, 5 })
	{
		const Array<int32> reserved(Arg::reserve(n));
		CHECK(reserved.empty());
		CHECK(reserved.capacity() >= static_cast<size_t>(n));
	}
}

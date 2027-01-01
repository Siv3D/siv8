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
	struct CountReleases
	{
		int32* total = nullptr;

		void operator ()(const int32 value) const noexcept
		{
			if (total)
			{
				*total += value;
			}
		}
	};

	using Handle = UniqueResource<int32, CountReleases>;

	static_assert(not std::is_copy_constructible_v<Handle>);
	static_assert(not std::is_copy_assignable_v<Handle>);
	static_assert(std::is_nothrow_move_constructible_v<Handle>);
	static_assert(std::is_nothrow_move_assignable_v<Handle>);
	static_assert(noexcept(MakeUniqueResource(1, CountReleases{})));
	static_assert(noexcept(MakeUniqueResourceChecked(1, -1, CountReleases{})));
}

TEST_CASE("UniqueResource.default_and_reset")
{
	struct CountCalls
	{
		int32 calls = 0;
		void operator ()(int32) noexcept { ++calls; }
	};

	UniqueResource<int32, CountCalls> owner;
	CHECK(owner.get() == 0);
	owner.reset();
	CHECK(owner.get_deleter().calls == 0);

	owner.reset(0);
	owner.reset(7);
	CHECK(owner.get_deleter().calls == 1);
	owner.reset();
	owner.reset();
	CHECK(owner.get_deleter().calls == 2);

	// A value-initialized function pointer must never be invoked by the empty owner.
	UniqueResource<int32, void(*)(int32)> empty{};
	CHECK(empty.get_deleter() == nullptr);
}

TEST_CASE("UniqueResource.factories_and_release")
{
	int32 total = 0;
	const CountReleases deleter{ &total };
	const int32 value = 3;

	{
		const auto resource = MakeUniqueResource(value, deleter);
		static_assert(std::is_same_v<decltype(resource), const Handle>);
		CHECK(resource.get() == value);
		CHECK(resource.get_deleter().total == &total);

		const auto invalid = MakeUniqueResourceChecked(-1, -1, deleter);
		CHECK(invalid.get() == -1);

		auto released = MakeUniqueResourceChecked(5, -1, deleter);
		released.release();
		released.release();
		CHECK(released.get() == 5);
		Handle moved{ std::move(released) };
		moved.reset();
		CHECK(total == 0);
	}

	CHECK(total == 3);
	{
		const auto valid = MakeUniqueResourceChecked(7, -1, deleter);
		CHECK(valid.get() == 7);
	}
	CHECK(total == 10);
}

TEST_CASE("UniqueResource.move_and_replace")
{
	int32 first = 0, second = 0;
	{
		UniqueResource a{ 2, CountReleases{ &first } };
		Handle b{ std::move(a) };
		CHECK(a.get() == 0);
		a.reset();
		CHECK(first == 0);
		CHECK(b.get() == 2);

		Handle c{ 3, CountReleases{ &second } };
		c = std::move(b);
		CHECK(b.get() == 0);
		b.reset();
		CHECK(second == 3);
		CHECK(first == 0);
		CHECK(c.get() == 2);

		auto& alias = c;
		c = std::move(alias);
		CHECK(first == 0);
		CHECK(c.get() == 2);
	}
	CHECK(first == 2);
	CHECK(second == 3);
}

TEST_CASE("UniqueResource.pointer_access")
{
	struct Value { int32 n; };
	Value value{ 1 };
	int32 calls = 0;
	auto close = [&calls](Value*) noexcept { ++calls; };
	{
		const auto p = MakeUniqueResourceChecked(&value, nullptr, close);
		CHECK(&*p == &value);
		p->n = 42;
		CHECK(value.n == 42);

		Value* null = nullptr;
		const auto empty = MakeUniqueResourceChecked(null, nullptr, close);
		CHECK(empty.get() == nullptr);
	}
	CHECK(calls == 1);

	auto shared = MakeUniqueResource(std::make_shared<Value>(Value{ 7 }), [](const auto&) noexcept {});
	CHECK(shared->n == 7);
}

TEST_CASE("UniqueResource.move_only_resource_and_deleter")
{
	struct Resource
	{
		explicit Resource(int32 value) noexcept : id{ value } {}
		Resource(Resource&&) noexcept = default;
		int32 id;
	};

	int32 total = 0;
	{
		auto source = MakeUniqueResource(Resource{ 5 }, [factor = std::make_unique<int32>(2), &total](const Resource& r) mutable noexcept
			{
				total += (r.id * *factor);
			});
		static_assert(not std::is_move_assignable_v<decltype(source)>);
		auto destination = std::move(source);
		CHECK(destination.get().id == 5);
	}
	CHECK(total == 10);
}

TEST_CASE("UniqueResource.deleter_copy_precedes_transfer")
{
	struct CopyError {};
	struct Deleter
	{
		bool fail = false;
		Deleter() = default;
		Deleter(Deleter&&) noexcept = default;
		Deleter(const Deleter& other)
		{
			if (other.fail)
			{
				throw CopyError{};
			}
		}
		void operator ()(const std::unique_ptr<int32>&) const noexcept {}
	};

	Deleter d;
	auto value = std::make_unique<int32>(42);
	static_assert(not noexcept(MakeUniqueResource(std::move(value), d)));
	d.fail = true;
	CHECK_THROWS_AS((void)MakeUniqueResource(std::move(value), d), CopyError);
	REQUIRE(value);
	CHECK(*value == 42);

	d.fail = false;
	auto owner = MakeUniqueResource(std::move(value), d);
	CHECK_FALSE(value);
	CHECK(*owner.get() == 42);
}

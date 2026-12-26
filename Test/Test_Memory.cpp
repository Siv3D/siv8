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
# include "ThirdParty/nanobench/nanobench.h"
# include <limits>
# include <thread>

static_assert(PointerSize == sizeof(void*));
static_assert(MinAlignment == __STDCPP_DEFAULT_NEW_ALIGNMENT__);

# if SIV3D_USE_MIMALLOC

TEST_CASE("Memory.mimalloc_new_on_fresh_thread")
{
	CHECK(::mi_version() == MI_MALLOC_VERSION);

	// A small throwing new must work before any other allocation on this thread.
	void* p = nullptr;
	std::thread worker{ [&] { p = ::operator new(32); } };
	worker.join();
	CHECK(::mi_any_heap_contains(p));
	::operator delete(p, 32);

	constexpr std::align_val_t alignment{ 64 };
	void* aligned = ::operator new(128, alignment);
	CHECK(::mi_any_heap_contains(aligned));
	CHECK(IsAligned(aligned, 64));
	::operator delete(aligned, 128, alignment);
}

# endif

TEST_CASE("Memory.allocate_resize_and_free")
{
	auto* p = static_cast<uint8*>(Malloc(8));
	REQUIRE(p);
	const ScopeExit cleanup = [&p]() { Free(p); };

	for (uint8 i = 0; i < 8; ++i)
	{
		p[i] = (i + 1);
	}

	for (const size_t size : { 32, 4 })
	{
		auto* resized = static_cast<uint8*>(Realloc(p, size));
		REQUIRE(resized);
		p = resized;
		for (size_t i = 0; i < Min(size, size_t{ 8 }); ++i)
		{
			CHECK(p[i] == (i + 1));
		}
	}

	void* fresh = Realloc(nullptr, 24);
	CHECK(fresh != nullptr);
	Free(fresh);
	Free(nullptr);

	auto* zeroes = static_cast<uint8*>(Calloc(6, 4));
	REQUIRE(zeroes);
	for (size_t i = 0; i < 24; ++i)
	{
		CHECK(zeroes[i] == 0);
	}
	Free(zeroes);
}

TEST_CASE("Memory.alignment")
{
	alignas(64) uint8 bytes[64]{};
	CHECK(GetAlignment(nullptr) == 0);
	CHECK(GetAlignment(bytes) >= 64);
	for (const size_t alignment : { 1, 2, 4, 8, 16, 32 })
	{
		CAPTURE(alignment);
		CHECK(GetAlignment(bytes + alignment) == alignment);
		CHECK(IsAligned(bytes + alignment, alignment));
		CHECK_FALSE(IsAligned(bytes + alignment, (2 * alignment)));
	}

	for (const size_t alignment : { 16, 32, 64 })
	{
		CAPTURE(alignment);
		void* p = AlignedMalloc(77, alignment);
		REQUIRE(p);
		CHECK(IsAligned(p, alignment));
		CHECK(GetAlignment(p) >= alignment);
		AlignedFree(p, alignment);
		AlignedFree(nullptr, alignment);
	}
}

TEST_CASE("Memory.aligned_object_lifetime")
{
	struct ConstructionError {};
	SIV3D_DISABLE_MSVC_WARNINGS_PUSH(4324)
	struct alignas(64) Object
	{
		int32& destroyed;
		std::unique_ptr<int32> value;

		Object(int32& count, std::unique_ptr<int32> v)
			: destroyed{ count }, value{ std::move(v) }
		{
			if (not value)
			{
				throw ConstructionError{};
			}
		}

		~Object() { ++destroyed; }
	};
	SIV3D_DISABLE_MSVC_WARNINGS_POP()

	int32 destroyed = 0;
	auto* p = AlignedNew<Object>(destroyed, std::make_unique<int32>(42));
	CHECK(IsAligned(p, alignof(Object)));
	CHECK(*p->value == 42);
	CHECK(destroyed == 0);
	AlignedDelete(p, alignof(Object));
	CHECK(destroyed == 1);
	AlignedDelete<Object>(nullptr, alignof(Object));
	CHECK_THROWS_AS((void)AlignedNew<Object>(destroyed, nullptr), ConstructionError);
	CHECK(destroyed == 1);
}

TEST_CASE("AlignedAllocator.traits_and_allocation")
{
	using Allocator = AlignedAllocator<uint32, 64>;
	using Traits = std::allocator_traits<Allocator>;
	using Rebound = Traits::rebind_alloc<uint8>;
	static_assert(std::is_same_v<Rebound, AlignedAllocator<uint8, 64>>);
	static_assert(AlignedAllocator<uint32>::alignment == alignof(uint32));
	static_assert(Traits::is_always_equal::value);
	static_assert(Traits::propagate_on_container_move_assignment::value);
	static_assert(Traits::propagate_on_container_swap::value);
	static_assert(not Traits::propagate_on_container_copy_assignment::value);
	static_assert(Allocator{} == Rebound{ Allocator{} });
	static_assert(Allocator{} != AlignedAllocator<uint32, 32>{});

	Allocator allocator;
	auto* p = allocator.allocate(3);
	CHECK(IsAligned(p, Allocator::alignment));
	allocator.deallocate(p, 3);

	constexpr size_t tooMany = ((std::numeric_limits<size_t>::max() / sizeof(uint32)) + 1);
	CHECK_THROWS_AS((void)allocator.allocate(tooMany), std::bad_array_new_length);
}

TEST_CASE("AlignedAllocator.array_growth_and_move")
{
	using Values = Array<uint32, AlignedAllocator<uint32, 64>>;
	Values values;
	for (uint32 i = 0; i < 100; ++i)
	{
		values.push_back(i);
		CHECK(IsAligned(values.data(), 64));
	}
	Values moved{ std::move(values) };
	CHECK(IsAligned(moved.data(), 64));
	REQUIRE(moved.size() == 100);
	for (uint32 i = 0; i < 100; ++i)
	{
		CHECK(moved[i] == i);
	}
}

TEST_CASE("Memory.Benchmark", "[.benchmark]")
{
	using ankerl::nanobench::Bench;
	using ankerl::nanobench::doNotOptimizeAway;
	const ScopedLogSilencer logSilencer;

	{
		Bench{}.title("Malloc").run("1024", [&]()
			{
				for (int32 i = 0; i < 1000; ++i)
				{
					uint8* p = static_cast<uint8*>(Malloc(1024));
					doNotOptimizeAway(p);
					Free(p);
				}
			});
	}

	{
		Bench{}.title("vector<Byte>").run("1024", [&]()
			{
				for (int32 i = 0; i < 1000; ++i)
				{
					std::vector<Byte> v(1024);
					doNotOptimizeAway(v);
				}
			});
	}

	{
		std::vector<std::string> v(1024);

		Bench{}.title("vector<string>").run("1024 * 64", [&]()
			{
				for (auto& s : v)
				{
					s = std::string(64, '0');
					doNotOptimizeAway(s);
				}
				
				doNotOptimizeAway(v);
			});
	}

	{
		std::vector<std::string> v(16384);

		Bench{}.title("vector<string>").run("16384 * 64", [&]()
			{
				for (auto& s : v)
				{
					s = std::string(64, '0');
					doNotOptimizeAway(s);
				}

				doNotOptimizeAway(v);
			});
	}

	{
		std::vector<std::string> v(65536);

		Bench{}.title("vector<string>").run("65536 * 40", [&]()
			{
				for (auto& s : v)
				{
					s = std::string(40, 'a');
					doNotOptimizeAway(s);
				}

				doNotOptimizeAway(v);
			});
	}

	{
		std::vector<int32*> v(1024);

		Bench{}.title("vector<int32*>").run("1024 * 1024", [&]()
			{
				for (auto& s : v)
				{
					s = new int32[1024];
					doNotOptimizeAway(s);
				}

				for (auto& s : v)
				{
					delete[] s;
				}

				doNotOptimizeAway(v);
			});
	}

	{
		std::vector<int32*> v(8192);

		Bench{}.title("vector<int32*>").run("8192 * 256", [&]()
			{
				for (auto& s : v)
				{
					s = new int32[256];
					doNotOptimizeAway(s);
				}

				for (auto& s : v)
				{
					delete[] s;
				}

				doNotOptimizeAway(v);
			});
	}
}

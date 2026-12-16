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
# include <chrono>
# include <iostream>
# include <random>

// Keep the C header's inline assertions consistent with the Box2D library.
# if SIV3D_BUILD(RELEASE) && !defined(NDEBUG)
	# define NDEBUG
	# include "../Siv3D/src/ThirdParty/box2d/include/box2d/box2d.h"
	# undef NDEBUG
# else
	# include "../Siv3D/src/ThirdParty/box2d/include/box2d/box2d.h"
# endif

TEST_CASE("Physics2DSIMD.automatic_and_forced_fallback_preserve_state_and_events")
{
	REQUIRE(b2GetLengthUnitsPerMeter() == 100.0f);
	CHECK(b2IsAVX2Available() == SupportsAVX2());

	// Independent simultaneous impacts leave a partial batch at both widths (4 and 8).
	constexpr int32 pairCount = 131;
	using Event = std::tuple<int32, uint64, uint64>;
	struct Trace
	{
		Array<uint64> stateHashes;
		Array<Event> begins, ends;
		Array<std::tuple<Event, Vec2, Vec2, float>> hits;
	};

	const auto simulate = [](const bool forceFallback)
	{
		auto def = b2DefaultWorldDef();
		def.gravity = { 0.0f, 0.0f };
		def.workerCount = 1;
		const auto world = b2CreateWorld(&def);
		REQUIRE(b2World_IsValid(world));
		const ScopeExit destroy{ [world] { b2DestroyWorld(world); } };
		if (forceFallback)
		{
			b2World_EnableSSE2Fallback(world, true);
		}

		const auto box = b2MakeBox(37.5f, 37.5f);
		auto body = b2DefaultBodyDef();
		body.type = b2_dynamicBody;
		auto shape = b2DefaultShapeDef();
		shape.density = 0.0001f;
		shape.enableContactEvents = true;
		shape.enableHitEvents = true;
		for (int32 i = 0; i < pairCount; ++i)
		{
			shape.material.restitution = (0.5f + 0.05f * static_cast<float>(i % 5));
			for (const float side : { -1.0f, 1.0f })
			{
				body.position = { 87.5f * side, 200.0f * static_cast<float>(i) };
				body.linearVelocity = { -400.0f * side, 0.0f };
				++shape.material.userMaterialId;
				b2CreatePolygonShape(b2CreateBody(world, &body), &shape, &box);
			}
		}

		Trace trace;
		for (int32 step = 0; step < 16; ++step)
		{
			b2World_Step(world, (1.0f / 60.0f), 4);
			trace.stateHashes << b2World_GetStateHash(world);
			const auto events = b2World_GetContactEvents(world);
			const auto key = [step](const auto& e)
			{
				return Event{ step, b2Shape_GetUserMaterial(e.shapeIdA), b2Shape_GetUserMaterial(e.shapeIdB) };
			};
			for (int32 i = 0; i < events.beginCount; ++i)
			{
				trace.begins << key(events.beginEvents[i]);
			}
			for (int32 i = 0; i < events.endCount; ++i)
			{
				trace.ends << key(events.endEvents[i]);
			}
			for (int32 i = 0; i < events.hitCount; ++i)
			{
				const auto& e = events.hitEvents[i];
				trace.hits.emplace_back(key(e), Vec2{ e.point.x, e.point.y }, Vec2{ e.normal.x, e.normal.y }, e.approachSpeed);
			}
		}
		return trace;
	};

	const auto automatic = simulate(false);
	REQUIRE(automatic.begins.size() == pairCount);
	REQUIRE(automatic.hits.size() == pairCount);
	REQUIRE(automatic.ends.size() == pairCount);
	const auto fallback = simulate(true);
	CHECK(fallback.stateHashes == automatic.stateHashes);
	CHECK(fallback.begins == automatic.begins);
	CHECK(fallback.hits == automatic.hits);
	CHECK(fallback.ends == automatic.ends);
}

namespace
{
	// Keep the native and wrapped measurements comparable with the published baseline.
	constexpr P2WorldSettings BenchmarkSettings{ .frequency = 60_Hz, .subSteps = 4, .enableSleep = false };
	constexpr int32 Warmup = 120;
	constexpr int32 Samples = 240;
	constexpr int32 Height = 16;

	void Layout(const int32 count, auto&& add)
	{
		add(RectF{ -100, 0, (200.0 * (count / Height) + 100), 100 }, true);
		for (int32 i = 0; i < count; ++i)
		{
			add(RectF{ (200.0 * (i / Height)), (-100.0 * (1 + i % Height)), 100, 100 }, false);
		}
	}

	template <size_t N>
	void Report(const char* name, const int32 count, const int32 workers, std::array<double, N>& times)
	{
		std::ranges::sort(times);
		std::cout << "Physics2D " << name << " bodies=" << count << " workers=" << workers
			<< " us p50=" << ((times[N / 2 - 1] + times[N / 2]) * 0.5)
			<< " p95=" << times[(N * 95 + 99) / 100 - 1] << '\n';
	}

	void Measure(const char* name, const int32 count, const int32 workers, auto&& submit, auto&& finish)
	{
		using Clock = std::chrono::steady_clock;
		std::array<double, Samples> times;
		for (int32 i = -Warmup; i < Samples; ++i)
		{
			const auto start = Clock::now();
			submit();
			const auto end = Clock::now();
			finish();
			if (0 <= i)
			{
				times[i] = std::chrono::duration<double, std::micro>(end - start).count();
			}
		}
		Report(name, count, workers, times);
	}

	Array<Vec2> Native(const int32 count, const int32 workers)
	{
		auto def = b2DefaultWorldDef();
		def.gravity = { 0, 980.0f };
		def.workerCount = workers;
		def.enableSleep = false;
		const auto world = b2CreateWorld(&def);
		REQUIRE(b2World_IsValid(world));
		const ScopeExit destroy{ [world] { b2DestroyWorld(world); } };
		Array<b2BodyId> bodies;
		bodies.reserve(count + 1);
		Layout(count, [&](const RectF& rect, const bool floor)
		{
			auto body = b2DefaultBodyDef();
			body.type = (floor ? b2_staticBody : b2_dynamicBody);
			body.position = { static_cast<float>(rect.center().x), static_cast<float>(rect.center().y) };
			bodies << b2CreateBody(world, &body);
			auto shape = b2DefaultShapeDef();
			shape.density = 0.0001f;
			shape.enableSensorEvents = true;
			shape.enableContactEvents = !floor;
			const auto box = b2MakeBox(static_cast<float>(rect.w * 0.5), static_cast<float>(rect.h * 0.5));
			b2CreatePolygonShape(bodies.back(), &shape, &box);
		});

		Measure("Box2D", count, workers, [&]
		{
			b2World_Step(world, (1.0f / static_cast<float>(BenchmarkSettings.frequency.count())), BenchmarkSettings.subSteps);
		}, [] {});
		const auto counters = b2World_GetCounters(world);
		const auto profile = b2World_GetProfile(world);
		std::cout << "  last step contacts=" << counters.contactCount << " recycled=" << counters.recycledContactCount
			<< " collide_ms=" << profile.collide << " solve_ms=" << profile.solve << '\n';
		return bodies.map([](const b2BodyId id)
		{
			const auto p = b2Body_GetPosition(id);
			return Vec2{ p.x, p.y };
		});
	}

	void CreateStack(P2World& world, const int32 count, Array<P2Body>& bodies)
	{
		bodies.reserve(count + 1);
		Layout(count, [&](const RectF& rect, const bool floor)
		{
			bodies << (floor ? world.createStaticRect(rect) : world.createDynamicRect(rect, { .events = P2EventMask::Contact }));
		});
	}
}

TEST_CASE("Physics2DBenchmark.capacity", "[.benchmark]")
{
	using Clock = std::chrono::steady_clock;
	constexpr int32 Count = 4096;
	constexpr int32 Trials = 30;
	std::array<double, Trials> times[2];
	Array<P2Body> bodies;
	P2WorldCapacity hint;
	{
		P2World world{ BenchmarkSettings };
		CreateStack(world, Count, bodies);
		world.step();
		world.step();
		hint = world.getCapacityHint();
	}

	for (int32 i = -2; i < Trials; ++i)
	{
		for (int32 j = 0; j < 2; ++j)
		{
			const int32 reserve = ((i + 2 + j) % 2);
			bodies.clear();
			auto settings = BenchmarkSettings;
			settings.capacity = (reserve ? hint : P2WorldCapacity{});
			const auto start = Clock::now();
			P2World world{ settings };
			CreateStack(world, Count, bodies);
			const auto begins = world.step().contactBegins().size();
			const auto end = Clock::now();
			REQUIRE(begins == Count);
			if (0 <= i)
			{
				times[reserve][i] = std::chrono::duration<double, std::micro>(end - start).count();
			}
		}
	}
	Report("load", Count, 1, times[0]);
	Report("load(reserved)", Count, 1, times[1]);
}

TEST_CASE("Physics2DBenchmark.findBody", "[.benchmark]")
{
	for (const int32 count : { 4'096, 65'536 })
	{
		P2World world;
		Array<P2Body> bodies;
		bodies.reserve(count);
		for (int32 i = 0; i < count; ++i)
		{
			bodies << world.createBody({});
		}
		auto ids = bodies.map([](const P2Body& body) { return body.id(); });
		ids.shuffle(std::mt19937{ 12345 });

		const auto lookup = [&](const char* name, const int32 expected)
		{
			int32 found = 0;
			Measure(name, count, 1, [&]
			{
				found = 0;
				for (const auto id : ids)
				{
					found += world.findBody(id).has_value();
				}
			}, [&] { REQUIRE(found == expected); });
		};
		lookup("findBody", count);
		for (int32 i = 0; i < count; i += 8)
		{
			bodies[i].reset();
			bodies[i] = world.createBody({});
		}
		lookup("findBody(1/8 stale)", (count - count / 8));
	}
}

TEST_CASE("Physics2DBenchmark.step", "[.benchmark]")
{
	std::cout << "Box2D AVX2 available=" << b2IsAVX2Available() << '\n';
	for (const int32 count : { 64, 512, 4096 })
	{
		for (const int32 workers : { 1, 2, 4 })
		{
			CAPTURE(count, workers);
			const auto expected = Native(count, workers);
			for (const bool collect : { false, true })
			{
				CAPTURE(collect);
				auto settings = BenchmarkSettings;
				settings.workerCount = workers;
				P2World world{ settings };
				Array<P2Body> bodies;
				CreateStack(world, count, bodies);
				Array<P2MoveEvent> moves;
				Measure((collect ? "step(moves)" : "step"), count, workers, [&]
				{
					if (collect)
					{
						world.step(moves);
					}
					else
					{
						world.step();
					}
				}, [] {});
				CHECK(moves.size() == static_cast<size_t>(collect ? count : 0));
				const auto positions = bodies.map([](const P2Body& body) { return body.getPos(); });
				CHECK(std::ranges::equal(positions, expected));
			}
		}
	}
}

TEST_CASE("Physics2DBenchmark.draw", "[.benchmark]")
{
	constexpr int32 Count = 4096;
	P2World world;
	Array<P2Body> bodies;
	CreateStack(world, Count, bodies);
	const BasicCamera2D camera{ { 25'600, -800 }, 0.01 };
	REQUIRE(System::Update());
	Measure("draw", Count, 1, [&]
	{
		const auto transform = camera.createTransformer();
		for (size_t i = 1; i < bodies.size(); ++i)
		{
			bodies[i].draw();
		}
	}, []
	{
		// Flush alone does not rewind the frame's upload buffers.
		REQUIRE(System::Update());
		REQUIRE(Profiler::GetFrameMetrics().triangleCount == (2 * Count));
	});
}

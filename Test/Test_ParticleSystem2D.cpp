//-----------------------------------------------
//
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include "ImageDrawingTestHelper.hpp"

namespace
{
	template <class T>
	concept CanBorrowTemporary = requires { T{}.particles(); };

	static_assert(not CanBorrowTemporary<ParticleSystem2D>);
	static_assert(std::same_as<decltype(std::declval<ParticleSystem2D&>().particles()), std::span<const Particle2D>>);
	static_assert(not std::is_copy_constructible_v<ParticleSystem2D>);
	static_assert(std::is_nothrow_move_constructible_v<ParticleSystem2D>);
	static_assert(ParticleEmitter2D{ .lifeTime = 400ms }.lifeTime.min == 400ms);
	static_assert(ParticleEmitter2D{ .lifeTime = { 0.25, 0.5 } }.lifeTime.max == 500ms);
	static_assert(ParticleCurve<double>{ 1, 0, EaseOutQuad }(0.5) == 0.25);
}

TEST_CASE("ParticleSystem2D::motion_and_stable_expiration")
{
	ParticleSystem2D particles{ 3 };
	particles.reserve(10);
	CHECK(particles.maxParticles() == 3);
	CHECK_FALSE(particles.add({ .lifeTime = 0s }));
	CHECK_FALSE(particles.add({ .age = 1s }));
	CHECK(Particle2D{ .lifeTime = 0s }.progress() == 1);
	REQUIRE(particles.add({ .pos = { 1, 2 }, .velocity = { 8, 0 }, .acceleration = { 0, 16 },
		.lifeTime = 750ms, .rotation = 1, .angularVelocity = -2, .tag = 7, .age = 250ms }));
	REQUIRE(particles.add({ .lifeTime = 250ms }));
	REQUIRE(particles.add({ .tag = 9 }));
	CHECK_FALSE(particles.add({}));
	particles.update(0s).update(0.25);
	REQUIRE(particles.size() == 2);
	const auto& p = particles.particles().front();
	CHECK(p.pos == Vec2(3, 2.5));
	CHECK(p.velocity == Vec2(8, 4));
	CHECK(p.rotation == 0.5);
	CHECK(p.progress() == Test::Approx(2.0 / 3));
	CHECK(p.tag == 7);
	CHECK(particles.particles().back().tag == 9);
	CHECK(particles.emit(12, { 3, 1 }) == 1);
	particles.update(250ms);
	REQUIRE(particles.size() == 2);
	CHECK(particles.particles().front().tag == 9);
	CHECK(particles.particles().back().tag == 0);
	CHECK(particles.update(1s).isEmpty());
	REQUIRE(particles.add({ .lifeTime = 1s }));
	for (int32 i = 0; i < 120; ++i) { particles.update((120_Hz).period()); }
	CHECK(particles.isEmpty());
}

TEST_CASE("ParticleSystem2D::burst_replay_and_random_stream")
{
	const Vec2 origin{ 30, 40 };
	const ParticleEmitter2D burst{ .speed = { 20, 40 }, .direction = { -30_deg, 30_deg },
		.lifeTime = { 250ms, 400ms }, .size = { 2, 4 }, .color = Palette::Orange, .source = Circle{ 6 } };
	ParticleSystem2D all;
	all.restart(42);
	REQUIRE(all.emit(2, origin, burst) == 2);
	const auto sample = all.particles();
	CHECK(sample[0].pos != sample[1].pos);
	ParticleSystem2D one{ 1 };
	one.restart(42);
	for (const auto& expected : sample)
	{
		one.clear();
		REQUIRE(one.emit(100, origin, burst) == 1);
		const auto& p = one.particles().front();
		CHECK(p.pos == expected.pos);
		CHECK(p.velocity == expected.velocity);
		CHECK(p.lifeTime == expected.lifeTime);
		CHECK(p.size == expected.size);
		CHECK(p.color == ColorF(Palette::Orange));
		CHECK(p.age == 0s);
		CHECK((p.pos - origin).length() <= 6);
		CHECK(InRange(p.velocity.length(), 20.0, 40.0));
		CHECK(-p.velocity.y >= (p.velocity.length() * Math::Cos(30_deg)));
		CHECK(InRange(p.lifeTime.count(), 0.25, 0.4));
		CHECK(InRange(p.size, 2.0, 4.0));
	}
	one.restart();
	CHECK(one.emit(0, origin) == 0);
	REQUIRE(one.emit(1, origin, { .speed = 4, .direction = 0, .lifeTime = 0.5,
		.source = Vec2{ 2, 3 }, .tag = { 7, 7 } }) == 1);
	CHECK(one.particles().front().pos == Vec2(32, 43));
	CHECK(one.particles().front().velocity == Vec2(0, -4));
	CHECK(one.particles().front().tag == 7);
	REQUIRE(one.clear().emit(1, origin, burst) == 1);
	CHECK(one.particles().front().pos == sample.front().pos);

	ParticleSystem2D shapes;
	shapes.emit(1, origin, { .source = Line{ 0, 1, 8, 1 } });
	shapes.emit(1, origin, { .source = RectF{ -2, -4, 4, 8 } });
	REQUIRE(shapes.size() == 2);
	CHECK(shapes.particles()[0].pos.y == 41);
	CHECK(InRange(shapes.particles()[0].pos.x, 30.0, 38.0));
	CHECK(InRange(shapes.particles()[1].pos.x, 28.0, 32.0));
	CHECK(InRange(shapes.particles()[1].pos.y, 36.0, 44.0));
}

TEST_CASE("ParticleSystem2D::emitter_tags")
{
	constexpr uint32 top = std::numeric_limits<uint32>::max();
	const ParticleEmitter2D emitter{ .direction = 0, .tag = { top - 1, top } };
	ParticleSystem2D particles;
	std::array<uint32, 64> tags{};
	REQUIRE(particles.restart(42).emit(tags.size(), {}, emitter) == tags.size());
	std::ranges::transform(particles.particles(), tags.begin(), &Particle2D::tag);
	const auto [low, high] = std::ranges::minmax(tags);
	CHECK(low == top - 1);
	CHECK(high == top);

	particles.restart().setEmitter(64_Hz, emitter).update(1s);
	CHECK(std::ranges::equal(particles.particles(), tags, {}, &Particle2D::tag));

	// The first half expires. Only new particles get the replacement tag.
	particles.setEmitter(64_Hz, { .tag = 3 }).update(500ms);
	REQUIRE(particles.size() == tags.size());
	CHECK(std::ranges::equal(particles.particles().first(32), std::span{ tags }.last(32), {}, &Particle2D::tag));
	CHECK(std::ranges::all_of(particles.particles().last(32), [](const Particle2D& p) { return (p.tag == 3); }));
}

TEST_CASE("ParticleSystem2D::moving_source_and_partial_step")
{
	ParticleSystem2D particles;
	particles.setEmitter(100_Hz, { .speed = 100, .direction = 0 }).setEmitterPos({ 0, 0 });
	particles.update({ 35, 0 }, 35ms);
	REQUIRE(particles.size() == 3);
	for (size_t i = 0; i < 3; ++i)
	{
		const auto& p = particles.particles()[i];
		const double x = (10.0 * static_cast<double>(i + 1));
		CHECK(p.pos.x == Test::Approx(x));
		CHECK(p.pos.y == Test::Approx((x - 35) / 10));
		CHECK(p.age.count() == Test::Approx((35 - x) / 1000));
	}
	particles.update({ 40, 0 }, 5ms).update(0s);
	REQUIRE(particles.size() == 4);
	CHECK(particles.particles().back().age.count() == Test::Approx(0.0));
	CHECK(particles.particles().back().pos.x == Test::Approx(40.0));
	particles.restart().update({ 20, 50 }, 10ms);
	REQUIRE(particles.size() == 1);
	CHECK(particles.particles().front().pos == Vec2(20, 50));

	for (const int32 fps : { 60, 120 })
	{
		for (const int32 rate : { 60, 120 })
		{
			CAPTURE(fps, rate);
			particles.restart().setEmitter(Hertz{ rate }, { .lifeTime = 2s });
			for (int32 i = 0; i < fps; ++i) { particles.update(1.0 / fps); }
			CHECK(particles.size() == static_cast<size_t>(rate));
		}
	}
}

TEST_CASE("ParticleSystem2D::updateWithVelocity_motion")
{
	ParticleSystem2D particles;
	REQUIRE(particles.add({ .lifeTime = 250ms }));
	REQUIRE(particles.add({ .pos = { 1, 2 }, .velocity = { 4, 0 }, .acceleration = { 0, 16 },
		.rotation = 1, .angularVelocity = -2, .age = 250ms }));
	int32 calls = 0;
	const auto steer = [&](const Particle2D& p, double dt)
	{
		++calls;
		CHECK(dt == 0.25);
		CHECK(p.pos == Vec2(1, 2));
		CHECK(p.velocity == Vec2(4, 0));
		CHECK(p.rotation == 1);
		CHECK(p.age == 250ms);
		return (p.velocity + Vec2{ 4, -8 });
	};
	particles.updateWithVelocity(steer, 0.0).updateWithVelocity(steer, 250ms);
	CHECK(calls == 1);
	REQUIRE(particles.size() == 1);
	const auto& p = particles.particles().front();
	CHECK(p.pos == Vec2(3, 0.5));
	CHECK(p.velocity == Vec2(8, -4));
	CHECK(p.rotation == 0.5);
	CHECK(p.age == 500ms);
}

TEST_CASE("ParticleSystem2D::updateWithVelocity_moving_source")
{
	ParticleSystem2D particles;
	particles.setEmitter(4_Hz, { .speed = 4, .direction = 0, .lifeTime = 750ms });
	int32 calls = 0;
	const auto flow = [&](const Particle2D& p, double dt)
	{
		++calls;
		CHECK(p.age == 0s);
		CHECK(p.pos == Vec2(80 * (1 - dt), 0));
		return Vec2{ 0, 16 * dt };
	};
	// The first birth expires and the last has no time to move.
	particles.updateWithVelocity({ 0, 0 }, flow, 0s).updateWithVelocity({ 80, 0 }, flow, 1.0);
	CHECK(calls == 2);
	REQUIRE(particles.size() == 3);
	const auto ps = particles.particles();
	CHECK(ps[0].pos == Vec2(40, 4));
	CHECK(ps[1].pos == Vec2(60, 1));
	CHECK(ps[2].pos == Vec2(80, 0));
	CHECK(ps[2].velocity == Vec2(0, -4));
	CHECK(ps[2].age == 0s);
}

TEST_CASE("ParticleSystem2D::updateWithVelocity_interrupted_compaction")
{
	ParticleSystem2D particles;
	REQUIRE(particles.add({ .lifeTime = 100ms }));
	for (uint32 tag = 1; tag <= 3; ++tag)
	{
		REQUIRE(particles.add({ .tag = tag }));
	}
	const auto steer = [](const Particle2D& p, double)
	{
		if (p.tag == 2)
		{
			throw Error{ "Interrupted" };
		}
		return Vec2{ 8, 0 };
	};
	CHECK_THROWS_AS(particles.updateWithVelocity(steer, 250ms), Error);
	REQUIRE(particles.size() == 3);
	const auto ps = particles.particles();
	CHECK(ps[0].tag == 1);
	CHECK(ps[0].pos == Vec2(2, 0));
	CHECK(ps[1].tag == 2);
	CHECK(ps[1].age == 0s);
	CHECK(ps[2].tag == 3);
	CHECK(ps[2].age == 0s);
	CHECK(particles.update(750ms).size() == 2);
}

TEST_CASE("ParticleSystem2D::updateWithVelocity_replay")
{
	ParticleSystem2D particles{ 3 };
	particles.restart(42).setEmitter(4_Hz, { .speed = { 20, 40 }, .lifeTime = 1s,
		.acceleration = { 0, 16 }, .source = Circle{ 6 }, .tag = { 0, 7 } });
	particles.update(375ms).update({ 30, 0 }, 375ms).update(375ms);
	const Array<Particle2D> expected{ std::from_range, particles.particles() };
	const auto keep = [](const Particle2D& p, double) { return p.velocity; };
	particles.restart().updateWithVelocity(keep, 375ms)
		.updateWithVelocity({ 30, 0 }, keep, 375ms).updateWithVelocity(keep, 375ms);
	REQUIRE(particles.size() == expected.size());
	for (size_t i = 0; i < expected.size(); ++i)
	{
		const auto& p = particles.particles()[i];
		CHECK(p.pos.distanceFrom(expected[i].pos) == Test::Approx(0.0));
		CHECK(p.velocity == expected[i].velocity);
		CHECK(p.age == expected[i].age);
		CHECK(p.tag == expected[i].tag);
	}
}

TEST_CASE("ParticleSystem2D::phase_warp_and_resume")
{
	ParticleSystem2D particles;
	const ParticleEmitter2D still{ .speed = 0 };
	particles.update(0.5);
	particles.setEmitter(4_Hz, still).update({ 10, 0 }, 125ms);
	REQUIRE(particles.emit(1, { 100, 0 }) == 1);
	particles.clear().setEmitter(2_Hz, still).update({ 30, 0 }, 0.5);
	REQUIRE(particles.size() == 1);
	CHECK(particles.particles().front().pos == Vec2(20, 0));
	particles.update({ 200, 0 }, 0s).update({ 220, 0 }, 500ms);
	REQUIRE(particles.size() == 2);
	CHECK(particles.particles().back().pos == Vec2(210, 0));
	particles.stopEmission().update(250ms).setEmitter(4_Hz, still).update(125ms);
	REQUIRE(particles.size() == 1);
	CHECK(particles.particles().front().age == 625ms);
	particles.update(125ms);
	REQUIRE(particles.size() == 2);
	CHECK(particles.particles().back().pos == Vec2(220, 0));
	CHECK(particles.setEmitter(0_Hz).update(1s).isEmpty());

	// Updates while the source is still unset must not draw a segment from the origin.
	particles.restart().update(1s).setEmitter(2_Hz, still).update({ 80, 50 }, 1s);
	REQUIRE(particles.size() == 2);
	CHECK(particles.particles().front().pos == Vec2(80, 50));
}

TEST_CASE("ParticleSystem2D::bounded_catch_up")
{
	ParticleSystem2D particles{ 2 };
	particles.setEmitter(4_Hz, { .speed = 0 }).setEmitterPos({ 0, 0 }).update({ 10000.125, 0 }, 10000.125);
	REQUIRE(particles.size() == 2);
	CHECK(particles.particles().front().age == 375ms);
	CHECK(particles.particles().front().pos.x == Test::Approx(9999.75));
	CHECK(particles.particles().back().age == 125ms);
	particles.clear().update(125ms);
	REQUIRE(particles.size() == 1);
	CHECK(particles.particles().front().age == 0s);

	// A full group neither drops survivors nor defers the missed emission.
	particles.clear().add({ .tag = 4 });
	particles.add({ .tag = 5 });
	particles.update(250ms);
	REQUIRE(particles.size() == 2);
	CHECK(particles.particles().front().tag == 4);
	CHECK(particles.clear().update(125ms).isEmpty());

	// Only the latest two births draw random numbers, even when the first expires.
	const ParticleEmitter2D shortLife{ .lifeTime = 250ms, .size = { 1, 8 } };
	particles.restart(42).setEmitter(4_Hz, shortLife).update(10000s);
	REQUIRE(particles.size() == 1);
	const double lastSize = particles.particles().front().size;
	REQUIRE(particles.restart().emit(2, {}, shortLife) == 2);
	CHECK(particles.particles().back().size == lastSize);

	ParticleSystem2D disabled{ 0 };
	CHECK(disabled.emit(10, { 0, 0 }) == 0);
	CHECK(disabled.setEmitter(4_Hz).update(1s).isEmpty());
}

TEST_CASE("ParticleSystem2D::invalid_emission_and_time")
{
	ParticleSystem2D particles;
	CHECK_THROWS_AS(particles.emit(1, {}, { .speed = { 2, 1 } }), Error);
	CHECK_THROWS_AS(particles.emit(1, {}, { .lifeTime = 0s }), Error);
	CHECK_THROWS_AS(particles.emit(1, {}, { .tag = { 2, 1 } }), Error);
	CHECK_THROWS_AS(particles.setEmitter(1_Hz, { .tag = { 2, 1 } }), Error);
	CHECK_THROWS_AS(particles.setEmitter(1_Hz, { .size = -1 }), Error);
	CHECK_THROWS_AS(particles.setEmitter(Hertz{ -1 }), Error);
	CHECK_THROWS_AS(particles.update(-0.1), Error);
	CHECK_THROWS_AS(particles.updateWithVelocity([](const Particle2D& p, double) { return p.velocity; }, -1ms), Error);
	CHECK_THROWS_AS(particles.add({ .age = -1ms }), Error);
	CHECK(particles.isEmpty());
}

TEST_CASE("ParticleSystem2D::curves")
{
	using Curve = ParticleCurve<double>;
	const ParticleStyle2D style{ .scale = 3, .scaleX = { 2, 4 },
		.scaleY = { { 0.25, 1 }, { 0.5, 2 }, { 0.75, 0 }, { 1, 3 } },
		.alpha = { 1, 0, EaseOutQuad }, .tint = { { 0, Palette::Red }, { 0.5, Palette::Blue } } };
	CHECK(style.scale(0.5) == 3);
	CHECK(style.scaleX(0.5) == 3);
	CHECK(style.scaleY(0) == 1);
	CHECK(style.scaleY(0.5) == 2);
	CHECK(style.scaleY(0.875) == 1.5);
	CHECK(style.alpha(-1) == 1);
	CHECK(style.alpha(0.5) == 0.25);
	CHECK(style.alpha(2) == 0);
	CHECK(style.tint(0.25) == ColorF(0.5, 0, 0.5));
	CHECK(style.tint(1) == ColorF(Palette::Blue));
	CHECK_THROWS_AS((void)Curve(1, 0, nullptr), Error);
	CHECK_THROWS_AS((void)Curve(std::initializer_list<Curve::Key>{}), Error);
	CHECK_THROWS_AS((void)Curve({ { 0, 0 }, { 0, 1 } }), Error);
	CHECK_THROWS_AS((void)Curve({ { 1.1, 2 } }), Error);
	CHECK_THROWS_AS((void)Curve({ { 0, 1 }, { 0.2, 2 }, { 0.4, 3 }, { 0.6, 4 }, { 1, 5 } }), Error);
}

TEST_CASE("ParticleSystem2D::velocity_alignment_and_translucent_order")
{
	ParticleSystem2D particles;
	REQUIRE(particles.add({ .pos = { 8, 8 }, .velocity = { 1, 0 }, .size = 4, .color = Palette::Red, .age = 500ms }));
	REQUIRE(particles.add({ .pos = { 8, 8 }, .size = 4, .color = ColorF{ 0, 1, 0 }, .age = 500ms }));
	const RenderTexture output{ Size{ 16, 16 }, Palette::Black };
	const ScopedRenderTarget2D target{ output };
	particles.draw({ .scaleX = -1 }).draw({ .scaleY = 3, .tint = ColorF{ 0.5, 1, 1 }, .alignToVelocity = true });
	Image expected{ output.size(), Palette::Black }, actual;
	Rect{ 2, 6, 12, 4 }.overwrite(expected, Color{ 64, 0, 0 });
	Rect{ 6, 2, 4, 12 }.overwrite(expected, Color{ 0, 128, 0 });
	Rect{ 6, 6, 4, 4 }.overwrite(expected, Color{ 32, 128, 0 });
	REQUIRE(output.readAsImage(actual));
	CHECK_THAT(actual, s3d::ImageDrawingTest::ImageEquals(expected, 1));
}

TEST_CASE("ParticleSystem2D::texture_aspect_rotation_and_region")
{
	Image atlas{ 4, 2, Palette::Red };
	Rect{ 2, 0, 2, 2 }.overwrite(atlas, Palette::Blue);
	const Texture texture{ atlas };
	const RenderTexture output{ Size{ 32, 16 }, Palette::Black };
	const ScopedRenderTarget2D target{ output };
	const ScopedRenderStates2D sampler{ SamplerState::ClampNearest };
	ParticleSystem2D particles;
	REQUIRE(particles.add({ .pos = { 8, 8 }, .size = 8, .rotation = 90_deg }));
	particles.draw(texture);
	{ const Transformer2D shift{ Mat3x2::Translate(16, 0) }; particles.draw(texture(2, 0, 2, 2)); }
	Image expected{ output.size(), Palette::Black }, actual;
	Rect{ 6, 4, 4, 4 }.overwrite(expected, Palette::Red);
	Rect{ 6, 8, 4, 4 }.overwrite(expected, Palette::Blue);
	Rect{ 20, 4, 8, 8 }.overwrite(expected, Palette::Blue);
	REQUIRE(output.readAsImage(actual));
	CHECK_THAT(actual, s3d::ImageDrawingTest::ImageEquals(expected, 1));
}

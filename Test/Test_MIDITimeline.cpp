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

# include "SoundFontTest.hpp"
# include <Siv3D/MIDISequence/MIDISequenceDetail.hpp>
# include <ranges>

namespace
{
	using Access = s3d::detail::MIDISequenceAccess;

	static_assert(std::ranges::input_range<MIDISegmentRange>);
	static_assert(std::ranges::input_range<MIDIAttackRange>);
	static_assert(std::ranges::input_range<MIDIRelativeNoteRange>);

	MIDISequence PedalScore()
	{
		MIDISequenceBuilder builder;
		builder.setTempo(480, 150);
		builder.addNote(0, { .durationTicks = 480 });
		builder.addControlChange(0, { 240, 64, 127 });
		builder.addControlChange(0, { 720, 64, 0 });
		builder.setEndTick(0, 960);
		return builder.build().value();
	}
}

TEST_CASE("MIDITimeline.tempo_boundaries_and_release_tail")
{
	const auto song = PedalScore();
	const MIDITimeline empty;
	CHECK(empty.sampleRate() == 0);
	CHECK(empty.scoreEndFrame() == 0);
	CHECK(empty.frameAtTick(35) == 0);
	CHECK_FALSE(empty.frameRange({ 0, 1 }));
	CHECK(std::ranges::distance(empty.notesAround(0, 1s, 1s)) == 0);
	CHECK(std::ranges::distance(empty.attacksIn({ 0, 1 })) == 0);
	CHECK(std::ranges::distance(empty.segments({ 0, 100 })) == 0);
	CHECK_FALSE(song.createTimeline(0));
	CHECK_FALSE(song.createTimeline(Wave::MaxSampleRate + 1));

	for (const uint32 rate : { 44'100u, 48'000u })
	{
		const auto timeline = song.createTimeline(rate);
		REQUIRE(timeline);
		const uint64 up = (rate / 2), held = (rate * 7 / 10), end = (rate * 9 / 10);
		CHECK(timeline->sampleRate() == rate);
		CHECK(timeline->scoreEndFrame() == end);
		CHECK(timeline->frameAtTick(UINT64_MAX) == end);
		CHECK(timeline->frameAtTick(480) == up);
		CHECK(timeline->frameAtTick(720) == held);
		CHECK(timeline->frameRange({ 480, 960 }).value() == (WaveRange{ up, end }));
		CHECK_FALSE(timeline->frameRange({ 0, 961 }));
		CHECK_FALSE(timeline->frameRange({ 9, 9 }));
		CHECK_FALSE(timeline->frameRange({ 7, 3 }));
		CHECK(std::ranges::distance(timeline->notesAround(0, -1s, 0s)) == 0);
		CHECK(std::ranges::distance(timeline->notesAround(UINT64_MAX, 1s, 2s)) == 0);
		CHECK(std::ranges::distance(timeline->notesAround(held, 0s, 1s)) == 0);
		for (const uint64 frame : { up - 1, up, held - 1, held, end + rate / 10 })
		{
			const auto window = timeline->notesAround(frame, 500ms, 100ms);
			REQUIRE(std::ranges::distance(window) == 1);
			const auto note = *window.begin();
			CHECK(note.isKeyDown() == (frame < up));
			CHECK(note.isPedalHeld() == ((up <= frame) && (frame < held)));
			CHECK(note.startOffset.count() == Test::Approx(-static_cast<double>(frame) / rate));
			CHECK(note.holdEndOffset.count() == Test::Approx((static_cast<double>(held) - frame) / rate));
			CHECK(note.hasAttack());
			CHECK(note.hasKeyUp());
			CHECK_FALSE(note.pass);
		}
	}
}

TEST_CASE("MIDITimeline.exact_absolute_frame_rounding")
{
	MIDISequenceBuilder builder;
	builder.setEndTick(0, 500);
	for (uint64 tick = 1; tick <= 500; ++tick)
	{
		builder.setTempo(tick, 120);
	}
	const auto score = builder.build();
	REQUIRE(score);
	const auto timeline = score->createTimeline(44'100);
	REQUIRE(timeline);
	CHECK(timeline->frameAtTick(9) == 413);
	CHECK(timeline->frameAtTick(8) == 368);
	for (uint64 tick = 0; tick <= 500; ++tick)
	{
		REQUIRE(timeline->frameAtTick(tick) == ((tick * 44'100 + 480) / 960));
	}

	MIDISequenceBuilder small{ 32'767 };
	small.setEndTick(0, 10);
	const auto tiny = small.build()->createTimeline(1'000);
	REQUIRE(tiny);
	CHECK_FALSE(tiny->frameRange({ 0, 1 }));
}

TEST_CASE("MIDITimeline.scheduled_attacks_can_have_zero_width")
{
	MIDISequenceBuilder builder{ 32'767 };
	builder.addNote(0, { .durationTicks = 1, .key = 60 });
	builder.addEvent(0, { 0, 0x90, 61, 100 });
	builder.addEvent(0, { 0, 0x80, 61, 0 });
	builder.addEvent(0, { 0, 0x91, 62, 100 });
	builder.addEvent(0, { 1, 0x81, 62, 0 });
	builder.addEvent(0, { 8, 0x90, 64, 100 });
	builder.addEvent(0, { 8, 0x80, 64, 0 });
	const auto song = builder.build();
	REQUIRE(song);
	const auto font = SoundFont::Load(SoundFontTest::MakeFont());
	REQUIRE(font);
	const auto music = font->renderMIDI(*song, {
		.transpose = 12, .channels = { { .channel = 1, .mute = true } },
		.loop = MIDILoop::Expand({ 0, 8 }, 2), .tail = SoundFontTail::Fixed(20ms), .sampleRate = 8'000 });
	REQUIRE(music);
	const auto& timeline = music->timeline;
	REQUIRE(timeline.scoreEndFrame() == 3);
	CHECK(std::ranges::distance(timeline.notesAround(0, 0s, 1s)) == 0);
	CHECK(std::ranges::distance(timeline.attacksIn({ 1, 1 })) == 0);
	CHECK(std::ranges::distance(timeline.attacksIn({ 3, 1 })) == 0);
	CHECK(std::ranges::distance(timeline.attacksIn({ 1, 2 })) == 2);
	size_t count = 0;
	for (const auto hit : timeline.attacksIn({ 0, 3 }))
	{
		CHECK(hit.frame == (count / 2));
		CHECK(hit.pass == hit.frame);
		CHECK(hit.key == (72 + count % 2));
		CHECK(hit.note.key == (hit.key - 12));
		CHECK(&hit.note == &song->notes()[count % 2]);
		++count;
	}
	CHECK(count == 6);
	const auto exit = timeline.attacksIn({ 3, SIZE_MAX });
	REQUIRE(std::ranges::distance(exit) == 1);
	CHECK((*exit).key == 76);
	CHECK((*exit).frame == 3);
	CHECK_FALSE((*exit).pass);
}

TEST_CASE("MIDITimeline.loop_preview_and_exit")
{
	MIDISequenceBuilder builder;
	builder.addNote(0, { .startTick = 480, .durationTicks = 60, .key = 60 });
	builder.addNote(0, { .startTick = 960, .durationTicks = 60, .key = 61 });
	const auto song = builder.build();
	REQUIRE(song);
	const auto font = SoundFont::Load(SoundFontTest::MakeFont());
	REQUIRE(font);
	const auto music = font->renderMIDI(*song, { .loop = MIDILoop::ForPlayback({ 480, 960 }) });
	REQUIRE(music);
	REQUIRE(music->loopInfo);
	const WaveRange loop{ music->loopInfo->begin, music->loopInfo->end };
	const auto& original = music->timeline;
	const auto preview = original.withLoop(loop, 2);
	REQUIRE(preview);
	const auto pos = original.frameAtTick(950);
	const auto width = (loop.end - loop.begin);
	for (uint64 pass = 0; pass <= 2; ++pass)
	{
		const auto window = preview->notesAround(pos + pass * width, 0s, 100ms);
		REQUIRE(std::ranges::distance(window) == 1);
		const auto note = *window;
		CHECK(note.key == ((pass < 2) ? 60 : 61));
		CHECK(note.startOffset.count() == Test::Approx(10.0 / 960.0));
		CHECK(&note.note == &song->notes()[(pass < 2) ? 0 : 1]);
	}
	const auto finalWindow = original.notesAround(pos, 0s, 100ms);
	REQUIRE(std::ranges::distance(finalWindow) == 1);
	CHECK((*finalWindow).key == 61);
	CHECK_FALSE(preview->withLoop(loop, 1));
	CHECK_FALSE(original.withLoop({ 10, 10 }, 2));
	CHECK_FALSE(original.withLoop({ 0, original.scoreEndFrame() + 1 }, 2));
	CHECK_FALSE(original.withLoop(loop, UINT64_MAX));
	const auto noRepeat = original.withLoop(loop, 0);
	REQUIRE(noRepeat);
	CHECK(noRepeat->scoreEndFrame() == original.scoreEndFrame());

	// No attack in the repeated interval. Skip all copies in one step.
	const auto intro = original.withLoop({ 0, 1 }, 1'000'000'000);
	REQUIRE(intro);
	CHECK(std::ranges::distance(intro->attacksIn({ 0, SIZE_MAX })) == 2);
}

TEST_CASE("MIDITimeline.interval_index_agrees_with_linear_scan")
{
	MIDISequenceBuilder builder;
	builder.addNote(0, { .durationTicks = 1'900, .key = 0 });
	for (uint64 i = 1; i < 700; ++i)
	{
		builder.addNote(0, { .startTick = i * 3, .durationTicks = 1 + i % 11, .key = 60 + static_cast<int32>(i % 6) });
	}
	builder.addEvent(0, { 500, 0x90, 120, 64 });
	builder.addEvent(0, { 500, 0x80, 120, 0 });
	const auto score = builder.build();
	REQUIRE(score);
	CHECK(score->notesStartingIn({ 500, 501 }).size() == 1);
	CHECK(score->notesStartingIn({ 501, 500 }).empty());
	CHECK(std::ranges::distance(score->notesOverlapping({ 500, 500 })) == 0);
	CHECK(std::ranges::distance(score->notesAt(UINT64_MAX)) == 0);
	for (const uint32 rate : { 44'100u, 48'000u })
	{
		const auto tl = score->createTimeline(rate);
		REQUIRE(tl);
		for (uint64 tick = 0; tick < 2'120; tick += 11)
		{
			const uint64 frame = ((tick * rate + 480) / 960);
			const auto at = score->notesAt(tick);
			const auto interval = score->notesOverlapping({ tick, tick + 5 });
			const auto window = tl->notesAround(frame, 10ms, 20ms);
			auto a = at.begin();
			auto b = interval.begin();
			auto c = window.begin();
			for (const auto& note : score->notes())
			{
				if (note.startTick == note.holdEndTick) { continue; }
				if ((note.startTick <= tick) && (tick < note.holdEndTick))
				{
					REQUIRE(a != at.end());
					REQUIRE(&*a == &note);
					++a;
				}
				if ((note.startTick < tick + 5) && (tick < note.holdEndTick))
				{
					REQUIRE(b != interval.end());
					REQUIRE(&*b == &note);
					++b;
				}
				const uint64 start = (note.startTick * rate + 480) / 960;
				const uint64 end = (note.holdEndTick * rate + 480) / 960;
				if ((start < frame + rate / 50) && (frame < end + rate / 100))
				{
					REQUIRE(c != window.end());
					REQUIRE(&(*c).note == &note);
					++c;
				}
			}
			REQUIRE(a == at.end());
			REQUIRE(b == interval.end());
			REQUIRE(c == window.end());
		}
	}
}

TEST_CASE("MIDITimeline.expanded_segments_preserve_real_attack_and_release")
{
	MIDISequenceBuilder builder;
	builder.addNote(0, { .startTick = 1, .durationTicks = 5 });
	builder.addNote(0, { .startTick = 2, .durationTicks = 6, .key = 61 });
	builder.addNote(0, { .startTick = 6, .durationTicks = 3, .key = 62 });
	builder.setEndTick(0, 10);
	const auto score = builder.build();
	REQUIRE(score);
	const std::array<int16, 3> keys{ 72, -1, 74 };
	const auto timeline = Access::CreateTimeline(*score, 48'000, 2.0, keys, WaveRange{ 50, 150 }, 2);
	REQUIRE(timeline);
	CHECK(timeline->scoreEndFrame() == 450);
	CHECK(timeline->frameAtTick(2) == 50);
	CHECK(timeline->frameAtTick(5) == 125);
	CHECK(timeline->frameAtTick(6) == 350);
	CHECK(timeline->frameRange({ 1, 2 }).error().code == MIDIErrorCode::ExpandedTimeline);
	const auto segments = timeline->segments({ 40, 500 });
	REQUIRE(std::ranges::distance(segments) == 5);
	auto it = segments.begin();
	CHECK((*it).originalFrames == (WaveRange{ 40, 50 }));
	CHECK_FALSE((*it).pass);
	for (size_t pass = 0; pass < 3; ++pass)
	{
		++it;
		CHECK((*it).originalFrames == (WaveRange{ 50, 150 }));
		CHECK((*it).outputBegin == 50 + pass * 100);
		CHECK((*it).pass == pass);
	}
	++it;
	CHECK((*it).originalFrames == (WaveRange{ 150, 250 }));
	CHECK((*it).outputBegin == 350);
	CHECK_FALSE((*it).pass);

	const auto window = timeline->notesAround(350, 1s, 1s);
	REQUIRE(std::ranges::distance(window) == 5);
	auto notes = window.begin();
	CHECK((*notes).hasAttack());
	CHECK_FALSE((*notes).hasKeyUp());
	for (uint64 pass = 0; pass < 3; ++pass)
	{
		++notes;
		const auto n = *notes;
		CHECK(n.pass == pass);
		CHECK(n.key == 72);
		CHECK(n.note.key == 60);
		CHECK_FALSE(n.hasAttack());
		CHECK(n.hasKeyUp() == (pass == 2));
		CHECK_FALSE(n.isKeyDown());
	}
	++notes;
	CHECK((*notes).key == 74);
	CHECK((*notes).isKeyDown());
	CHECK((*notes).hasAttack());
	CHECK_FALSE((*notes).pass);

	auto silent = Access::CreateTimeline(*score, 48'000, 1.0, {}, WaveRange{ 0, 1 }, 10'000'000);
	REQUIRE(silent);
	CHECK(std::ranges::distance(silent->notesAround(0, 0s, 200s)) == 0);
	CHECK_FALSE(Access::CreateTimeline(*score, 48'000, 1.0, {}, WaveRange{ 0, 100 }, UINT64_MAX));
}

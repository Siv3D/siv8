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

# include "AudioTrackTest.hpp"
# include "SoundFontTest.hpp"
# include <algorithm>

namespace
{
	using Test::AudioTrackTest::FrameTime;
	using Test::AudioTrackTest::Output;

	void CheckKeys(const MIDITimeline& timeline, const uint64 frame, const uint64 sourceFrame, const bool expanded)
	{
		const auto visible = timeline.notesAround(frame, 0s, FrameTime(1));
		auto it = visible.begin();
		if ((sourceFrame < 50) || (560 <= sourceFrame))
		{
			CHECK(it == visible.end());
		}
		else
		{
			REQUIRE(it != visible.end());
			const auto n = *it;
			CHECK(n.key == 60);
			CHECK(n.note.keyUpTick == 8);
			CHECK(n.isKeyDown() == (sourceFrame < 400));
			CHECK(n.isPedalHeld() == (400 <= sourceFrame));
			const bool inLoop = (expanded && (200 <= frame) && (frame < 1'040));
			if (inLoop)
			{
				CHECK(n.pass == ((frame - 200) / 280));
			}
			else
			{
				CHECK_FALSE(n.pass);
			}
			CHECK(n.hasAttack() == ((not expanded) || (frame < 200)));
			CHECK(n.hasKeyUp() == ((not expanded) || inLoop));
			++it;
			CHECK(it == visible.end());
		}
	}

	template <uint32 Count>
	void CheckBlock(Output& audio, const AudioTrack& track, const MIDITimeline& timeline,
		const MIDIRenderResult& expanded, size_t& cursor, const uint64 expectedSource)
	{
		CAPTURE(cursor, expectedSource);
		const auto mixed = audio.render<Count>();
		REQUIRE((cursor + Count) <= expanded.wave.size());
		for (size_t i = 0; i < Count; ++i)
		{
			const auto& expected = expanded.wave[cursor + i];
			if ((mixed[2 * i] != expected.left) || (mixed[2 * i + 1] != expected.right))
			{
				CAPTURE(i, mixed[2 * i], mixed[2 * i + 1], expected.left, expected.right);
				FAIL("Looped AudioTrack output differs from MIDI expansion");
			}
		}
		cursor += Count;
		const uint64 source = track.positionFrames();
		REQUIRE(source == expectedSource);
		CheckKeys(timeline, source, expectedSource, false);
		CheckKeys(expanded.timeline, cursor, expectedSource, true);
	}
}

TEST_CASE("MIDILoop.playback_and_expansion_keep_pcm_and_keys_in_sync")
{
	// 50 frames per tick through tick 8, then 40. The same note crosses
	// the entry with its key down and the exit with the pedal held.
	MIDISequenceBuilder builder;
	builder.setTempo(0, 120);
	builder.setTempo(8, 150);
	builder.addNote(0, { .startTick = 1, .durationTicks = 7 });
	builder.addControlChange(0, { 4, 64, 127 });
	builder.addControlChange(0, { 12, 64, 0 });
	builder.setEndTick(0, 16);
	const auto song = builder.build();
	REQUIRE(song);
	const auto font = SoundFont::Load(SoundFontTest::MakeFont());
	REQUIRE(font);
	constexpr MIDITickRange Section{ 4, 10 };
	auto playback = font->renderMIDI(*song, { .loop = MIDILoop::ForPlayback(Section), .tail = SoundFontTail::Fixed(1ms) });
	REQUIRE(playback);
	REQUIRE(playback->loopInfo == (AudioLoopInfo{ 200, 480 }));
	CHECK(playback->wave.sampleRate() == 48'000);
	CHECK(playback->wave.size() == 768);
	CHECK(playback->scoreEndFrame == 720);

	const auto expanded = font->renderMIDI(*song, { .loop = MIDILoop::Expand(Section, 2), .tail = SoundFontTail::Fixed(1ms) });
	REQUIRE(expanded);
	CHECK_FALSE(expanded->loopInfo);
	CHECK(expanded->scoreEndFrame == 1'280);
	REQUIRE(expanded->wave.size() == 1'328);
	CHECK(expanded->timeline.frameAtTick(4) == 200);
	CHECK(expanded->timeline.frameAtTick(10) == 1'040);
	CHECK(std::ranges::any_of(expanded->wave.subspan(200, 280), [](const auto& s) { return ((s.left != 0) && (s.right != 0)); }));

	Output audio;
	const auto track = audio.system.makeTrack(std::make_shared<const Wave>(std::move(playback->wave)));
	const auto [a, b] = *playback->loopInfo;
	REQUIRE(track.setLoopFrames(a, b, 2));
	REQUIRE(track.play());
	const auto& timeline = playback->timeline;
	size_t pos = 0;
	CheckBlock<50>(audio, track, timeline, *expanded, pos, 50);
	CheckBlock<150>(audio, track, timeline, *expanded, pos, 200);
	CheckBlock<200>(audio, track, timeline, *expanded, pos, 400);
	CheckBlock<79>(audio, track, timeline, *expanded, pos, 479);
	CheckBlock<1>(audio, track, timeline, *expanded, pos, 200); // Exactly at the first wrap.
	CheckBlock<212>(audio, track, timeline, *expanded, pos, 412);
	CheckBlock<80>(audio, track, timeline, *expanded, pos, 212); // The second wrap occurs inside this block.
	CheckBlock<268>(audio, track, timeline, *expanded, pos, 480);
	CheckBlock<80>(audio, track, timeline, *expanded, pos, 560);
	CheckBlock<160>(audio, track, timeline, *expanded, pos, 720);
	CheckBlock<48>(audio, track, timeline, *expanded, pos, 768);
	CHECK(pos == expanded->wave.size());
	CHECK(track.state() == AudioTrack::State::Ended);
	audio.frame(0, 0);
}

TEST_CASE("MIDILoop.reattack_ends_before_the_loop_when_the_old_note_off_is_missing")
{
	const auto font = SoundFont::Load(SoundFontTest::MakeFont());
	REQUIRE(font);
	for (const int32 controller : { 120, 123 })
	{
		CAPTURE(controller);
		MIDISequenceBuilder b;
		b.addEvent(0, { 0, 0x90, 60, 100 });
		b.addControlChange(0, { 96, controller, 0 });
		b.addEvent(0, { 240, 0x90, 60, 100 });
		b.addEvent(0, { 336, 0x80, 60, 10 });
		b.setEndTick(0, 960);
		const auto song = b.build();
		REQUIRE(song);
		const auto result = font->renderMIDI(*song, { .loop = MIDILoop::Expand({ 720, 840 }, 1) });
		REQUIRE(result);
		REQUIRE(result->wave.size() == 54'000);
		CHECK(0.1f < SoundFontTest::Peak(result->wave, 14'000, 16'000));
		CHECK(SoundFontTest::Peak(result->wave, 36'000, 48'000) == 0);
		const auto visible = result->timeline.notesAround(36'000, 0s, 250ms);
		CHECK(visible.begin() == visible.end());
	}
}

TEST_CASE("MIDILoop.natural_tail_storage_for_short_and_silent_scores")
{
	const auto font = SoundFont::Load(SoundFontTest::MakeFont({ { .regions = { { .mode = 0 } } } }));
	REQUIRE(font);
	MIDISequenceBuilder builder;
	const auto empty = builder.build();
	REQUIRE(empty);
	MIDIRenderResult dst;
	REQUIRE(font->renderMIDI(*empty, dst));
	CHECK(dst.wave.capacity() == 0);

	builder.addNote(0, { .durationTicks = 96 });
	const auto song = builder.build();
	REQUIRE(song);
	REQUIRE(font->renderMIDI(*song, dst, { .channels = { { .mute = true } } }));
	CHECK(dst.wave.size() == 4'800);
	CHECK(dst.wave.capacity() < (2 * dst.wave.size()));
	REQUIRE(font->renderMIDI(*song, dst));
	CHECK(dst.wave.size() == 4'800);
	CHECK(dst.wave.capacity() <= (2 * dst.wave.size()));
	REQUIRE(font->renderMIDI(*song, dst, { .loop = MIDILoop::Expand({ 0, 96 }, 2) }));
	CHECK(dst.wave.size() == 14'400);
	CHECK(dst.wave.capacity() <= (2 * dst.wave.size()));
	const auto capacity = dst.wave.capacity();
	REQUIRE(font->renderMIDI(*empty, dst));
	CHECK(dst.wave.empty());
	CHECK(dst.wave.capacity() == capacity);
}

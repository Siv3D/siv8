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

namespace
{
	using namespace SoundFontTest;
	using Kind = MIDIRenderDiagnostic::Kind;
	using Code = SoundFontErrorCode;

	uint64 Count(const MIDIRenderResult& result, const Kind kind)
	{
		uint64 count = 0;
		for (const auto& entry : result.diagnostics)
		{
			if (entry.kind == kind)
			{
				count += entry.count;
			}
		}
		return count;
	}

	MIDISequence Build(const MIDISequenceBuilder& builder)
	{
		auto result = builder.build();
		REQUIRE(result);
		return std::move(*result);
	}

	void CheckFailure(const auto& result, const Code code)
	{
		REQUIRE_FALSE(result);
		CHECK(result.error().code == code);
	}
}

TEST_CASE("SoundFont.MIDI_tempo_pedal_timeline_and_pcm_loop")
{
	const auto font = SoundFont::Load(MakeFont());
	REQUIRE(font);
	MIDISequenceBuilder builder;
	builder.setTempo(0, 120);
	builder.setTempo(480, 150);
	builder.addNote(0, { .durationTicks = 480 });
	builder.addControlChange(0, { 240, 64, 127 });
	builder.addControlChange(0, { 720, 64, 0 });
	builder.setEndTick(0, 960);
	const auto song = Build(builder);
	MIDIRenderOptions options{ .transpose = 2, .tail = SoundFontTail::Fixed(10ms), .sampleRate = 44100 };
	const auto source = font->renderMIDI(song, options);
	REQUIRE(source);
	CHECK(source->requestedNoteCount == 1);
	CHECK(source->scheduledNoteCount == 1);
	CHECK(source->scoreEndFrame == 39690);
	CHECK(source->timeline.frameAtTick(480) == 22050);
	CHECK(source->timeline.frameAtTick(720) == 30870);
	REQUIRE(source->wave.size() == 40131);
	CHECK(0.1f < Peak(source->wave, 29000, 30000));
	CHECK_FALSE(source->loopInfo);
	auto held = source->timeline.notesAround(29000, 1ms, 1ms);
	REQUIRE_FALSE(held.begin() == held.end());
	const auto note = *held.begin();
	CHECK(note.note.key == 60);
	CHECK(note.key == 62);
	CHECK(note.isPedalHeld());
	CHECK_FALSE(note.isKeyDown());

	const MIDITickRange section{ 240, 600 };
	const size_t a = 11025, b = 26460;
	options.loop = MIDILoop::ForPlayback(section);
	MIDIRenderResult dst;
	REQUIRE(font->renderMIDI(song, dst, options));
	CHECK(dst.wave == source->wave);
	CHECK(dst.loopInfo == (AudioLoopInfo{ a, b }));
	CHECK(Count(dst, Kind::LoopCrossing) == 1);
	for (const uint64 n : { 0, 1, 2, 7 })
	{
		options.loop = MIDILoop::Expand(section, n);
		REQUIRE(font->renderMIDI(song, dst, options));
		const size_t extra = (n * (b - a));
		CHECK_FALSE(dst.loopInfo);
		CHECK(dst.scheduledNoteCount == 1);
		CHECK(dst.scoreEndFrame == (source->scoreEndFrame + extra));
		CHECK(dst.timeline.scoreEndFrame() == dst.scoreEndFrame);
		CHECK(dst.timeline.frameAtTick(section.end) == (b + extra));
		REQUIRE(dst.wave.size() == (source->wave.size() + extra));
		CHECK(std::equal(source->wave.begin(), source->wave.begin() + b, dst.wave.begin()));
		for (size_t i = 0; i < n; ++i)
		{
			CHECK(std::equal(source->wave.begin() + a, source->wave.begin() + b, dst.wave.begin() + b + i * (b - a)));
		}
		CHECK(std::equal(source->wave.begin() + b, source->wave.end(), dst.wave.begin() + b + extra));
	}

	const auto previous = dst.wave.size();
	options.loop = MIDILoop::Expand(section, UINT64_MAX);
	CheckFailure(font->renderMIDI(song, dst, options), Code::OutputTooLarge);
	options.loop = MIDILoop::ForPlayback({ 10, 10 });
	CheckFailure(font->renderMIDI(song, dst, options), Code::InvalidLoop);
	CHECK(dst.wave.size() == previous);
	options.loop = none;
	options.tempoScale = 2.0;
	REQUIRE(font->renderMIDI(song, dst, options));
	CHECK(dst.scoreEndFrame == 19845);
	CHECK(dst.wave.size() == 20286);
}

TEST_CASE("SoundFont.MIDI_bank_policy_drums_and_overrides")
{
	const auto font = SoundFont::Load(MakeFont({ { "Solo", 3, 42 }, { "Drums", 128, 0 }, { "Default", 0, 0 } }));
	REQUIRE(font);
	MIDISequenceBuilder builder;
	builder.addControlChange(0, { 0, 0, 1 });
	builder.addProgramChange(0, { 0, 0 });
	builder.addNote(0, { .durationTicks = 100 });
	builder.addNote(0, { .durationTicks = 100, .key = 38, .channel = 9 });
	builder.addNote(0, { .durationTicks = 100, .channel = 1 });
	const auto song = Build(builder);
	MIDIRenderOptions options{ .transpose = -2, .bankMode = MIDIBankMode::MSBAndLSB,
		.channels = { { .channel = 1, .mute = true }, { .channel = 9, .transpose = 1 } } };
	auto result = font->renderMIDI(song, options);
	REQUIRE(result);
	CHECK(result->requestedNoteCount == 2);
	CHECK(result->scheduledNoteCount == 2);
	REQUIRE(result->diagnostics.size() == 1);
	CHECK(result->diagnostics.front().kind == Kind::SubstitutedPreset);
	CHECK(result->diagnostics.front().requested == SoundFontPreset::DrumKit());
	CHECK(result->diagnostics.front().selected == SoundFontPreset::GM(GMInstrument::Piano1));
	size_t seen = 0;
	for (const auto note : result->timeline.notesAround(0, 0s, 1s))
	{
		CHECK(note.key == ((note.note.channel == 9) ? 39 : 58));
		++seen;
	}
	CHECK(seen == 2);

	options.missingPreset = MIDIMissingPreset::Skip;
	result = font->renderMIDI(song, options);
	REQUIRE(result);
	CHECK(result->scheduledNoteCount == 1);
	CHECK(Count(*result, Kind::SkippedPreset) == 1);
	options.missingPreset = MIDIMissingPreset::Fail;
	CheckFailure(font->renderMIDI(song, options), Code::PresetNotFound);
	options.channels.push_back({ .preset = SoundFontPreset{ 3, 42 } });
	CHECK(font->renderMIDI(song, options));
	options.transpose = 100;
	CheckFailure(font->renderMIDI(song, options), Code::KeyOutOfRange);
	options.channels.push_back({ .channel = 1 });
	CheckFailure(font->renderMIDI(song, options), Code::InvalidArgument);
}

TEST_CASE("SoundFont.MIDI_missing_regions_and_repeated_key_ids")
{
	const auto font = SoundFont::Load(MakeFont({ { "Soft", 0, 0, { { 0, 127, 1, 80 } } } }));
	REQUIRE(font);
	MIDISequenceBuilder builder;
	builder.addEvent(0, { 0, 0x90, 60, 100 });
	builder.addEvent(0, { 48, 0x90, 60, 80 });
	builder.addEvent(0, { 96, 0x80, 60 });
	builder.addEvent(0, { 480, 0x80, 60 });
	const auto song = Build(builder);
	const auto result = font->renderMIDI(song);
	REQUIRE(result);
	CHECK(result->requestedNoteCount == 2);
	CHECK(result->scheduledNoteCount == 1);
	CHECK(Count(*result, Kind::NoMatchingRegion) == 1);
	REQUIRE(result->wave.size() >= 24000);
	CHECK(Peak(result->wave, 0, 2400) == 0);
	CHECK(0.1f < Peak(result->wave, 20000, 22500));
	CheckFailure(font->renderMIDI(song, { .missingPreset = MIDIMissingPreset::Fail }), Code::NoMatchingRegion);

	MIDISequenceBuilder missing;
	missing.addNote(0, { .durationTicks = 48 });
	const auto allMissing = Build(missing);
	CheckFailure(font->renderMIDI(allMissing), Code::NoRenderableNotes);
	const auto skipped = font->renderMIDI(allMissing, { .missingPreset = MIDIMissingPreset::Skip });
	REQUIRE(skipped);
	CHECK(skipped->scheduledNoteCount == 0);
	CHECK(skipped->wave.size() == 2400);
	const auto silent = font->renderMIDI(allMissing, { .channels = { { .mute = true } } });
	REQUIRE(silent);
	CHECK(silent->requestedNoteCount == 0);
	CHECK(silent->wave.size() == 2400);
}

TEST_CASE("SoundFont.MIDI_controller_gain_sostenuto_and_immediate_stop")
{
	const auto font = SoundFont::Load(MakeFont());
	REQUIRE(font);
	MIDISequenceBuilder builder;
	builder.addNote(0, { .durationTicks = 96 });
	builder.addControlChange(0, { 48, 66, 127 });
	builder.addControlChange(0, { 120, 7, 127 });
	builder.addControlChange(0, { 180, 11, 127 });
	builder.addControlChange(0, { 190, 91, 12 });
	builder.addControlChange(0, { 200, 91, 20 });
	builder.addControlChange(0, { 240, 120, 0 });
	builder.setEndTick(0, 360);
	const auto song = Build(builder);
	const auto base = font->renderMIDI(song);
	const auto reduced = font->renderMIDI(song, { .channels = { { .gain = 0.5 } } });
	REQUIRE(base);
	REQUIRE(reduced);
	REQUIRE(base->wave.size() == 18000);
	REQUIRE(reduced->wave.size() == 18000);
	REQUIRE(base->diagnostics.size() == 1);
	CHECK(Count(*base, Kind::IgnoredEvent) == 2);
	CHECK(base->diagnostics.front().firstTick == 190);
	for (const size_t start : { 1200, 6600, 9600 })
	{
		const auto peak = Peak(base->wave, start, start + 600);
		CHECK(0.1f < peak);
		CHECK(Peak(reduced->wave, start, start + 600) == Test::Approx(peak * 0.5));
	}
	CHECK(Peak(reduced->wave, 12000, 18000) == 0);
}

TEST_CASE("SoundFont.MIDI_pan_coarse_and_fine")
{
	const auto font = SoundFont::Load(MakeFont());
	REQUIRE(font);
	const auto check = [&](const double pan, const std::initializer_list<std::pair<int32, int32>> controls)
	{
		for (const bool live : { false, true })
		{
			CAPTURE(pan, live);
			MIDISequenceBuilder builder{ 24000 };
			builder.addNote(0, { .startTick = (live ? 0u : 48u), .durationTicks = 128 });
			uint64 tick = 36;
			for (const auto& [cc, value] : controls)
			{
				builder.addControlChange(0, { tick++, cc, value });
			}
			const auto result = font->renderMIDI(Build(builder), { .tail = SoundFontTail::None() });
			REQUIRE(result);
			REQUIRE(result->wave.size() >= 128);
			// The centre-panned fixture uses constant power. Check the first
			// affected frame on a held note, and a peak after a fresh note-on.
			const auto sample = result->wave[live ? (tick - 1) : 60];
			const double left = (sample.left * sample.left);
			const double right = (sample.right * sample.right);
			REQUIRE(0.01 < (left + right));
			CHECK((right / (left + right)) == Test::Approx(pan));
			if (pan == 0.0) CHECK(sample.right == 0.0f);
			if (pan == 0.5) CHECK(sample.left == sample.right);
			if (pan == 1.0) CHECK(sample.left == 0.0f);
		}
	};
	check(0.0, { { 10, 0 } });
	check(0.5, { { 10, 64 } });
	check(1.0, { { 10, 127 } });
	check(0.5 * 32.5 / 64, { { 10, 32 }, { 42, 64 } });
	check(0.5 + 0.5 * 0.5 / 63, { { 42, 64 } });
	check(1.0, { { 10, 127 }, { 42, 127 } });
	check(0.0, { { 42, 127 }, { 10, 0 } });
}

TEST_CASE("SoundFont.MIDI_unrelated_events_preserve_attack_vibrato_and_release")
{
	for (const int32 attack : { -12000, -11600 })
	{
		CAPTURE(attack);
		const auto font = SoundFont::Load(MakeFont({ { "Probe", 0, 0, { { .attackTimecents = attack } } } }));
		REQUIRE(font);
		MIDISequenceBuilder builder{ 24000 }; // One tick per frame at 120 BPM.
		builder.addControlChange(0, { 0, 1, 127 });
		builder.addNote(0, { .durationTicks = 480, .velocity = 127 });
		builder.setEndTick(0, 9600);
		const auto original = font->renderMIDI(Build(builder));
		REQUIRE(original);
		REQUIRE(original->wave.size() == 9600);
		if (attack == -11600)
		{
			// The 59-frame attack must rise within the first modulation block.
			const auto level = std::abs(original->wave[36].left);
			CHECK(0.15f < level);
			CHECK(level < 0.25f);
		}
		builder.addControlChange(0, { 50, 64, 0 });
		builder.addPitchBend(0, { 139, 0 });
		builder.addControlChange(0, { 540, 64, 0 });
		const auto repeated = font->renderMIDI(Build(builder));
		REQUIRE(repeated);
		CHECK(repeated->wave == original->wave);

		// The other channel changes state and starts a silent voice at a
		// different offset. Its event boundaries must not move the first LFO.
		builder.addControlChange(0, { 14, 7, 0, 1 });
		builder.addNote(0, { .startTick = 19, .durationTicks = 709, .channel = 1 });
		builder.addPitchBend(0, { 257, 4096, 1 });
		const auto split = font->renderMIDI(Build(builder));
		REQUIRE(split);
		CHECK(split->wave == original->wave);

		builder.addPitchBend(0, { 267, 4096 });
		const auto bent = font->renderMIDI(Build(builder));
		REQUIRE(bent);
		REQUIRE(bent->wave.size() == original->wave.size());
		CHECK(std::equal(bent->wave.begin(), bent->wave.begin() + 268, original->wave.begin()));
		CHECK(bent->wave[268] != original->wave[268]);
	}
}

TEST_CASE("SoundFont.MIDI_RPN_and_vibrato")
{
	const auto font = SoundFont::Load(MakeFont());
	REQUIRE(font);
	MIDISequenceBuilder builder;
	// Set pitch bend sensitivity to 12.50, fine tuning to +25 cents and
	// coarse tuning to +1 semitone. The data bytes must not leak across RPNs.
	for (const auto& [cc, value] : std::array<std::pair<int32, int32>, 10>{
		{ { 101, 0 }, { 100, 0 }, { 6, 12 }, { 38, 50 }, { 100, 1 }, { 6, 80 },
			{ 100, 2 }, { 6, 65 }, { 99, 7 }, { 6, 72 } } })
	{
		builder.addControlChange(0, { 0, cc, value });
	}
	builder.addNote(0, { .durationTicks = 480 });
	const auto expected = font->renderNote(60, 500ms, { .tuningCents = 125, .tail = SoundFontTail::None() });
	const auto tuned = font->renderMIDI(Build(builder), { .tail = SoundFontTail::None() });
	REQUIRE(expected);
	REQUIRE(tuned);
	CHECK(tuned->wave == expected->wave);
	builder.addControlChange(0, { 240, 1, 127 });
	const auto vibrato = font->renderMIDI(Build(builder), { .tail = SoundFontTail::None() });
	REQUIRE(vibrato);
	REQUIRE(vibrato->wave.size() == 24000);
	CHECK(std::equal(vibrato->wave.begin(), vibrato->wave.begin() + 12000, tuned->wave.begin()));
	CHECK_FALSE(std::equal(vibrato->wave.begin() + 12000, vibrato->wave.end(), tuned->wave.begin() + 12000));
}

TEST_CASE("SoundFont.MIDI_one_frame_loop_and_rounded_away_range")
{
	const auto font = SoundFont::Load(MakeFont());
	REQUIRE(font);
	MIDISequenceBuilder builder{ 24000 };
	builder.addNote(0, { .durationTicks = 128 });
	const auto song = Build(builder);
	const auto original = font->renderMIDI(song, { .tail = SoundFontTail::None() });
	const auto loop = font->renderMIDI(song, { .loop = MIDILoop::Expand({ 12, 13 }, 31), .tail = SoundFontTail::None() });
	REQUIRE(original);
	REQUIRE(loop);
	REQUIRE(original->wave.size() == 128);
	REQUIRE(loop->wave.size() == 159);
	CHECK(std::all_of(loop->wave.begin() + 12, loop->wave.begin() + 44,
		[&](const auto sample) { return (sample == original->wave[12]); }));
	CheckFailure(font->renderMIDI(song, { .loop = MIDILoop::ForPlayback({ 0, 1 }), .sampleRate = 8000 }), Code::InvalidLoop);
}

TEST_CASE("SoundFont.MIDI_voice_limit_does_not_drop_layers")
{
	const auto font = SoundFont::Load(MakeFont({ { "Many", 0, 0, std::vector<Region>(4097) } }));
	REQUIRE(font);
	MIDISequenceBuilder builder;
	builder.addNote(0, { .durationTicks = 48 });
	MIDIRenderResult dst;
	dst.wave.resize(10);
	dst.scheduledNoteCount = 1;
	CheckFailure(font->renderMIDI(Build(builder), dst), Code::ResourceLimit);
	CHECK(dst.wave.isEmpty());
	CHECK(dst.scheduledNoteCount == 0);
	CHECK(dst.timeline.sampleRate() == 0);
}

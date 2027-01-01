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
# include <future>

namespace
{
	using namespace SoundFontTest;
	using Code = SoundFontErrorCode;

	void CheckFailure(const auto& result, const Code code)
	{
		REQUIRE_FALSE(result);
		CHECK(result.error().code == code);
	}
}

TEST_CASE("SoundFont.default_bank")
{
	const auto font = SoundFont::LoadDefault();
	REQUIRE(font);
	for (int32 program = 0; program < 128; ++program)
	{
		CAPTURE(program);
		CHECK(font->hasPreset({ 0, program }));
	}
	CHECK(font->hasMatchingRegion(SoundFontPreset::DrumKit(), 36, 100));

	const auto piano = font->renderNote(GMInstrument::Piano1, 60, 100ms, { .tail = SoundFontTail::None() });
	REQUIRE(piano);
	CHECK(0 < Peak(piano->wave, 0, piano->wave.size()));

	MIDISequenceBuilder builder;
	builder.addNote(0, { .durationTicks = 96, .key = 60 });
	const auto song = builder.build();
	REQUIRE(song);
	const auto music = font->renderMIDI(*song, { .tail = SoundFontTail::None() });
	REQUIRE(music);
	CHECK(music->wave == piano->wave);
}

TEST_CASE("SoundFont.presets_regions_and_diagnostics")
{
	auto source = MakeFont({
		{ "Solo", 3, 42, { { 60, 60, 0, 63 }, { 60, 60, 80, 127 }, { 62, 62 } } },
		{ "Solo", 0, 1 }, { "Shadow", 3, 42 }, { "Missing", 4, 1, {} }, { "Hidden", 4, 1 },
		{ "Invalid", 129, 0 }, { "Kit", 128, 0 },
	}, true);
	MemoryReader reader{ source.data(), source.size() };
	const auto font = SoundFont::Load(reader);
	REQUIRE(font);
	CHECK(reader.getPos() == reader.size());
	source.clear();

	const SoundFontPreset solo{ 3, 42 };
	const auto list = font->presets();
	REQUIRE(list.size() == 3);
	CHECK(list[0].preset == SoundFontPreset::GM(GMInstrument::Piano2));
	CHECK(list[1].preset == solo);
	CHECK(list[1].name == U"Solo");
	CHECK(list[2].preset == SoundFontPreset::DrumKit());
	CHECK(font->findPreset(U"Kit") == SoundFontPreset::DrumKit());
	CheckFailure(font->findPreset(U"Solo"), Code::AmbiguousPresetName);
	CheckFailure(font->findPreset(U"Shadow"), Code::PresetNotFound);
	CheckFailure(font->findPreset(U""), Code::PresetNotFound);
	CHECK_FALSE(font->hasPreset({ 4, 1 }));
	CHECK_FALSE(font->hasPreset({ 129, 0 }));
	CHECK(font->hasMatchingRegion(solo, 60, 63));
	CHECK_FALSE(font->hasMatchingRegion(solo, 60, 64));
	CHECK(font->hasMatchingRegion(solo, 60, 80));
	CHECK_FALSE(font->hasMatchingRegion(solo, 60, 0));
	CHECK_FALSE(font->hasMatchingRegion(solo, 61, 100));
	CHECK_FALSE(font->hasMatchingRegion(solo, -1, 100));
	CheckFailure(font->renderNote(60, 50ms), Code::PresetRequired);
	CheckFailure(font->renderNote(solo, 60, 50ms, { .velocity = 70 }), Code::NoMatchingRegion);
	CHECK(font->renderNote(solo, 62, 50ms));

	using Kind = SoundFontDiagnostic::Kind;
	const auto diagnostics = font->diagnostics();
	REQUIRE(diagnostics.size() == 5);
	CHECK(diagnostics[0].kind == Kind::UnsupportedModulator);
	CHECK(diagnostics[0].count == 1);
	CHECK(diagnostics[1].kind == Kind::ShadowedPreset);
	CHECK(diagnostics[1].headerIndex == 2u);
	CHECK(diagnostics[2].kind == Kind::UnplayablePreset);
	CHECK(diagnostics[2].headerIndex == 3u);
	CHECK(diagnostics[3].kind == Kind::ShadowedPreset);
	CHECK(diagnostics[3].headerIndex == 4u);
	CHECK(diagnostics[4].headerIndex == 5u);
}

TEST_CASE("SoundFont.sample_pitch_and_instrument_overrides")
{
	const auto render = [](const Region& region, const int32 pitch, const int32 key = 60, const int32 velocity = 127)
	{
		const auto font = SoundFont::Load(MakeFont({ { "Probe", 0, 0, { region } } }, false, pitch));
		REQUIRE(font);
		if ((127 < pitch) && (pitch < 255))
		{
			REQUIRE(font->diagnostics().size() == 1);
			CHECK(font->diagnostics().front().kind == SoundFontDiagnostic::Kind::InvalidOriginalPitch);
		}
		else
		{
			CHECK(font->diagnostics().empty());
		}
		auto note = font->renderNote(key, 20ms, { .velocity = velocity });
		REQUIRE(note);
		CHECK_FALSE(note->tailLimited);
		return std::move(note->wave);
	};

	const auto reference = render({}, 60);
	CHECK(render({}, 255) == reference);
	CHECK(render({}, 128) == reference);
	CHECK(render({}, 254) == reference);
	CHECK(render({ .rootKey = 72 }, 255, 72) == reference);
	CHECK(render({ .rootKey = 72 }, 60, 72) == reference);

	const Region zone{ .firstKey = 60, .lastKey = 60, .low = 110, .fixedKey = 72, .fixedVelocity = 10 };
	const auto fixed = render(zone, 60);
	CHECK(fixed == render({}, 60, 72, 10));
	CHECK_FALSE(fixed == reference);
	CHECK(render({ .fixedKey = 0 }, 60) == render({}, 60, 0));
	const auto silent = render({ .fixedVelocity = 0 }, 60);
	CHECK(Peak(silent, 0, silent.size()) == 0.0f);
}

TEST_CASE("SoundFont.initial_attenuation_in_centibels")
{
	const auto peak = [](const std::vector<Region>& regions, const Optional<SoundFontAttenuation> mode = none)
	{
		const auto bytes = MakeFont({ { "Layers", 0, 0, regions } });
		MemoryReader reader{ bytes.data(), bytes.size() };
		const auto font = mode ? SoundFont::Load(reader, *mode) : SoundFont::Load(bytes);
		REQUIRE(font);
		const auto note = font->renderNote(60, 50ms, { .velocity = 127, .tail = SoundFontTail::None() });
		REQUIRE(note);
		return Peak(note->wave, 1000, 2000);
	};
	const float reference = peak({ {} });
	REQUIRE(reference > 0);
	for (const int32 cb : { 0, 60, 600, 1440 })
	{
		const Region layer{ .attenuation = cb };
		const double hardware = std::pow(10.0, (-cb / 500.0));
		const double specified = std::pow(10.0, (-cb / 200.0));
		CHECK((peak({ layer }) / reference) == Test::Approx(hardware));
		CHECK((peak({ layer }, SoundFontAttenuation::EMU) / reference) == Test::Approx(hardware));
		CHECK((peak({ layer }, SoundFontAttenuation::SF2) / reference / specified) == Test::Approx(1.0));
		CHECK((peak({ {}, layer }) / reference) == Test::Approx(1.0 + hardware));
		CHECK((peak({ {}, layer }, SoundFontAttenuation::SF2) / reference) == Test::Approx(1.0 + specified));
	}
}

TEST_CASE("SoundFont.input_checks")
{
	auto bytes = MakeFont();
	auto change = [&](const std::string_view tag, const size_t offset, const Byte value)
	{
		const auto id = std::as_bytes(std::span{ tag.data(), tag.size() });
		const auto found = std::search(bytes.begin(), bytes.end(), id.begin(), id.end());
		REQUIRE(found != bytes.end());
		found[8 + offset] = value;
	};

	SECTION("truncated RIFF")
	{
		bytes.pop_back();
	}
	SECTION("unsupported sound bank")
	{
		bytes[8] = Byte{ 'D' };
		CheckFailure(SoundFont::Load(bytes), Code::UnsupportedFormat);
	}
	SECTION("terminal instrument referenced")
	{
		change("pgen", 2, Byte{ 1 });
	}
	SECTION("terminal sample referenced")
	{
		change("igen", (5 * 4 + 2), Byte{ 1 });
	}
	SECTION("sample outside PCM")
	{
		change("shdr", 26, Byte{ 1 });
	}
	SECTION("loop outside sample")
	{
		change("shdr", 33, Byte{ 10 });
	}
	SECTION("no usable preset")
	{
		bytes = MakeFont({ { "Empty", 0, 0, {} } });
		CheckFailure(SoundFont::Load(bytes), Code::NoUsablePreset);
	}
	CHECK_FALSE(SoundFont::Load(bytes));
}

TEST_CASE("SoundFont.render_note_non_gm_and_tails")
{
	const auto font = SoundFont::Load(MakeFont({ { "Solo", 3, 42 } }));
	REQUIRE(font);
	const SoundFontPreset solo{ 3, 42 };
	CheckFailure(font->renderNote(GMInstrument::Piano1, 60, 10ms), Code::PresetNotFound);
	const auto note = font->renderNote(60, 5ms, { .tail = SoundFontTail::Fixed(5ms), .sampleRate = 44100 });
	REQUIRE(note);
	CHECK(note->wave.sampleRate() == 44100);
	CHECK(note->keyUpFrame == 221);
	CHECK(note->wave.size() == 441);
	CHECK_FALSE(note->tailLimited);

	SoundFontNoteResult dst;
	REQUIRE(font->renderNote(solo, 60, 100ms, dst, { .tail = SoundFontTail::Natural(20ms) }));
	CHECK(dst.keyUpFrame == 4800);
	REQUIRE(dst.wave.size() == 5760);
	CHECK(dst.tailLimited);
	const float peak = Peak(dst.wave, 3000, 4800);
	CHECK(0.1f < peak);
	const auto storage = dst.wave.data();
	REQUIRE(font->renderNote(60, 100ms, dst, { .gain = 0.5, .pan = 0.5, .tail = SoundFontTail::None() }));
	CHECK(dst.wave.data() == storage);
	REQUIRE(dst.wave.size() == 4800);
	CHECK_FALSE(dst.tailLimited);
	CHECK(Peak(dst.wave, 3000, 4800) == Test::Approx(peak * 0.25));
	CHECK(dst.wave[3012].right == Test::Approx(dst.wave[3012].left * 2));

	REQUIRE(font->renderNote(60, 100ms, dst));
	CHECK_FALSE(dst.tailLimited);
	CHECK(dst.keyUpFrame < dst.wave.size());
	CHECK(((dst.wave.size() - dst.keyUpFrame) % 64) == 0);
	const auto shortFont = SoundFont::Load(MakeFont({ { "Short", 0, 0, { { .mode = 0 } } } }));
	REQUIRE(shortFont);
	REQUIRE(shortFont->renderNote(60, 100ms, dst));
	CHECK(dst.wave.size() == dst.keyUpFrame);
	CHECK(Peak(dst.wave, 2000, 4800) == 0);
}

TEST_CASE("SoundFont.note_preflight_and_output_limit")
{
	const auto font = SoundFont::Load(MakeFont());
	REQUIRE(font);
	SoundFontNoteResult dst;
	REQUIRE(font->renderNote(GMInstrument::Piano1, 60, 5ms, dst, { .tail = SoundFontTail::None() }));
	const auto original = dst.wave;
	CheckFailure(font->renderNote(128, 1ms, dst), Code::KeyOutOfRange);
	CHECK_FALSE(font->renderNote(60, 1ms, dst, { .velocity = 0 }));
	CHECK_FALSE(font->renderNote(60, 1ms, dst, { .velocity = 128 }));
	CHECK_FALSE(font->renderNote(60, 1ms, dst, { .tuningCents = 1201 }));
	CHECK_FALSE(font->renderNote(60, 1ms, dst, { .gain = -1 }));
	CHECK_FALSE(font->renderNote(60, 1ms, dst, { .pan = std::numeric_limits<double>::quiet_NaN() }));
	CHECK_FALSE(font->renderNote(60, 1ms, dst, { .tail = SoundFontTail::Fixed(-1s) }));
	CHECK_FALSE(font->renderNote(60, 1us, dst));
	CheckFailure(font->renderNote(60, 1ms, dst, { .sampleRate = 7999 }), Code::UnsupportedSampleRate);
	CheckFailure(font->renderNote(60, 1ms, dst, { .maxOutputBytes = 384 }), Code::OutputTooLarge);
	CHECK(dst.wave == original);
	CHECK(dst.keyUpFrame == 240);
	REQUIRE(font->renderNote(60, 1ms, dst, { .gain = 0, .tail = SoundFontTail::None(), .maxOutputBytes = 384 }));
	CHECK(dst.wave.size() == 48);
	CHECK(Peak(dst.wave, 0, dst.wave.size()) == 0);
}

TEST_CASE("SoundFont.shared_bank_independent_voices")
{
	const auto font = SoundFont::Load(MakeFont());
	REQUIRE(font);
	const auto reference = font->renderNote(60, 100ms, { .tuningCents = 1200, .tail = SoundFontTail::None() });
	REQUIRE(reference);
	REQUIRE(reference->wave.size() == 4800);
	// An octave above the 1 kHz fixture gives 100 periods in 50 ms. The
	// SF2 low-pass filter shifts the phase, so measure successive crossings.
	const auto& wave = reference->wave;
	int32 rising = 0;
	for (size_t i = 1'206; i < 3'606; ++i)
	{
		rising += ((wave[i - 1].left <= 0) && (0 < wave[i].left));
	}
	CHECK(rising == 100);
	CHECK(0.1f < Peak(wave, 1'206, 3'606));
	auto parallel = std::async(std::launch::async, [copy = *font]
	{
		return copy.renderNote(60, 100ms, { .tuningCents = 1200, .tail = SoundFontTail::None() });
	});
	CHECK(font->renderNote(62, 200ms, { .sampleRate = 192000 }));
	const auto result = parallel.get();
	REQUIRE(result);
	CHECK(result->wave == reference->wave);
}

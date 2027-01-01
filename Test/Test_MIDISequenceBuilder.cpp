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
# include <algorithm>
# include <limits>

namespace
{
	using Code = MIDIErrorCode;

	static_assert(std::is_nothrow_move_constructible_v<MIDISequenceBuilder>);
	static_assert(std::is_nothrow_move_assignable_v<MIDISequenceBuilder>);
	static_assert(not std::is_copy_constructible_v<MIDISequenceBuilder>);

	MIDIError CheckError(const MIDISequenceBuilder& builder, const Code code)
	{
		const auto result = builder.build();
		REQUIRE_FALSE(result);
		CHECK(result.error().code == code);
		CHECK_FALSE(result.error().message.isEmpty());
		return result.error();
	}

	MIDIEvent GetEvent(const MIDISequence& song, const uint32 track, const uint32 index)
	{
		const auto view = song.event({ track, index });
		REQUIRE(view);
		return view->event;
	}

	bool HasDiagnostic(const MIDISequence& song, const MIDIDiagnostic::Kind kind)
	{
		return std::ranges::any_of(song.diagnostics(), [kind](const auto& d) { return (d.kind == kind); });
	}
}

TEST_CASE("MIDISequenceBuilder.compose_snapshot_edit_and_round_trip")
{
	MIDISequenceBuilder builder;
	CHECK(builder.trackCount() == 1);
	const uint32 track = builder.addTrack(U"鍵盤");
	CHECK(track == 1);
	CHECK(builder.addTrack() == 2);
	builder.setTempo(0, 120.0);
	builder.setTempo(480, 150.0);
	builder.setTimeSignature(0, 4, 4);
	builder.addProgramChange(track, { .program = 42 });
	builder.addControlChange(track, { .tick = 240, .controller = 64, .value = 127 });
	builder.addNote(track, { .durationTicks = 480, .offVelocity = 27 });
	builder.addControlChange(track, { .tick = 720, .controller = 64 });
	builder.setEndTick(track, 960);

	const auto original = builder.build();
	REQUIRE(original);
	CHECK(original->format() == MIDIFileFormat::Format1);
	CHECK(original->ticksPerQuarterNote() == 480);
	REQUIRE(original->tracks().size() == 3);
	CHECK(original->tracks()[0].endTick == 480);
	CHECK(original->tracks()[1].name == U"鍵盤");
	CHECK(original->tracks()[2].endTick == 0);
	CHECK(original->duration().count() == Test::Approx(0.9));
	REQUIRE(original->notes().size() == 1);
	const auto& note = original->notes().front();
	CHECK(note.key == 60);
	CHECK(note.velocity == 100);
	CHECK(note.program == 42);
	CHECK(note.offVelocity == 27);
	CHECK(note.keyUpTick == 480);
	CHECK(note.holdEndTick == 720);

	builder.addMarker(track, 720, U"離す");
	const auto marked = std::move(builder).build();
	REQUIRE(marked);
	CHECK(original->markers().empty());
	REQUIRE(marked->markers().size() == 1);
	CHECK(marked->markers()[0].text == U"離す");

	auto edit = marked->toBuilder();
	CHECK(edit.trackCount() == 3);
	auto attack = GetEvent(*marked, track, note.onEvent.index);
	attack.data2 = 85;
	edit.replaceEvent(note.onEvent, attack);
	const auto changed = edit.build();
	REQUIRE(changed);
	CHECK(note.velocity == 100);
	REQUIRE(changed->notes().size() == 1);
	CHECK(changed->notes()[0].velocity == 85);

	const auto bytes = changed->encode();
	REQUIRE(bytes);
	const auto restored = MIDISequence::Load(bytes->subspan(0));
	REQUIRE(restored);
	CHECK(restored->endTick() == 960);
	REQUIRE(restored->tracks().size() == 3);
	CHECK(restored->tracks()[1].name == U"鍵盤");
	REQUIRE(restored->notes().size() == 1);
	CHECK(restored->notes()[0].velocity == 85);
	CHECK(restored->notes()[0].keyUpTick == 480);
	CHECK(restored->notes()[0].holdEndTick == 720);
	CHECK(restored->timeAtTick(720).count() == Test::Approx(0.7));
	REQUIRE(restored->markers().size() == 1);
	CHECK(restored->markers()[0].text == U"離す");
}

TEST_CASE("MIDISequenceBuilder.format0_ranges_and_channel_bytes")
{
	MIDISequenceBuilder builder{ 32'767, MIDIFileFormat::Format0 };
	builder.addControlChange(0, { .controller = 0, .value = 127, .channel = 15 });
	builder.addControlChange(0, { .controller = 32, .value = 17, .channel = 15 });
	builder.addProgramChange(0, { .program = 127, .channel = 15 });
	builder.addPitchBend(0, { .value = -8192, .channel = 15 });
	builder.addPitchBend(0, { .value = 0, .channel = 15 });
	builder.addPitchBend(0, { .value = 8191, .channel = 15 });
	builder.addNote(0, { .durationTicks = 1, .key = 127, .velocity = 1, .channel = 15, .offVelocity = 127 });

	const auto song = builder.build();
	REQUIRE(song);
	CHECK(song->format() == MIDIFileFormat::Format0);
	CHECK(song->ticksPerQuarterNote() == 32'767);
	CHECK(song->endTick() == 1);
	REQUIRE(song->notes().size() == 1);
	const auto& note = song->notes()[0];
	CHECK(note.bankMSB == 127);
	CHECK(note.bankLSB == 17);
	CHECK(note.program == 127);
	CHECK(note.channel == 15);
	CHECK(note.key == 127);
	CHECK(note.velocity == 1);
	CHECK(note.offVelocity == 127);
	for (uint32 i = 0; i < 3; ++i)
	{
		const auto bend = GetEvent(*song, 0, (3 + i));
		CHECK(bend.status == 0xEF);
		constexpr int32 Values[]{ 0, 8192, 16'383 };
		CHECK((bend.data1 | (bend.data2 << 7)) == Values[i]);
	}

	CHECK(builder.addTrack() == UINT32_MAX);
	CheckError(builder, Code::InvalidTrack);
}

TEST_CASE("MIDISequenceBuilder.replace_last_conductor_meta_and_preserve_extensions")
{
	MIDISequenceBuilder builder;
	builder.setTempo(5, 100.0);
	uint8 tempo[]{ 0x07, 0xA1, 0x20, 0xDD };
	uint8 signature[]{ 4, 2, 19, 7, 0xEE };
	builder.addEvent(0, { 5, 0xFF, 0x51, 0, std::as_bytes(std::span{ tempo }) });
	builder.addEvent(0, { 5, 0xFF, 0x58, 0, std::as_bytes(std::span{ signature }) });
	tempo[3] = 0;
	signature[4] = 0;
	builder.addMarker(0, 5, U"A");
	builder.setTempo(5, 120.0);
	builder.setTempo(5, 150.0);
	builder.setTimeSignature(5, 7, 8);
	builder.setTimeSignature(0, 3, 4);
	builder.setTempo(6, 123.0);

	const auto song = builder.build();
	REQUIRE(song);
	REQUIRE(song->tempoChanges().size() == 3);
	CHECK(song->tempoChanges()[0].microsecondsPerQuarter == 600'000);
	CHECK(song->tempoChanges()[1].microsecondsPerQuarter == 400'000);
	CHECK(song->tempoChanges()[2].microsecondsPerQuarter == 487'805);
	REQUIRE(song->timeSignatures().size() == 2);
	CHECK(song->timeSignatures()[1].numerator == 7);
	CHECK(song->timeSignatures()[1].denominatorPower == 3);
	const uint8 defaults[]{ 3, 2, 24, 8 };
	const uint8 changedTempo[]{ 0x06, 0x1A, 0x80, 0xDD };
	const uint8 changedSignature[]{ 7, 3, 19, 7, 0xEE };
	CHECK(std::ranges::equal(GetEvent(*song, 0, 0).payload, std::as_bytes(std::span{ defaults })));
	CHECK(std::ranges::equal(GetEvent(*song, 0, 2).payload, std::as_bytes(std::span{ changedTempo })));
	CHECK(std::ranges::equal(GetEvent(*song, 0, 3).payload, std::as_bytes(std::span{ changedSignature })));
	CHECK(GetEvent(*song, 0, 4).data1 == 6);

	auto edit = song->toBuilder();
	edit.setTempo(5, 160.0);
	edit.removeEvent(song->tempoChanges()[1].source);
	edit.setTempo(5, 120.0);
	const auto result = edit.build();
	REQUIRE(result);
	REQUIRE(result->tempoChanges().size() == 2);
	CHECK(result->tempoChanges()[0].microsecondsPerQuarter == 500'000);
	CHECK(song->tempoChanges()[0].microsecondsPerQuarter == 600'000);
}

TEST_CASE("MIDISequenceBuilder.conductor_index_tracks_replacements_and_duplicate_slots")
{
	const uint8 tempo[]{ 0x07, 0xA1, 0x20 };
	const uint8 signature[]{ 4, 2, 24, 8 };
	const auto tempoBytes = std::as_bytes(std::span{ tempo });
	MIDISequenceBuilder builder;
	builder.setTempo(0, 90);
	builder.addEvent(0, { 10, 0xFF, 0x51, 0, tempoBytes });
	builder.addEvent(0, { 10, 0xFF, 0x51, 0, tempoBytes });
	builder.setTempo(10, 150);
	const auto source = builder.build();
	REQUIRE(source);

	auto edit = source->toBuilder();
	edit.setTempo(10, 120);
	edit.replaceEvent({ 0, 0 }, { 10, 0xFF, 0x51, 0, tempoBytes });
	edit.setTempo(0, 60);
	edit.setTempo(10, 100);
	const auto changed = edit.build();
	REQUIRE(changed);
	REQUIRE(changed->tempoChanges().size() == 4);
	CHECK(changed->tempoChanges()[0].microsecondsPerQuarter == 1'000'000);
	CHECK(changed->tempoChanges()[1].microsecondsPerQuarter == 500'000);
	CHECK(changed->tempoChanges()[2].microsecondsPerQuarter == 500'000);
	CHECK(changed->tempoChanges()[3].microsecondsPerQuarter == 600'000);

	edit.replaceEvent({ 0, 2 }, { 10, 0xFF, 0x58, 0, std::as_bytes(std::span{ signature }) });
	edit.removeEvent({ 0, 1 });
	edit.setTimeSignature(10, 3, 4);
	edit.setTempo(10, 150);
	const auto result = std::move(edit).build();
	REQUIRE(result);
	REQUIRE(result->tempoChanges().size() == 2);
	CHECK(result->tempoChanges()[1].microsecondsPerQuarter == 400'000);
	REQUIRE(result->timeSignatures().size() == 1);
	CHECK(result->timeSignatures()[0].numerator == 3);
}

TEST_CASE("MIDISequenceBuilder.original_ids_reordering_and_end_ticks")
{
	MIDISequenceBuilder builder;
	builder.addMarker(0, 0, U"one");
	builder.addMarker(0, 10, U"two");
	builder.addMarker(0, 20, U"three");
	builder.setEndTick(0, 80);
	const auto source = builder.build();
	REQUIRE(source);

	auto edit = source->toBuilder();
	edit.removeEvent({ 0, 0 });
	uint8 name[]{ 'X' };
	edit.replaceEvent({ 0, 2 }, { 5, 0xFF, 6, 0, std::as_bytes(std::span{ name }) });
	name[0] = 'Y';
	const auto first = edit.build();
	REQUIRE(first);
	CHECK(first->endTick() == 80);
	REQUIRE(first->markers().size() == 2);
	CHECK(first->markers()[0].text == U"X");
	CHECK(first->markers()[1].text == U"two");

	edit.removeEvent({ 0, 1 });
	edit.addNote(0, { .startTick = 48, .durationTicks = 48 });
	const auto extended = edit.build();
	REQUIRE(extended);
	CHECK(extended->endTick() == 96);
	REQUIRE(extended->markers().size() == 1);
	CHECK(extended->markers()[0].text == U"X");
	edit.setEndTick(0, 95);
	CHECK(CheckError(edit, Code::InvalidEnd).operation == 4);
	CHECK_FALSE(edit.inputError());
	edit.setEndTick(0, 96);
	REQUIRE(edit.build());

	auto shorter = source->toBuilder();
	shorter.setEndTick(0, 30);
	const auto reduced = shorter.build();
	REQUIRE(reduced);
	CHECK(reduced->endTick() == 30);
	CHECK(source->endTick() == 80);

	auto removed = source->toBuilder();
	removed.removeEvent({ 0, 0 });
	removed.replaceEvent({ 0, 0 }, { 0, 0x90, 60, 1 });
	const auto missing = CheckError(removed, Code::InvalidEvent);
	CHECK_FALSE(missing.event);
	CHECK(missing.originalEvent == (MIDIEventID{ 0, 0 }));
	CHECK(missing.operation == 1);
	removed.clearInputError();
	removed.replaceEvent({ 0, 1 }, { 4, 0x90, 60, 256 });
	const auto invalid = CheckError(removed, Code::InvalidData);
	CHECK_FALSE(invalid.event);
	CHECK(invalid.originalEvent == (MIDIEventID{ 0, 1 }));
	CHECK(invalid.operation == 2);
	removed.clearInputError();
	const auto recovered = removed.build();
	REQUIRE(recovered);
	CHECK(recovered->markers().size() == 2);
	auto appended = source->toBuilder();
	appended.addMarker(0, 0, U"new");
	appended.removeEvent({ 0, 3 });
	CHECK(CheckError(appended, Code::InvalidEvent).originalEvent == (MIDIEventID{ 0, 3 }));
}

TEST_CASE("MIDISequenceBuilder.opaque_chunks_and_end_payload_survive_edits")
{
	const uint8 file[]{
		'M', 'T', 'h', 'd', 0, 0, 0, 7, 0, 0, 0, 1, 1, 0xE0, 0xCC,
		'T', 'e', 's', 't', 0, 0, 0, 2, 0xCA, 0xFE,
		'M', 'T', 'r', 'k', 0, 0, 0, 10, 0, 0xFF, 6, 1, 'A', 12, 0xFF, 0x2F, 1, 0x55
	};
	const auto source = MIDISequence::Load(std::as_bytes(std::span{ file }));
	REQUIRE(source);
	auto edit = source->toBuilder();
	const auto unchanged = edit.build();
	REQUIRE(unchanged);
	CHECK_FALSE(HasDiagnostic(*unchanged, MIDIDiagnostic::Kind::OpaqueChunkAfterEdit));
	const uint8 replacement[]{ 'B' };
	edit.replaceEvent({ 0, 0 }, { 0, 0xFF, 6, 0, std::as_bytes(std::span{ replacement }) });
	const auto changed = edit.build();
	REQUIRE(changed);
	CHECK(HasDiagnostic(*changed, MIDIDiagnostic::Kind::OpaqueChunkAfterEdit));
	const auto encoded = changed->encode();
	REQUIRE(encoded);
	auto expected = std::to_array(file);
	expected[expected.size() - 6] = 'B';
	CHECK(std::ranges::equal(encoded->subspan(0), std::as_bytes(std::span{ expected })));
}

TEST_CASE("MIDISequenceBuilder.adjacent_notes_only_reorder_their_own_slots")
{
	MIDISequenceBuilder builder;
	builder.addNote(0, { 12, 12, 60, 101 });
	builder.addNote(0, { 12, 12, 61 });
	builder.addNote(0, { 12, 12, 60, 100, 1 });
	builder.addNote(0, { 0, 12, 60, 100, 0, 44 });
	const auto song = builder.build();
	REQUIRE(song);
	REQUIRE(song->notes().size() == 4);
	CHECK(song->notes()[0].offVelocity == 44);
	CHECK(song->notes()[0].offEvent == (MIDIEventID{ 0, 1 }));
	CHECK(song->notes()[1].key == 61);
	CHECK(song->notes()[2].channel == 1);
	CHECK(song->notes()[3].velocity == 101);
	CHECK(song->notes()[3].onEvent == (MIDIEventID{ 0, 4 }));
	CHECK_FALSE(HasDiagnostic(*song, MIDIDiagnostic::Kind::OverlappingKey));

	MIDISequenceBuilder conflict;
	conflict.addNote(0, { 12, 12 });
	conflict.addControlChange(0, { 12, 64, 127 });
	conflict.addNote(0, { 0, 12 });
	const auto error = CheckError(conflict, Code::OrderConflict);
	CHECK(error.track == 0u);
	CHECK(error.tick == 12);
	CHECK_FALSE(error.event);
	CHECK(error.operation == 2);

	MIDISequenceBuilder explicitOrder;
	explicitOrder.addNote(0, { 0, 12 });
	explicitOrder.addControlChange(0, { 12, 64, 127 });
	explicitOrder.addNote(0, { 12, 12 });
	explicitOrder.addControlChange(0, { 36, 64, 0 });
	const auto ordered = explicitOrder.build();
	REQUIRE(ordered);
	REQUIRE(ordered->notes().size() == 2);
	CHECK(ordered->notes()[0].holdEndTick == 12);
	CHECK(ordered->notes()[1].holdEndTick == 36);
}

TEST_CASE("MIDISequenceBuilder.simultaneous_releases_follow_attack_order")
{
	const MIDINoteInput early{ 0, 480, 60, 100, 0, 70 };
	const MIDINoteInput late{ 240, 240, 60, 100, 0, 90 };
	for (const bool reverse : { false, true })
	{
		MIDISequenceBuilder builder;
		builder.addNote(0, (reverse ? late : early));
		builder.addNote(0, (reverse ? early : late));
		const auto song = builder.build();
		REQUIRE(song);
		const auto bytes = song->encode();
		REQUIRE(bytes);
		const auto restored = MIDISequence::Load(bytes->subspan(0));
		REQUIRE(restored);
		REQUIRE(restored->notes().size() == 2);
		CHECK(restored->notes()[0].startTick == 0);
		CHECK(restored->notes()[0].offVelocity == 70);
		CHECK(restored->notes()[1].startTick == 240);
		CHECK(restored->notes()[1].offVelocity == 90);
	}

	MIDISequenceBuilder mixed;
	mixed.addNote(0, late);
	mixed.addNote(0, { 480, 1, 60 });
	mixed.addNote(0, { 0, 480, 60, 100, 1, 40 });
	mixed.addNote(0, early);
	mixed.addNote(0, { 0, 480, 60, 80, 0, 80 });
	const auto reordered = std::move(mixed).build();
	REQUIRE(reordered);
	REQUIRE(reordered->notes().size() == 5);
	CHECK(reordered->notes()[0].offEvent == (MIDIEventID{ 0, 6 }));
	CHECK(reordered->notes()[0].offVelocity == 40);
	CHECK(reordered->notes()[1].offVelocity == 70);
	CHECK(reordered->notes()[2].offVelocity == 80);
	CHECK(reordered->notes()[3].offVelocity == 90);
	CHECK(reordered->notes()[4].onEvent == (MIDIEventID{ 0, 8 }));

	MIDISequenceBuilder blocked;
	blocked.addNote(0, late);
	blocked.addControlChange(0, { 480, 64, 127 });
	blocked.addNote(0, early);
	const auto error = CheckError(blocked, Code::OrderConflict);
	CHECK(error.operation == 2);
	CHECK(error.tick == 480);
	CHECK_FALSE(error.event);
}

TEST_CASE("MIDISequenceBuilder.verify_real_note_off_pairing")
{
	MIDISequenceBuilder overlapping;
	overlapping.addNote(0, { 0, 480, 60, 100, 0, 1 });
	overlapping.addNote(0, { 240, 480, 60, 100, 0, 2 });
	const auto song = overlapping.build();
	REQUIRE(song);
	REQUIRE(song->notes().size() == 2);
	CHECK(song->notes()[0].offVelocity == 1);
	CHECK(song->notes()[1].offVelocity == 2);
	CHECK(HasDiagnostic(*song, MIDIDiagnostic::Kind::OverlappingKey));

	for (const uint32 track : { 0u, 1u })
	{
		MIDISequenceBuilder nested;
		REQUIRE(nested.addTrack() == 1);
		nested.addNote(0, { 0, 960 });
		nested.addNote(track, { 240, 240 });
		const auto error = CheckError(nested, Code::NotePairMismatch);
		CHECK(error.tick == 0);
		CHECK(error.track == 0u);
		CHECK(error.event == 0u);
		CHECK(error.operation == 1);
	}

	MIDISequenceBuilder stolen;
	stolen.addNote(0, { 0, 20 });
	stolen.addEvent(0, { 10, 0x90, 60, 0 });
	CheckError(stolen, Code::NotePairMismatch);

	MIDISequenceBuilder port;
	port.addNote(0, { 0, 20 });
	const uint8 destination[]{ 1 };
	port.addEvent(0, { 10, 0xFF, 0x21, 0, std::as_bytes(std::span{ destination }) });
	CheckError(port, Code::NotePairMismatch);

	for (const int32 controller : { 120, 123 })
	{
		MIDISequenceBuilder forced;
		forced.addNote(0, { 0, 20, 60, 80, 0, 12 });
		forced.addControlChange(0, { 10, controller, 0 });
		forced.addNote(0, { 12, 20 });
		const auto result = forced.build();
		REQUIRE(result);
		REQUIRE(result->notes().size() == 2);
		CHECK(result->notes()[0].keyUpTick == 10);
		CHECK(result->notes()[0].offEvent == (MIDIEventID{ 0, 3 }));
		CHECK(result->notes()[1].keyUpTick == 32);
	}

	MIDISequenceBuilder raw;
	raw.addEvent(0, { 0, 0x90, 60, 100 });
	raw.addEvent(0, { 0, 0x90, 60, 80 });
	raw.addEvent(0, { 0, 0x90, 60, 0 });
	raw.addEvent(0, { 5, 0x80, 60, 7 });
	const auto unmodified = raw.build();
	REQUIRE(unmodified);
	REQUIRE(unmodified->notes().size() == 2);
	CHECK(unmodified->notes()[0].keyEnd == MIDIKeyEnd::ZeroVelocity);
	CHECK(unmodified->notes()[0].keyUpTick == 0);
	CHECK(unmodified->notes()[1].offVelocity == 7);
}

TEST_CASE("MIDISequenceBuilder.input_errors_pause_edits_until_cleared")
{
	MIDISequenceBuilder builder;
	builder.addNote(0, { 0, 480 });
	builder.addNote(0, { 480, 240, 60, 300 });
	const auto first = builder.inputError();
	REQUIRE(first);
	CHECK(first->code == Code::InvalidNote);
	CHECK(first->operation == 1);
	CHECK_FALSE(first->event);
	CHECK_FALSE(first->originalEvent);
	builder.setEndTick(0, 1);
	CHECK(builder.addTrack(U"ignored") == UINT32_MAX);
	builder.setTempo(0, 0);
	CHECK(CheckError(builder, Code::InvalidNote).operation == 1);
	builder.clearInputError();
	CHECK_FALSE(builder.inputError());
	CHECK(builder.trackCount() == 1);
	builder.addNote(0, { 480, 240 });
	const auto recovered = builder.build();
	REQUIRE(recovered);
	CHECK(recovered->notes().size() == 2);
	CHECK(recovered->endTick() == 720);

	const auto track = builder.addTrack(U"Keys");
	builder.addMarker(track, 5, U"Cue");
	builder.addProgramChange(track, { .program = 12 });
	builder.addControlChange(track, { .controller = 7, .value = 80 });
	builder.addPitchBend(track, { .value = 20 });
	builder.setTempo(0, 0);
	CHECK(CheckError(builder, Code::InvalidTempo).operation == 11);
	builder.clearInputError();
	builder.setTempo(0, 120);
	const auto song = builder.build();
	REQUIRE(song);
	REQUIRE(song->tempoChanges().size() == 1);
	CHECK(song->tempoChanges()[0].microsecondsPerQuarter == 500'000);

	MIDISequenceBuilder invalid{ 0 };
	invalid.clearInputError();
	CHECK_FALSE(CheckError(invalid, Code::InvalidDivision).operation);
}

TEST_CASE("MIDISequenceBuilder.reject_invalid_inputs_before_narrowing")
{
	CheckError(MIDISequenceBuilder{ 0 }, Code::InvalidDivision);
	CheckError(MIDISequenceBuilder{ 32'768 }, Code::InvalidDivision);
	CheckError(MIDISequenceBuilder{ 480, static_cast<MIDIFileFormat>(2) }, Code::UnsupportedFormat);

	for (const double tempo : { 0.0, -1.0, 1.0, 130'000'000.0,
		std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN() })
	{
		MIDISequenceBuilder builder;
		builder.setTempo(75, tempo);
		builder.setTempo(75, 120);
		CHECK(CheckError(builder, Code::InvalidTempo).tick == 75);
	}
	for (const auto [numerator, denominator] : { std::pair{ 0, 1 }, { 256, 4 }, { 1, 3 }, { 1, 0 }, { 1, -4 } })
	{
		MIDISequenceBuilder builder;
		builder.setTimeSignature(0, numerator, denominator);
		CheckError(builder, Code::InvalidTimeSignature);
	}

	const MIDINoteInput invalid[]{
		{ 0, 0 }, { 0, 1, -1 }, { 0, 1, 256 }, { 0, 1, 60, 0 }, { 0, 1, 60, 128 },
		{ 0, 1, 60, 1, 16 }, { 0, 1, 60, 1, -1 }, { 0, 1, 60, 1, 0, 256 }
	};
	for (const auto& note : invalid)
	{
		MIDISequenceBuilder builder;
		builder.addNote(0, note);
		CheckError(builder, Code::InvalidNote);
	}

	MIDISequenceBuilder overflow;
	overflow.addNote(0, { UINT64_MAX, 1 });
	CheckError(overflow, Code::TimeOverflow);
	MIDISequenceBuilder track;
	track.addMarker(1, 30, U"missing");
	CHECK(CheckError(track, Code::InvalidTrack).track == 1u);
	MIDISequenceBuilder cc;
	cc.addControlChange(0, { 0, 128, 0 });
	CheckError(cc, Code::InvalidData);
	MIDISequenceBuilder program;
	program.addProgramChange(0, { 0, 1, 16 });
	CheckError(program, Code::InvalidData);
	for (const int32 value : { -8193, 8192 })
	{
		MIDISequenceBuilder bend;
		bend.addPitchBend(0, { 0, value });
		CheckError(bend, Code::InvalidData);
	}
}

TEST_CASE("MIDISequenceBuilder.check_raw_event_shape_and_final_track_state")
{
	const uint8 data[]{ 1 };
	const auto payload = std::as_bytes(std::span{ data });
	const std::pair<MIDIEvent, Code> invalid[]{
		{ { 0, 0x190, 60, 1 }, Code::InvalidStatus },
		{ { 0, 0xF1 }, Code::InvalidStatus },
		{ { 0, 0x90, 60, -1 }, Code::InvalidData },
		{ { 0, 0xC0, 1, 1 }, Code::InvalidData },
		{ { 0, 0x80, 1, 1, payload }, Code::InvalidData },
		{ { 0, 0xFF, 6, 1 }, Code::InvalidData },
		{ { 0, 0xFF, 0x2F }, Code::InvalidEnd },
		{ { 0, 0xFF, 0x51, 0, payload }, Code::InvalidMeta },
		{ { 0, 0xF7, 1 }, Code::InvalidData }
	};
	for (const auto& [event, code] : invalid)
	{
		MIDISequenceBuilder builder;
		builder.addEvent(0, event);
		CheckError(builder, code);
	}

	MIDISequenceBuilder sysex;
	sysex.addEvent(0, { 0, 0xF0, 0, 0, payload });
	CheckError(sysex, Code::IncompleteSysEx);
	const uint8 end[]{ 0xF7 };
	sysex.addEvent(0, { 20, 0xF7, 0, 0, std::as_bytes(std::span{ end }) });
	REQUIRE(sysex.build());

	MIDISequenceBuilder gap;
	gap.setEndTick(0, 0x1000'0000);
	CHECK(CheckError(gap, Code::DeltaTooLong).operation == 0);
	gap.addMarker(0, 0x0FFF'FFFF, U"late");
	REQUIRE(gap.build());

	MIDISequenceBuilder sorted;
	sorted.addMarker(0, 0x1000'0001, U"late");
	sorted.addNote(0, { 0, 1 });
	const auto error = CheckError(sorted, Code::DeltaTooLong);
	CHECK(error.event == 2u);
	CHECK_FALSE(error.originalEvent);
	CHECK_FALSE(sorted.inputError());
	sorted.addMarker(0, 0x0FFF'FFFF, U"bridge");
	REQUIRE(std::move(sorted).build());
}

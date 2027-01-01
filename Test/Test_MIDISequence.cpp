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
# include "CodecIOTest.hpp"
# include <algorithm>
# include <ranges>

namespace
{
	using Kind = MIDIDiagnostic::Kind;

	uint64 DiagnosticCount(const MIDISequence& song, const Kind kind)
	{
		uint64 count = 0;
		for (const auto& d : song.diagnostics())
		{
			if (d.kind == kind)
			{
				count += d.count;
			}
		}
		return count;
	}

	static_assert(std::ranges::input_range<MIDIEventRange>);
	static_assert(std::ranges::input_range<MIDINoteRange>);
	static_assert(std::is_same_v<std::ranges::range_reference_t<MIDINoteRange>, const MIDINote&>);
}

TEST_CASE("MIDISequence.io_borrowed_and_atomic_save")
{
	MIDISequenceBuilder builder;
	builder.addMarker(0, 10, U"合図");
	builder.addNote(0, { .durationTicks = 480 });
	const auto song = builder.build();
	REQUIRE(song);
	const auto encoded = song->encode();
	REQUIRE(encoded);
	MemoryWriter writer;
	REQUIRE(writer.write(uint8{ 42 }));
	REQUIRE(song->encode(writer));
	REQUIRE(writer.isOpen());
	Test::ChunkedReader reader{ writer.getBlob(), writer.size() };
	REQUIRE(reader.setPos(1));
	const auto loaded = MIDISequence::Load(reader);
	REQUIRE(loaded);
	REQUIRE(loaded->markers().size() == 1);
	CHECK(loaded->markers().front().text == U"合図");
	CHECK(reader.getPos() == reader.size());
	CHECK(reader.isOpen());

	Test::LimitedWriter shortWriter{ 10 };
	const auto failure = song->encode(shortWriter);
	REQUIRE_FALSE(failure);
	CHECK(failure.error().code == MIDIErrorCode::WriteFailed);
	CHECK(shortWriter.shortWrites == 1);
	Test::ChunkedReader shortReader{ *encoded, 12 };
	CHECK(MIDISequence::Load(shortReader).error().code == MIDIErrorCode::ReadFailed);
	MemoryViewReader limited{ encoded->data(), encoded->size() };
	CHECK(MIDISequence::Load(limited, { .maxInputBytes = 8 }).error().code == MIDIErrorCode::LimitExceeded);
	CHECK(limited.getPos() == 0);

	const auto path = Test::OutputPath(U"midi/sequence.mid");
	REQUIRE_FALSE(MIDISequence::Load(path));
	REQUIRE(song->save(path));
	auto edit = loaded->toBuilder();
	edit.setEndTick(0, 960);
	const auto updated = edit.build();
	REQUIRE(updated);
	REQUIRE(updated->save(path));
	const auto fromFile = MIDISequence::Load(path);
	REQUIRE(fromFile);
	CHECK(fromFile->endTick() == 960);
	CHECK(loaded->endTick() == 480);
	CHECK_FALSE(song->save(path + U"/child.mid"));
	CHECK(MIDISequence::Load(path)->endTick() == 960);
}

TEST_CASE("MIDISequence.merge_ports_program_and_late_track_release")
{
	MIDISequenceBuilder b;
	const auto other = b.addTrack();
	const std::array<Byte, 1> port{ Byte{ 3 } };
	b.addEvent(0, { 0, 0xFF, 0x21, 0, port });
	b.addEvent(0, { 1, 0xB2, 0, 7 });
	b.addEvent(0, { 2, 0xB2, 32, 8 });
	b.addEvent(0, { 3, 0x92, 60, 90 });
	b.addEvent(other, { 3, 0x92, 60, 80 });
	b.addEvent(other, { 4, 0x82, 60, 0 });
	b.addEvent(other, { 5, 0xFF, 0x21, 0, port });
	b.addEvent(0, { 6, 0xC2, 11 });
	b.addEvent(other, { 6, 0x92, 60, 60 });
	b.addEvent(other, { 192, 0x82, 60, 65 });
	b.addEvent(other, { 193, 0x92, 60, 0 });
	const auto song = b.build();
	REQUIRE(song);
	const auto notes = song->notes();
	REQUIRE(notes.size() == 3);
	CHECK(notes[0].port == 3);
	CHECK(notes[0].channel == 2);
	CHECK(notes[0].bankMSB == 0);
	CHECK(notes[0].keyUpTick == 192);
	CHECK(notes[0].offVelocity == 65);
	REQUIRE(notes[0].offEvent);
	CHECK(notes[0].offEvent->track == other);
	CHECK(notes[1].port == 0);
	CHECK(notes[1].keyUpTick == 4);
	CHECK(notes[2].bankMSB == 7);
	CHECK(notes[2].bankLSB == 8);
	CHECK(notes[2].program == 11);
	CHECK(notes[2].keyEnd == MIDIKeyEnd::ZeroVelocity);
	CHECK_FALSE(notes[2].offVelocity);
	CHECK(DiagnosticCount(*song, Kind::OverlappingKey) == 1);
	CHECK(std::ranges::distance(song->events()) == 11);
	CHECK(std::ranges::distance(song->events(other)) == 6);
	CHECK(std::ranges::distance(song->events(UINT32_MAX)) == 0);
	CHECK_FALSE(song->event({ other, 6 }));
	CHECK_FALSE(song->event({ 10, 0 }));
	CHECK(song->tracks()[0].endTick == 6);
}

TEST_CASE("MIDISequence.recovery_aggregates_tracks_and_preserves_first_note")
{
	// Two valid Note On events on distinct channels, both tracks missing EOT.
	const uint8 input[] = {
		'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 1, 0, 2, 1, 0xE0,
		'M', 'T', 'r', 'k', 0, 0, 0, 4, 5, 0x90, 63, 50,
		'M', 'T', 'r', 'k', 0, 0, 0, 4, 3, 0x91, 60, 70,
	};
	const auto bytes = std::as_bytes(std::span{ input });
	REQUIRE_FALSE(MIDISequence::Load(bytes));
	const auto score = MIDISequence::Load(bytes, { .recoverMissingEnd = true });
	REQUIRE(score);
	REQUIRE(score->diagnostics().size() == 2);
	for (const auto& d : score->diagnostics())
	{
		CHECK(d.count == 2);
		CHECK(d.track == 1u);
		if (d.kind == Kind::RecoveredEnd)
		{
			CHECK(d.firstTick == 3);
			CHECK_FALSE(d.firstEvent);
		}
		else
		{
			CHECK(d.kind == Kind::ClosedAtEnd);
			CHECK(d.firstTick == 5);
			CHECK(d.firstEvent == (MIDIEventID{ 1, 0 }));
		}
	}
}

TEST_CASE("MIDISequence.pedals_capture_down_keys_and_follow_event_order")
{
	for (const bool sustainFirst : { false, true })
	{
		MIDISequenceBuilder b;
		b.addEvent(0, { 1, 0x90, 60, 80 });
		b.addEvent(0, { 2, 0xB0, 66, 127 });
		b.addEvent(0, { 3, 0x90, 61, 80 });
		b.addEvent(0, { 4, 0xB0, 66, 100 });
		b.addEvent(0, { 5, 0x80, 61, 55 });
		b.addEvent(0, { 6, 0xB0, 64, 64 });
		b.addEvent(0, { 7, 0x80, 60, 10 });
		b.addEvent(0, { 8, 0xB0, sustainFirst ? 64 : 66, 63 });
		b.addEvent(0, { 9, 0xB0, sustainFirst ? 66 : 64, 0 });
		b.addEvent(0, { 10, 0x90, 60, 60 });
		if (sustainFirst) { b.addEvent(0, { 12, 0xB0, 64, 127 }); }
		b.addEvent(0, { 12, 0x80, 60, 40 });
		if (not sustainFirst) { b.addEvent(0, { 12, 0xB0, 64, 127 }); }
		b.addEvent(0, { 20, 0x90, 60, 70 });
		b.addEvent(0, { 23, 0xB0, 121, 0 });
		b.setEndTick(0, 30);
		const auto song = b.build();
		REQUIRE(song);
		const auto notes = song->notes();
		REQUIRE(notes.size() == 4);
		CHECK(notes[0].keyUpTick == 7);
		CHECK(notes[0].holdEndTick == 9);
		CHECK(notes[1].holdEndTick == 5);
		CHECK(notes[2].holdEndTick == (sustainFirst ? 23 : 12));
		CHECK(notes[3].keyUpTick == 30);
		CHECK(notes[3].keyEnd == MIDIKeyEnd::SongEnd);
		CHECK_FALSE(notes[3].offEvent);
		CHECK(DiagnosticCount(*song, Kind::ClosedAtEnd) == 1);
	}
}

TEST_CASE("MIDISequence.forced_release_does_not_steal_later_key")
{
	MIDISequenceBuilder b;
	b.addEvent(0, { 0, 0xB0, 64, 127 });
	b.addEvent(0, { 1, 0x90, 60, 80 });
	b.addEvent(0, { 2, 0xB0, 123, 0 });
	b.addEvent(0, { 3, 0x90, 60, 60 });
	b.addEvent(0, { 4, 0x80, 60, 30 });
	b.addEvent(0, { 5, 0x90, 61, 90 });
	b.addEvent(0, { 6, 0x80, 61, 90 });
	b.addEvent(0, { 7, 0xB0, 120, 0 });
	b.addEvent(0, { 8, 0x80, 60, 10 });
	b.addEvent(0, { 9, 0x80, 60, 5 });
	const auto song = b.build();
	REQUIRE(song);
	const auto notes = song->notes();
	REQUIRE(notes.size() == 3);
	CHECK(notes[0].keyUpTick == 2);
	CHECK(notes[0].keyEnd == MIDIKeyEnd::AllNotesOff);
	CHECK(notes[0].offVelocity == 30);
	CHECK(notes[1].keyUpTick == 7);
	CHECK(notes[1].keyEnd == MIDIKeyEnd::AllSoundOff);
	CHECK(notes[1].offVelocity == 10);
	CHECK(notes[2].keyEnd == MIDIKeyEnd::NoteOff);
	for (const auto& n : notes) { CHECK(n.holdEndTick == 7); }
	CHECK(DiagnosticCount(*song, Kind::UnpairedOff) == 1);
	CHECK(DiagnosticCount(*song, Kind::ForcedRelease) == 2);
}

TEST_CASE("MIDISequence.missing_and_late_releases_after_reattack")
{
	for (const int32 controller : { 120, 123 })
	{
		for (const bool lateOff : { false, true })
		{
			CAPTURE(controller, lateOff);
			MIDISequenceBuilder b;
			b.addEvent(0, { 0, 0x90, 60, 80 });
			b.addControlChange(0, { 96, controller, 0 });
			b.addEvent(0, { 240, 0x90, 60, 60 });
			if (lateOff)
			{
				b.addEvent(0, { 288, 0x80, 60, 77 });
			}
			b.addEvent(0, { 336, 0x90, 60, 0 });
			b.addNote(0, { .startTick = 480, .durationTicks = 96, .key = 60, .offVelocity = 44 });
			b.setEndTick(0, 960);
			const auto song = b.build();
			REQUIRE(song);
			const auto bytes = song->encode();
			REQUIRE(bytes);
			const auto loaded = MIDISequence::Load(*bytes);
			REQUIRE(loaded);
			const auto notes = loaded->notes();
			REQUIRE(notes.size() == 3);
			CHECK(notes[0].keyUpTick == 96);
			CHECK(notes[0].offEvent.has_value() == lateOff);
			if (lateOff) { CHECK(notes[0].offVelocity == 77); }
			CHECK(notes[1].keyUpTick == 336);
			CHECK(notes[1].keyEnd == MIDIKeyEnd::ZeroVelocity);
			CHECK(notes[2].keyUpTick == 576);
			CHECK(notes[2].offVelocity == 44);
			CHECK(DiagnosticCount(*loaded, Kind::UnpairedAfterReset) == 1);
			CHECK(DiagnosticCount(*loaded, Kind::ClosedAtEnd) == 0);
		}
	}
}

TEST_CASE("MIDISequence.reattacks_respect_ports_and_each_forced_release")
{
	MIDISequenceBuilder b;
	const auto other = b.addTrack();
	b.addEvent(0, { 0, 0x90, 60, 80 });
	b.addEvent(0, { 1, 0xB0, 120, 0 });
	b.addEvent(0, { 2, 0x90, 60, 70 });
	b.addEvent(other, { 3, 0x80, 60, 11 });
	const std::array<Byte, 1> port{ Byte{ 1 } };
	b.addEvent(other, { 4, 0xFF, 0x21, 0, port });
	b.addEvent(other, { 5, 0x80, 60, 22 });
	b.addEvent(0, { 6, 0x90, 60, 90 });
	b.addEvent(0, { 7, 0xB0, 123, 0 });
	b.addEvent(0, { 8, 0x90, 60, 80 });
	b.addEvent(0, { 9, 0x80, 60, 33 });
	b.addEvent(0, { 10, 0x80, 60, 44 });
	b.addEvent(0, { 11, 0x90, 60, 80 });
	b.setEndTick(0, 12);
	const auto song = b.build();
	REQUIRE(song);
	const auto notes = song->notes();
	REQUIRE(notes.size() == 5);
	CHECK_FALSE(notes[0].offEvent);
	CHECK(notes[1].offVelocity == 11);
	CHECK(notes[1].offEvent == (MIDIEventID{ other, 0 }));
	CHECK(notes[2].offVelocity == 33);
	CHECK(notes[3].keyUpTick == 10);
	CHECK(notes[3].offVelocity == 44);
	CHECK(notes[4].keyEnd == MIDIKeyEnd::SongEnd);
	CHECK(DiagnosticCount(*song, Kind::UnpairedOff) == 1);
	CHECK(DiagnosticCount(*song, Kind::UnpairedAfterReset) == 2);
	CHECK(DiagnosticCount(*song, Kind::ClosedAtEnd) == 1);
}

TEST_CASE("MIDISequence.tempo_authority_and_lossless_text")
{
	MIDISequenceBuilder b;
	const auto other = b.addTrack();
	const std::array<Byte, 3> tempo{ Byte{ 0x06 }, Byte{ 0x1A }, Byte{ 0x80 } };
	const std::array<Byte, 4> text{ Byte{ 'A' }, Byte{ 0xFF }, Byte{ 'B' }, Byte{ 0xC2 } };
	b.setTempo(480, 60);
	b.addEvent(0, { 480, 0xFF, 0x51, 0, tempo });
	b.addEvent(other, { 0, 0xFF, 0x51, 0, tempo });
	b.addEvent(other, { 240, 0xFF, 6, 0, text });
	b.setEndTick(other, 960);
	const auto song = b.build();
	REQUIRE(song);
	CHECK(song->tempoChanges().size() == 2);
	CHECK(song->timeAtTick(480) == 500ms);
	CHECK(song->duration() == 900ms);
	CHECK(song->timeAtTick(1000) == 900ms);
	CHECK(song->tickAtTime(-1s) == 0);
	CHECK(song->tickAtTime(1s) == 960);
	for (uint64 tick = 0; tick <= 960; ++tick)
	{
		REQUIRE(song->tickAtTime(song->timeAtTick(tick)) == tick);
	}
	CHECK(DiagnosticCount(*song, Kind::ConflictingTempo) == 1);
	CHECK(DiagnosticCount(*song, Kind::TempoOutsideConductor) == 1);
	CHECK(DiagnosticCount(*song, Kind::TextDecoding) == 1);
	REQUIRE(song->markers().size() == 1);
	CHECK(song->markers().front().text == U"A\uFFFDB\uFFFD");
	const auto encoded = song->encode();
	REQUIRE(encoded);
	const auto reread = MIDISequence::Load(*encoded);
	REQUIRE(reread);
	const auto marker = reread->event(song->markers().front().source);
	REQUIRE(marker);
	CHECK(std::ranges::equal(marker->event.payload, text));
}

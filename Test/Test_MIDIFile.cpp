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
# include <Siv3D/MIDISequence/MIDIData.hpp>

namespace
{
	namespace smf = s3d::detail::smf;
	using Bytes = std::vector<uint8>;
	using Code = MIDIErrorCode;

	void AppendChunk(Bytes& file, const std::string_view tag, const Bytes& data)
	{
		file.insert(file.end(), tag.begin(), tag.end());
		for (int32 shift = 24; 0 <= shift; shift -= 8)
		{
			file.push_back(static_cast<uint8>(data.size() >> shift));
		}

		file.insert(file.end(), data.begin(), data.end());
	}

	Bytes MakeFile(const std::initializer_list<Bytes> tracks, const uint16 format = 0, const uint16 ppq = 480)
	{
		Bytes file;
		AppendChunk(file, "MThd", { static_cast<uint8>(format >> 8), static_cast<uint8>(format),
			0, static_cast<uint8>(tracks.size()), static_cast<uint8>(ppq >> 8), static_cast<uint8>(ppq) });
		for (const auto& track : tracks)
		{
			AppendChunk(file, "MTrk", track);
		}

		return file;
	}

	Bytes WithEnd(Bytes events = {}, const uint8 rest = 0)
	{
		events.insert(events.end(), { rest, 0xFF, 0x2F, 0 });
		return events;
	}

	std::span<const uint8> View(const Blob& file)
	{
		return { reinterpret_cast<const uint8*>(file.data()), file.size() };
	}

	// Inputs use canonical VLQs and running status unless an expected normalization is supplied.
	smf::Song RoundTrip(const Bytes& source, const Bytes& normalized = {})
	{
		const auto decoded = smf::Decode(source, {});
		REQUIRE(decoded);
		REQUIRE(smf::Validate(*decoded));
		const auto encoded = smf::Encode(*decoded);
		REQUIRE(encoded);
		CHECK(std::ranges::equal(View(*encoded), (normalized.empty() ? source : normalized)));
		auto reread = smf::Decode(View(*encoded), {});
		REQUIRE(reread);
		REQUIRE(reread->tracks.size() == decoded->tracks.size());
		for (size_t i = 0; i < decoded->tracks.size(); ++i)
		{
			const auto& expected = decoded->tracks[i];
			const auto& actual = reread->tracks[i];
			CHECK(actual.endTick == expected.endTick);
			REQUIRE(actual.events.size() == expected.events.size());
			for (size_t j = 0; j < expected.events.size(); ++j)
			{
				const auto& a = actual.events[j];
				const auto& e = expected.events[j];
				CHECK(a.tick == e.tick);
				CHECK(a.status == e.status);
				CHECK(a.a == e.a);
				CHECK(a.b == e.b);
				CHECK(std::ranges::equal(reread->bytes(a.payload), decoded->bytes(e.payload)));
			}
		}

		return std::move(*reread);
	}

	MIDIError Reject(const Bytes& input, const Code expected, const MIDIReadOptions& options = {})
	{
		const auto result = smf::Decode(input, options);
		REQUIRE(not result);
		CHECK(result.error().code == expected);
		CHECK(not result.error().message.isEmpty());
		return result.error();
	}

	const Bytes Note{ 0, 0x90, 60, 100, 12, 0x80, 60, 50 };
}

TEST_CASE("MIDIFile.release_and_track_end_are_independent")
{
	for (const uint8 rest : { uint8{ 0 }, uint8{ 96 } })
	{
		const auto song = RoundTrip(MakeFile({ WithEnd(Note, rest) }));
		CHECK(song.format == MIDIFileFormat::Format0);
		CHECK(song.ppq == 480);
		const auto& track = song.tracks.at(0);
		REQUIRE(track.events.size() == 2);
		CHECK(track.events[1].tick == 12);
		CHECK(track.events[1].status == 0x80);
		CHECK(track.events[1].b == 50);
		CHECK(track.endTick == (12u + rest));
	}

	CHECK(RoundTrip(MakeFile({ WithEnd(Note) }, 1)).format == MIDIFileFormat::Format1);
	CHECK(RoundTrip(MakeFile({ WithEnd(Note) }, 0, 32767)).ppq == 32767);
	CHECK(RoundTrip(MakeFile({ WithEnd() })).tracks.at(0).events.empty());
	CHECK(RoundTrip(MakeFile({ { 0x8F, 0, 0xFF, 0x2F, 0 } })).tracks.at(0).endTick == 1920);

	const auto song = RoundTrip(MakeFile({ { 0, 0xFF, 0x51, 3, 7, 0xA1, 0x20, 0x8F, 0, 0xFF, 0x2F, 0 },
		{ 0, 0x90, 60, 100, 12, 0x80, 60, 50, 0x81, 0x70, 0xFF, 0x2F, 0 },
		{ 0x8B, 0x20, 0xFF, 0x2F, 0 } }, 1));
	REQUIRE(song.tracks.size() == 3);
	CHECK(song.tracks[0].endTick == 1920);
	CHECK(song.tracks[1].endTick == 252);
	CHECK(song.tracks[2].endTick == 1440);
}

TEST_CASE("MIDIFile.channel_messages_and_running_status")
{
	const auto running = MakeFile({ WithEnd({ 0, 0x90, 60, 100, 16, 60, 0 }) });
	const auto explicitStatus = MakeFile({ WithEnd({ 0, 0x90, 60, 100, 16, 0x90, 60, 0 }) });
	for (const auto& file : { running, explicitStatus })
	{
		const auto song = RoundTrip(file, running);
		const auto& release = song.tracks.at(0).events.at(1);
		CHECK(release.tick == 16);
		CHECK(release.status == 0x90);
		CHECK(release.b == 0);
	}

	const auto shortMessages = RoundTrip(MakeFile({ WithEnd({
		0, 0xC0, 5, 0, 6, 0, 0xD0, 48, 0, 64, 0, 0x90, 60, 64, 4, 0xA0, 60, 35,
		0, 0xE0, 35, 65, 0, 0xB0, 64, 127, 18, 0x80, 60, 1, 3, 0xB0, 64, 0 }) }));
	const auto& messages = shortMessages.tracks.at(0).events;
	REQUIRE(messages.size() == 10);
	CHECK(messages[1].status == 0xC0);
	CHECK(messages[1].a == 6);
	CHECK(messages[3].status == 0xD0);
	CHECK(messages[3].b == 0);

	for (const auto& events : {
		Bytes{ 0, 0x90, 60, 100, 12, 0xB0, 64, 127, 0, 0x80, 60, 5, 0, 0x90, 60, 48, 7, 60, 0, 4, 0xB0, 64, 0 },
		Bytes{ 0, 0x90, 60, 100, 12, 0x80, 60, 5, 0, 0xB0, 64, 127, 0, 0x90, 60, 48, 7, 60, 0, 4, 0xB0, 64, 0 },
		Bytes{ 0, 0x90, 60, 100, 10, 0x80, 60, 37, 0, 0x90, 60, 96, 10, 0x80, 60, 0 },
		Bytes{ 0, 0x90, 60, 100, 8, 0xFF, 6, 1, 'A', 8, 0x90, 60, 0 },
		Bytes{ 0, 0xFF, 0x21, 1, 5, 0, 0x90, 60, 100, 16, 60, 0 } })
	{
		RoundTrip(MakeFile({ WithEnd(events) }));
	}

	RoundTrip(MakeFile({ { 0, 0x90, 60, 100, 8, 0xB0, 66, 127, 1, 0x90, 60, 90, 111, 0x80, 60, 41,
		120, 0x90, 60, 0, 0x81, 0x70, 0xB0, 66, 0, 0x83, 0x60, 0xFF, 0x2F, 0 } }));
}

TEST_CASE("MIDIFile.multitrack_event_order_and_tempo")
{
	RoundTrip(MakeFile({ WithEnd({ 0, 0xFF, 0x21, 1, 5, 0, 0x90, 60, 100 }),
		WithEnd({ 0, 0xFF, 0x21, 1, 5, 0x81, 64, 0x80, 60, 69 }) }, 1));
	RoundTrip(MakeFile({ WithEnd({ 0, 0x90, 60, 100, 12, 0xB0, 64, 127, 11, 64, 0 }),
		WithEnd({ 12, 0x80, 60, 34 }) }, 1));
	RoundTrip(MakeFile({ WithEnd({ 0, 0xFF, 0x21, 1, 5, 0, 0x90, 60, 100, 24, 0x80, 60, 0 }),
		WithEnd({ 0, 0xFF, 0x21, 1, 6, 0, 0x90, 60, 100, 12, 0x80, 60, 0 }) }, 1));

	const auto map = RoundTrip(MakeFile({
		{ 0, 0xFF, 0x51, 3, 7, 0xA1, 32, 0x83, 96, 0xFF, 0x51, 3, 6, 26, 128, 0x83, 96, 0xFF, 0x2F, 0 },
		{ 0, 0x90, 60, 100, 0x83, 96, 0xB0, 64, 127, 0, 0x80, 60, 32, 0x81, 112, 0xB0, 64, 0, 0x81, 112, 0xFF, 0x2F, 0 }
	}, 1));
	CHECK(map.tracks.at(0).events.at(1).tick == 480);
	CHECK(map.tracks.at(1).events.at(2).tick == 480);
	CHECK(map.tracks.at(1).endTick == 960);
}

TEST_CASE("MIDIFile.sysex_continuations_and_escapes")
{
	RoundTrip(MakeFile({ WithEnd({ 0, 0xF0, 3, 125, 1, 0xF7 }) }));
	RoundTrip(MakeFile({ WithEnd({ 0, 0xF7, 1, 0xF8 }) }));
	RoundTrip(MakeFile({ WithEnd({ 0, 0xF0, 3, 125, 1, 0xF7, 0, 0x90, 60, 100, 12, 0x80, 60, 50 }) }));

	const auto split = RoundTrip(MakeFile({ WithEnd({ 0, 0xF0, 2, 125, 1, 12, 0xF7, 2, 2, 0xF7 }) }));
	const auto& continuation = split.tracks.at(0).events.at(1);
	CHECK(continuation.status == 0xF7);
	CHECK(continuation.tick == 12);
	CHECK(std::ranges::equal(split.bytes(continuation.payload), Bytes{ 2, 0xF7 }));

	const auto escapes = RoundTrip(MakeFile({ WithEnd({ 0, 0xF7, 3, 0x90, 60, 100, 12, 0xF7, 3, 0x80, 60, 50 }) }));
	REQUIRE(escapes.tracks.at(0).events.size() == 2);
	CHECK(escapes.tracks.at(0).events[0].status == 0xF7);
	CHECK(escapes.tracks.at(0).events[1].status == 0xF7);
}

TEST_CASE("MIDIFile.extended_and_opaque_data")
{
	for (const auto& events : {
		Bytes{ 0, 0xFF, 0x51, 3, 7, 0xA1, 32 },
		Bytes{ 0, 0xFF, 0x51, 4, 7, 0xA1, 32, 74 },
		Bytes{ 0, 0xFF, 0x51, 3, 7, 0xA1, 32, 0, 0xFF, 0x51, 3, 6, 26, 128,
			0, 0xFF, 0x58, 4, 4, 2, 24, 8, 0, 0xFF, 0x59, 2, 255, 1 },
		Bytes{ 0, 0xFF, 0x58, 5, 4, 2, 24, 8, 0 },
		Bytes{ 0, 0xFF, 0x70, 16, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 255 },
		Bytes{ 0, 0xFF, 3, 5, 0x82, 0xA0, 0, 254, 255, 0, 0xFF, 1, 0, 0, 0xFF, 5, 3,
			0, 255, 65, 0, 0xFF, 0x7F, 4, 125, 2, 3, 0 },
		Bytes{ 0, 0xFF, 6, 5, 's', 't', 'a', 'r', 't', 0x81, 64, 0xFF, 6, 3, 'e', 'n', 'd' } })
	{
		RoundTrip(MakeFile({ WithEnd(events) }));
	}

	Bytes extra;
	AppendChunk(extra, "MThd", { 0, 0, 0, 1, 1, 224 });
	AppendChunk(extra, "Test", { 'x', 'y', 'z' });
	AppendChunk(extra, "MTrk", WithEnd(Note));
	CHECK(RoundTrip(extra).extras.at(0).beforeTrack == 0);

	Bytes header;
	AppendChunk(header, "MThd", { 0, 0, 0, 1, 1, 224, 'X', '1' });
	AppendChunk(header, "MTrk", WithEnd(Note));
	const auto extended = RoundTrip(header);
	CHECK(std::ranges::equal(extended.bytes(extended.headerExtra), Bytes{ 'X', '1' }));

	Bytes ordered;
	AppendChunk(ordered, "MThd", { 0, 1, 0, 2, 1, 224, 'a', 'b' });
	AppendChunk(ordered, "MTrk", { 0x83, 96, 0xFF, 0x2F, 0 });
	AppendChunk(ordered, "Test", {});
	AppendChunk(ordered, "MTrk", WithEnd(Note));
	AppendChunk(ordered, "Next", { 'n', 'e', 'x', 't' });
	const auto song = RoundTrip(ordered);
	REQUIRE(song.extras.size() == 2);
	CHECK(song.extras[0].beforeTrack == 1);
	CHECK(song.extras[1].beforeTrack == 2);

	const auto ending = RoundTrip(MakeFile({ { 0, 0xFF, 0x2F, 2, 42, 0 } }));
	CHECK(std::ranges::equal(ending.bytes(ending.tracks.at(0).endExtra), Bytes{ 42, 0 }));
}

TEST_CASE("MIDIFile.variable_length_quantities_and_64_bit_ticks")
{
	const auto song = RoundTrip(MakeFile({ WithEnd({
		0, 0xB0, 1, 64, 127, 1, 64, 0x81, 0, 1, 64, 0xFF, 127, 1, 64,
		0x81, 0x80, 0, 1, 64, 0xFF, 0xFF, 127, 1, 64,
		0x81, 0x80, 0x80, 0, 1, 64, 0xFF, 0xFF, 0xFF, 127, 1, 64 }) }));
	constexpr uint32 Deltas[]{ 0, 127, 128, 16383, 16384, 2097151, 2097152, 268435455 };
	uint64 tick = 0;
	for (size_t i = 0; i < std::size(Deltas); ++i)
	{
		tick += Deltas[i];
		CHECK(song.tracks.at(0).events.at(i).tick == tick);
	}

	Bytes longTrack{ 0xFF, 0xFF, 0xFF, 127, 0xB0, 1, 0 };
	for (int32 i = 1; i < 17; ++i)
	{
		longTrack.insert(longTrack.end(), { 0xFF, 0xFF, 0xFF, 127, 1, 0 });
	}
	const auto large = RoundTrip(MakeFile({ WithEnd(longTrack, 32) }));
	CHECK(large.tracks.at(0).endTick == (17ull * 0x0FFF'FFFF + 32));

	Bytes marker{ 0, 0xFF, 6, 0x82, 0 };
	Bytes sysex{ 0, 0xF0, 0x81, 2, 125 };
	for (uint32 i = 0; i < 256; ++i)
	{
		marker.push_back(static_cast<uint8>(i));
		if (i < 128)
		{
			sysex.push_back(static_cast<uint8>(i));
		}
	}
	sysex.push_back(0xF7);
	RoundTrip(MakeFile({ WithEnd(marker) }));
	RoundTrip(MakeFile({ WithEnd(sysex) }));

	Bytes longMarker{ 0, 0xFF, 6, 0x81, 0x80, 0 };
	longMarker.insert(longMarker.end(), 16'384, 'A');
	longMarker.insert(longMarker.end(), { 0x83, 96, 0xFF, 0x2F, 0 });
	const auto payload = RoundTrip(MakeFile({ longMarker }));
	CHECK(payload.bytes(payload.tracks.at(0).events.at(0).payload).size() == 16'384);
}

TEST_CASE("MIDIFile.invalid_and_unsupported_input")
{
	Reject(MakeFile({ WithEnd(Note) }, 2), Code::UnsupportedFormat);
	Reject(MakeFile({ WithEnd(Note) }, 0x0100), Code::UnsupportedFormat);
	Reject(MakeFile({ WithEnd(Note) }, 0, 0xE728), Code::UnsupportedSMPTE);
	Reject(MakeFile({ WithEnd(Note) }, 0, 0), Code::InvalidDivision);
	Reject(MakeFile({ WithEnd(), WithEnd() }), Code::InvalidTrack);
	Reject(MakeFile({}, 1), Code::InvalidTrack);

	Reject(MakeFile({ WithEnd({ 0, 0xFF, 0x51, 3, 0, 0, 0 }) }), Code::InvalidTempo);
	Reject(MakeFile({ WithEnd({ 0, 0xFF, 0x51, 2, 7, 0xA1 }) }), Code::InvalidMeta);
	Reject(MakeFile({ WithEnd({ 0, 0xFF, 0x58, 4, 0, 2, 24, 8 }) }), Code::InvalidTimeSignature);
	Reject(MakeFile({ WithEnd({ 0, 0x90, 60, 100, 8, 0xFF, 6, 1, 'A', 8, 60, 0 }) }), Code::InvalidStatus);
	Reject(MakeFile({ WithEnd({ 0, 0x90, 60, 100, 8, 0xF0, 3, 125, 1, 0xF7, 8, 60, 0 }) }), Code::InvalidStatus);
	Reject(MakeFile({ WithEnd({ 0, 0xF8 }) }), Code::InvalidStatus);
	Reject(MakeFile({ WithEnd({ 0, 0x90, 128, 1 }) }), Code::InvalidData);
	Reject(MakeFile({ WithEnd({ 0x80, 0x80, 0x80, 0x80, 0 }) }), Code::InvalidVLQ);
	Reject(MakeFile({ WithEnd({ 0, 0xFF, 6, 0x80, 0x80, 0x80, 0x80, 0 }) }), Code::InvalidVLQ);

	auto file = MakeFile({ WithEnd(Note) });
	file.pop_back();
	Reject(file, Code::Truncated);
	file = MakeFile({ WithEnd() });
	AppendChunk(file, "MThd", {});
	Reject(file, Code::InvalidChunk);
	file = MakeFile({ WithEnd() });
	file[0] = 0;
	Reject(file, Code::InvalidHeader);
}

TEST_CASE("MIDIFile.recovery_only_at_an_event_boundary")
{
	const MIDIReadOptions recover{ .recoverMissingEnd = true };
	const auto file = MakeFile({ Note });
	const auto error = Reject(file, Code::MissingEnd);
	CHECK(error.byteOffset == 30);
	CHECK(error.track == 0u);
	CHECK(error.event == 2u);
	CHECK(error.tick == 12);

	const auto repaired = smf::Decode(file, recover);
	REQUIRE(repaired);
	CHECK(repaired->tracks.at(0).repairedEnd);
	CHECK(repaired->tracks.at(0).endTick == 12);
	const auto encoded = smf::Encode(*repaired);
	REQUIRE(encoded);
	const auto clean = smf::Decode(View(*encoded), {});
	REQUIRE(clean);
	CHECK(not clean->tracks.at(0).repairedEnd);
	CHECK(clean->tracks.at(0).endTick == 12);

	const auto empty = smf::Decode(MakeFile({ {} }), recover);
	REQUIRE(empty);
	CHECK(empty->tracks.at(0).repairedEnd);
	CHECK(empty->tracks.at(0).endTick == 0);
	Reject(MakeFile({ WithEnd(WithEnd(Note)) }), Code::InvalidEnd, recover);
	Reject(MakeFile({ WithEnd({ 0, 0xFF, 0x2F, 0, 0, 0x90, 60, 100 }) }), Code::InvalidEnd, recover);
	Reject(MakeFile({ WithEnd({ 0, 0xF0, 2, 125, 1 }) }), Code::IncompleteSysEx, recover);
	Reject(MakeFile({ { 0, 0xF0, 2, 125, 1 } }), Code::IncompleteSysEx, recover);
	Reject(MakeFile({ { 0, 0x90, 60 }, WithEnd() }, 1), Code::Truncated, recover);
	Reject(MakeFile({ { 0, 0xFF, 6, 3, 1 } }), Code::Truncated, recover);
	Reject(MakeFile({ { 0x80 } }), Code::Truncated, recover);
}

TEST_CASE("MIDIFile.limits_are_shared_across_tracks")
{
	const auto file = MakeFile({ WithEnd(Note), WithEnd(Note) }, 1);
	REQUIRE(smf::Decode(file, { .maxInputBytes = file.size(), .maxEvents = 4 }));
	Reject(file, Code::LimitExceeded, { .maxInputBytes = (file.size() - 1) });
	const auto error = Reject(file, Code::LimitExceeded, { .maxEvents = 3 });
	CHECK(error.track == 1u);
	CHECK(error.event == 1u);
	CHECK(error.tick == 12);
	REQUIRE(smf::Decode(MakeFile({ WithEnd(), WithEnd() }, 1), { .maxEvents = 0 }));
}

TEST_CASE("MIDIFile.validate_and_encode_reject_invalid_edits")
{
	auto song = RoundTrip(MakeFile({ WithEnd(Note) }));
	auto& track = song.tracks[0];
	const auto check = [&](const Code expected)
	{
		const auto validated = smf::Validate(song);
		const auto encoded = smf::Encode(song);
		REQUIRE(not validated);
		REQUIRE(not encoded);
		CHECK(validated.error().code == expected);
		CHECK(encoded.error().code == expected);
		CHECK(validated.error().event == encoded.error().event);
		CHECK(validated.error().track == encoded.error().track);
	};

	track.endTick = 11;
	check(Code::OrderConflict);
	track.endTick = (smf::MaxDelta + 13);
	check(Code::DeltaTooLong);
	track.endTick = (smf::MaxDelta + 12);
	REQUIRE(smf::Encode(song));
	track.endTick = 12;
	track.events.back() = song.meta(12, 0x2F, {});
	check(Code::InvalidEnd);
	track.events.back() = smf::Event::channel(12, 0x90, 200, 70);
	check(Code::InvalidData);
	track.events.back() = smf::Event::channel(12, 0xC0, 7, 1);
	check(Code::InvalidData);
	track.events.back() = { 12, UINT32_MAX, 0xFF, 1, 0 };
	check(Code::InvalidEvent);
	const auto id = song.store(Bytes{ 125, 1 });
	track.events.back() = { 12, id, 0xF0, 0, 0 };
	check(Code::IncompleteSysEx);

	const auto copy = song.store(song.bytes(id));
	CHECK(std::ranges::equal(song.bytes(id), song.bytes(copy)));
	track.events.back() = { 12, copy, 0xF7, 0, 0 };
	REQUIRE(smf::Validate(song));
	song.extras.push_back({ 2, 0x5465'7374, 0 });
	check(Code::InvalidChunk);
}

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

namespace
{
	template <class T>
	concept CanOmitNoteOn = requires { T::Note(GMInstrument::Piano1, MIDIKey::C4); };

	static_assert(not CanOmitNoteOn<Wave>);
	static_assert(std::same_as<decltype(MIDIKey::C4), const int32>);
	static_assert(MIDIKey::CMinus1 == 0 && MIDIKey::C4 == 60 && MIDIKey::A4 == 69 && MIDIKey::G9 == 127);
	static_assert(MIDIKey::CSharpMinus1 == 1 && MIDIKey::DFlatMinus1 == MIDIKey::CSharpMinus1);
	static_assert(MIDIKey::CSharp4 == 61 && MIDIKey::DFlat4 == MIDIKey::CSharp4);
	static_assert(MIDIKey::BSharp3 == MIDIKey::C4 && MIDIKey::CFlat4 == MIDIKey::B3);
	static_assert(MIDIKey::CFlat1 == 23 && MIDIKey::CSharp5 == 73);
}

TEST_CASE("Wave.Note.release_and_silence")
{
	const auto font = SoundFont::LoadDefault();
	REQUIRE(font);
	SoundFontNoteResult note;

	// 自然に終わる余韻はそのまま残し、発音前の無音を取り除く。
	REQUIRE(font->renderNote(GMInstrument::Violin, 60, 100ms, note, { .velocity = 1, .tail = SoundFontTail::Natural(500ms) }));
	REQUIRE_FALSE(note.tailLimited);
	REQUIRE(note.keyUpFrame < note.wave.size());
	REQUIRE(note.wave.front() == StereoSampleFloat32::Zero());
	const Wave violin = Wave::Note(GMInstrument::Violin, MIDIKey::C4, 100ms, 1);
	REQUIRE_FALSE(violin.empty());
	CHECK((violin == WaveProcessing::Trimmed(note.wave)));

	// 既定の上限まで鳴る音は、離鍵後の全区間をフェードしてから末尾の無音を除く。
	REQUIRE(font->renderNote(GMInstrument::Piano1, 60, 100ms, note, { .velocity = 100, .tail = SoundFontTail::Natural(500ms) }));
	REQUIRE(note.tailLimited);
	note.wave.fadeOut(24'000);
	const Wave piano = Wave::Note(GMInstrument::Piano1, MIDIKey::C4, 100ms);
	REQUIRE_FALSE(piano.empty());
	CHECK(piano.back() != StereoSampleFloat32::Zero());
	CHECK((piano == WaveProcessing::Trimmed(note.wave)));

	// 48 kHz で離鍵は 240 フレーム目、余韻を含む全長は 337 フレーム。
	REQUIRE(font->renderNote(GMInstrument::Piano1, 69, 5'010us, note, { .velocity = 127, .tail = SoundFontTail::Natural(2'010us) }));
	REQUIRE(note.tailLimited);
	note.wave.fadeOut(97);
	CHECK((Wave::Note(GMInstrument::Piano1, MIDIKey::A4, 5'010us, 2'010us, 127) == WaveProcessing::Trimmed(note.wave)));

	// 余韻なしのときは押鍵中の波形をフェードしない。
	REQUIRE(font->renderNote(GMInstrument::Piano1, 60, 100ms, note, { .tail = SoundFontTail::None() }));
	CHECK((Wave::Note(GMInstrument::Piano1, MIDIKey::C4, 100ms, 0ms) == WaveProcessing::Trimmed(note.wave)));

	// 押鍵中に鳴り終わる楽器では、離鍵までの無音も残さない。
	REQUIRE(font->renderNote(GMInstrument::Woodblock, MIDIKey::C5, 1s, note));
	const Wave woodblock = Wave::Note(GMInstrument::Woodblock, MIDIKey::C5, 1s);
	REQUIRE_FALSE(woodblock.empty());
	CHECK(woodblock.size() < note.keyUpFrame);
	CHECK((woodblock == WaveProcessing::Trimmed(note.wave)));

	// 最初の 1 フレームだけで離鍵し、波形全体が無音になった場合。
	REQUIRE(font->renderNote(GMInstrument::Violin, MIDIKey::C4, 21us, note, { .tail = SoundFontTail::None() }));
	REQUIRE(note.wave.size() == 1);
	REQUIRE(note.wave.front() == StereoSampleFloat32::Zero());
	CHECK(Wave::Note(GMInstrument::Violin, MIDIKey::C4, 21us, 0ms).empty());
}

TEST_CASE("Wave.Note.invalid_arguments")
{
	constexpr auto Piano = GMInstrument::Piano1;
	CHECK(Wave::Note(Piano, -1, 10ms).empty());
	CHECK(Wave::Note(Piano, 128, 10ms).empty());
	CHECK(Wave::Note(Piano, 60, 0ms).empty());
	CHECK(Wave::Note(Piano, 60, 1us).empty());
	CHECK(Wave::Note(Piano, 60, 10ms, -1ms).empty());
	CHECK(Wave::Note(Piano, 60, 10ms, 0).empty());
	CHECK(Wave::Note(Piano, 60, 10ms, 20ms, 128).empty());
}

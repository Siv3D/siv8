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

# pragma once
# include "Common.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	GMInstrument
	//
	////////////////////////////////////////////////////////////////

	/// @brief General MIDI の旋律楽器に対応するプログラム番号（0～127）です。
	/// @remark 音色はサウンドフォントのバンク 0 を使います。ドラムキットは SoundFontPreset::DrumKit() で指定します。
	enum class GMInstrument : uint8
	{
		Piano1 = 0,
		Piano2 = 1,
		Piano3 = 2,
		Piano4 = 3,
		ElectricPiano1 = 4,
		ElectricPiano2 = 5,
		Harpsichord = 6,
		Clavinet = 7,

		Celesta = 8,
		Glockenspiel = 9,
		MusicBox = 10,
		Vibraphone = 11,
		Marimba = 12,
		Xylophone = 13,
		TubularBells = 14,
		Dulcimer = 15,

		DrawbarOrgan = 16,
		PercussiveOrgan = 17,
		RockOrgan = 18,
		ChurchOrgan = 19,
		ReedOrgan = 20,
		Accordion = 21,
		Harmonica = 22,
		TangoAccordion = 23,

		NylonGuitar = 24,
		SteelGuitar = 25,
		JazzGuitar = 26,
		CleanGuitar = 27,
		MutedGuitar = 28,
		OverdrivenGuitar = 29,
		DistortionGuitar = 30,
		GuitarHarmonics = 31,

		AcousticBass = 32,
		FingeredBass = 33,
		PickedBass = 34,
		FretlessBass = 35,
		SlapBass1 = 36,
		SlapBass2 = 37,
		SynthBass1 = 38,
		SynthBass2 = 39,

		Violin = 40,
		Viola = 41,
		Cello = 42,
		Contrabass = 43,
		TremoloStrings = 44,
		PizzicatoStrings = 45,
		OrchestralHarp = 46,
		Timpani = 47,

		StringEnsemble1 = 48,
		StringEnsemble2 = 49,
		SynthStrings1 = 50,
		SynthStrings2 = 51,
		ChoirAahs = 52,
		VoiceOohs = 53,
		SynthChoir = 54,
		OrchestraHit = 55,

		Trumpet = 56,
		Trombone = 57,
		Tuba = 58,
		MutedTrumpet = 59,
		FrenchHorn = 60,
		BrassSection = 61,
		SynthBrass1 = 62,
		SynthBrass2 = 63,

		SopranoSax = 64,
		AltoSax = 65,
		TenorSax = 66,
		BaritoneSax = 67,
		Oboe = 68,
		EnglishHorn = 69,
		Bassoon = 70,
		Clarinet = 71,

		Piccolo = 72,
		Flute = 73,
		Recorder = 74,
		PanFlute = 75,
		Blownbottle = 76,
		Shakuhachi = 77,
		Whistle = 78,
		Ocarina = 79,

		SquareWave = 80,
		SawWave = 81,
		SynCalliope = 82,
		ChifferLead = 83,
		Charang = 84,
		SoloVox = 85,
		FifthSawWave = 86,
		BassAndLead = 87,

		Fantasia = 88,
		WarmPad = 89,
		Polysynth = 90,
		SpaceVoice = 91,
		BowedGlass = 92,
		MetalPad = 93,
		HaloPad = 94,
		SweepPad = 95,

		IceRain = 96,
		Soundtrack = 97,
		Crystal = 98,
		Atmosphere = 99,
		Brightness = 100,
		Goblin = 101,
		EchoDrops = 102,
		StarTheme = 103,

		Sitar = 104,
		Banjo = 105,
		Shamisen = 106,
		Koto = 107,
		Kalimba = 108,
		Bagpipe = 109,
		Fiddle = 110,
		Shanai = 111,

		TinkleBell = 112,
		Agogo = 113,
		SteelDrums = 114,
		Woodblock = 115,
		TaikoDrum = 116,
		MelodicTom = 117,
		SynthDrum = 118,
		ReverseCymbal = 119,

		GuitarFretNoise = 120,
		BreathNoise = 121,
		Seashore = 122,
		BirdTweet = 123,
		TelephoneRing = 124,
		Helicopter = 125,
		Applause = 126,
		Gunshot = 127,
	};
}

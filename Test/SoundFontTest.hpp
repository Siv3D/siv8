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
# include "Siv3DTest.hpp"
# include <numbers>

namespace SoundFontTest
{
	using Bytes = std::vector<Byte>;

	// In-memory SF2 with a single synthetic 1 kHz test signal. Each preset gets a
	// separate instrument, including when two entries share the same bank/program.
	struct Region
	{
		int32 firstKey = 0, lastKey = 127;
		int32 low = 0, high = 127;
		int32 mode = 1;
		int32 group = 0;
		int32 attackTimecents = -12000;
		int32 fixedKey = -1, fixedVelocity = -1;
		int32 attenuation = 0, rootKey = -1;
	};

	struct Preset
	{
		std::string_view name = "Probe";
		int32 bank = 0, program = 0;
		std::vector<Region> regions{ Region{} };
	};

	struct Buffer
	{
		Bytes data;

		void word(const int32 value)
		{
			data.push_back(static_cast<Byte>(value & 255));
			data.push_back(static_cast<Byte>((value >> 8) & 255));
		}

		void dword(const int32 value)
		{
			word(value);
			word(value >> 16);
		}

		void text(const std::string_view value, const size_t size)
		{
			const auto offset = data.size();
			data.resize(offset + size);
			std::memcpy(data.data() + offset, value.data(), value.size());
		}

		void generator(const int32 op, const int32 value)
		{
			word(op);
			word(value);
		}

		void chunk(const std::string_view id, const Buffer& content)
		{
			text(id, 4);
			dword(static_cast<int32>(content.data.size()));
			data.insert(data.end(), content.data.begin(), content.data.end());
			if (content.data.size() % 2)
			{
				data.push_back(Byte{});
			}
		}
	};

	inline Bytes MakeFont(const std::vector<Preset>& presets = { Preset{} }, const bool modulator = false,
		const int32 originalPitch = 60)
	{
		Buffer info, version, sdta, samples, pdta, phdr, pbag, pmod, pgen, inst, ibag, imod, igen, shdr;
		info.text("INFO", 4);
		version.generator(2, 1);
		info.chunk("ifil", version);

		sdta.text("sdta", 4);
		for (int32 i = 0; i < 1200; ++i)
		{
			samples.word(static_cast<int32>(std::round(16000 * std::sin(std::numbers::pi * i / 24))));
		}
		samples.data.resize(2 * (1200 + 46));
		sdta.chunk("smpl", samples);
		shdr.text("Signal", 20);
		shdr.dword(0);
		shdr.dword(1200);
		shdr.dword(96);
		shdr.dword(1056);
		shdr.dword(48000);
		shdr.word(originalPitch);
		shdr.generator(0, 1);
		shdr.text("EOS", 46);

		int32 index = 0, zone = 0;
		for (const auto& preset : presets)
		{
			phdr.text(preset.name, 20);
			phdr.generator(preset.program, preset.bank);
			phdr.word(index);
			phdr.data.resize(phdr.data.size() + 12);
			pbag.generator(index, 0);
			pgen.generator(41, index);
			inst.text("Instrument", 20);
			inst.word(zone);
			for (const auto& region : preset.regions)
			{
				ibag.generator(static_cast<int32>(igen.data.size() / 4), (modulator && zone));
				igen.generator(43, (region.firstKey + region.lastKey * 256));
				igen.generator(44, (region.low + region.high * 256));
				if (region.attackTimecents != -12000) { igen.generator(34, region.attackTimecents); }
				igen.generator(38, -3600);
				if (region.fixedKey >= 0) { igen.generator(46, region.fixedKey); }
				if (region.fixedVelocity >= 0) { igen.generator(47, region.fixedVelocity); }
				if (region.attenuation) { igen.generator(48, region.attenuation); }
				igen.generator(54, region.mode);
				igen.generator(57, region.group);
				if (region.rootKey >= 0) { igen.generator(58, region.rootKey); }
				igen.generator(53, 0);
				++zone;
			}
			++index;
		}
		phdr.text("EOP", 24);
		phdr.word(index);
		phdr.data.resize(phdr.data.size() + 12);
		pbag.generator(index, 0);
		pgen.dword(0);
		pmod.data.resize(10);
		inst.text("EOI", 20);
		inst.word(zone);
		ibag.generator(static_cast<int32>(igen.data.size() / 4), modulator);
		igen.dword(0);
		if (modulator)
		{
			imod.generator(148, 17);
			imod.word(500);
			imod.dword(0);
		}
		imod.data.resize(imod.data.size() + 10);
		pdta.text("pdta", 4);
		pdta.chunk("phdr", phdr);
		pdta.chunk("pbag", pbag);
		pdta.chunk("pmod", pmod);
		pdta.chunk("pgen", pgen);
		pdta.chunk("inst", inst);
		pdta.chunk("ibag", ibag);
		pdta.chunk("imod", imod);
		pdta.chunk("igen", igen);
		pdta.chunk("shdr", shdr);
		Buffer bank, riff;
		bank.text("sfbk", 4);
		bank.chunk("LIST", info);
		bank.chunk("LIST", sdta);
		bank.chunk("LIST", pdta);
		riff.chunk("RIFF", bank);
		return std::move(riff.data);
	}

	inline float Peak(const Wave& wave, const size_t begin, const size_t end)
	{
		float peak = 0.0f;
		for (size_t i = begin; i < end; ++i)
		{
			peak = std::max(peak, std::abs(wave[i].left));
		}
		return peak;
	}
}

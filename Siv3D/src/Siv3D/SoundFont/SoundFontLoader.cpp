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

# include "SoundFontDetail.hpp"
# include <Siv3D/BinaryFileReader.hpp>
# include <Siv3D/Compression.hpp>
# include <Siv3D/FileSystem.hpp>
# include <Siv3D/Resource.hpp>
# include <Siv3D/Unicode.hpp>
# include <algorithm>
# include <cstring>
# include <limits>

namespace s3d
{
	namespace
	{
		using namespace detail::soundfont;
		using Bytes = std::span<const Byte>;

		// The synthesizer takes a signed byte count and decodes 16-bit samples to float.
		constexpr size_t MaxInputBytes = std::numeric_limits<int>::max();
		constexpr size_t MaxSampleBytes = (1ull << 30);
		constexpr size_t MaxRegions = (1ull << 20);

		[[noreturn]]
		void Fail(const StringView message, const size_t offset, const Code code = Code::InvalidFont)
		{
			auto error = MakeError(code, message);
			error.byteOffset = offset;
			throw error;
		}

		template <class T>
		T Read(const Bytes bytes, const size_t pos)
		{
			T result;
			std::memcpy(&result, bytes.data() + pos, sizeof(T));
			return result;
		}

		std::string_view ID(const Bytes bytes)
		{
			return { reinterpret_cast<const char*>(bytes.data()), 4 };
		}

		struct Table
		{
			std::string_view tag;
			size_t stride;
			Bytes bytes{};
			size_t offset = 0;

			size_t size() const
			{
				return (bytes.size() / stride);
			}

			uint16 word(const size_t row, const size_t field = 0) const
			{
				return Read<uint16>(bytes, (row * stride + field));
			}

			void validateIndices(const size_t field, const Table& target) const
			{
				size_t previous = 0;
				for (size_t i = 0; i < size(); ++i)
				{
					const auto index = word(i, field);
					if ((index < previous) || (target.size() <= index))
					{
						Fail(U"Invalid SoundFont table index.", (offset + i * stride + field));
					}
					previous = index;
				}
			}
		};

		struct FontFile
		{
			Bytes input;
			Bytes samples{};
			Table phdr{ "phdr", 38 }, pbag{ "pbag", 4 }, pmod{ "pmod", 10 }, pgen{ "pgen", 4 };
			Table inst{ "inst", 22 }, ibag{ "ibag", 4 }, imod{ "imod", 10 }, igen{ "igen", 4 }, shdr{ "shdr", 46 };
			uint64 modulators = 0;
			uint64 invalidOriginalPitches = 0;

			template <class F>
			void chunks(Bytes region, F&& visit) const
			{
				while (not region.empty())
				{
					const size_t offset = (region.data() - input.data());
					if (region.size() < 8)
					{
						Fail(U"Truncated SoundFont chunk header.", offset);
					}
					const size_t size = Read<uint32>(region, 4);
					const size_t padded = (size + (size % 2));
					if (region.size() - 8 < padded)
					{
						Fail(U"Truncated SoundFont chunk.", offset);
					}
					visit(ID(region), region.subspan(8, size), (offset + 8));
					region = region.subspan(8 + padded);
				}
			}

			void parse()
			{
				if ((input.size() < 12) || (ID(input) != "RIFF"))
				{
					Fail(U"Expected a RIFF SoundFont.", 0);
				}
				if (ID(input.subspan(8)) != "sfbk")
				{
					Fail(U"Expected an SF2 sound bank.", 8, Code::UnsupportedFormat);
				}
				const size_t size = Read<uint32>(input, 4);
				if ((size < 4) || (input.size() - 8 < size))
				{
					Fail(U"Invalid SoundFont RIFF size.", 4);
				}

				const std::array tables{ &phdr, &pbag, &pmod, &pgen, &inst, &ibag, &imod, &igen, &shdr };
				chunks(input.subspan(12, size - 4), [&](const std::string_view tag, const Bytes list, const size_t pos)
				{
					if (tag != "LIST")
					{
						if ((tag == "RIFF") || (tag == "pdta") || (tag == "sdta"))
						{
							Fail(U"Invalid SoundFont list.", pos);
						}
						return;
					}
					if (list.size() < 4)
					{
						Fail(U"Missing SoundFont list type.", pos);
					}
					const auto type = ID(list);
					chunks(list.subspan(4), [&](const std::string_view id, const Bytes data, const size_t offset)
					{
						if ((id == "LIST") || (id == "RIFF"))
						{
							Fail(U"Unexpected nested SoundFont list.", offset);
						}
						if ((type == "INFO") && (id == "ifil") && ((data.size() < 4) || (Read<uint16>(data, 0) != 2)))
						{
							Fail(U"Only SoundFont version 2 is supported.", offset, Code::UnsupportedFormat);
						}
						if ((type == "sdta") && (id == "smpl"))
						{
							if ((data.size() >= 4) && (ID(data) == "OggS"))
							{
								Fail(U"Compressed SoundFont samples are unsupported.", offset, Code::UnsupportedFormat);
							}
							if (data.empty() || (data.size() % 2) || not samples.empty())
							{
								Fail(U"Invalid SoundFont PCM data.", offset);
							}
							if ((data.size() / 2) > (MaxSampleBytes / sizeof(float)))
							{
								Fail(U"SoundFont sample memory limit exceeded.", offset, Code::ResourceLimit);
							}
							samples = data;
						}
						if (type == "pdta")
						{
							for (Table* table : tables)
							{
								if (table->tag != id)
								{
									continue;
								}
								if (table->offset || data.empty() || (data.size() % table->stride))
								{
									Fail(U"Invalid or duplicate SoundFont table.", offset);
								}
								table->offset = offset;
								table->bytes = data;
								if (table->size() > 65'536)
								{
									Fail(U"SoundFont table is too large.", offset, Code::ResourceLimit);
								}
							}
						}
					});
				});

				if (samples.empty() || std::ranges::any_of(tables, [](const Table* table) { return table->bytes.empty(); }))
				{
					Fail(U"Missing SoundFont samples or preset tables.", 12);
				}
				if (phdr.size() == 1)
				{
					Fail(U"SoundFont has no presets.", phdr.offset, Code::NoUsablePreset);
				}
				phdr.validateIndices(24, pbag);
				inst.validateIndices(20, ibag);
				pbag.validateIndices(0, pgen);
				pbag.validateIndices(2, pmod);
				ibag.validateIndices(0, igen);
				ibag.validateIndices(2, imod);
				modulators = ((pbag.word(pbag.size() - 1, 2) - pbag.word(0, 2))
					+ (ibag.word(ibag.size() - 1, 2) - ibag.word(0, 2)));
				validateSamples();
				validateGenerators(igen, ibag, 53, shdr);
				validateGenerators(pgen, pbag, 41, inst);
			}

			void validateSamples()
			{
				for (size_t i = 0; (i + 1) < shdr.size(); ++i)
				{
					const auto row = shdr.bytes.subspan(i * shdr.stride);
					const size_t pos = (shdr.offset + i * shdr.stride);
					const auto type = Read<uint16>(row, 44);
					if (type & (0x8000 | 0x10))
					{
						Fail(U"Unsupported SoundFont sample encoding.", pos, Code::UnsupportedFormat);
					}
					const uint32 start = Read<uint32>(row, 20);
					const uint8 pitch = Read<uint8>(row, 40);
					if ((127 < pitch) && (pitch < 255))
					{
						++invalidOriginalPitches;
					}
					const uint32 end = Read<uint32>(row, 24);
					if ((end <= start) || ((samples.size() / 2) < end) || !Read<uint32>(row, 36)
						|| ((type & 0xE) && (Read<uint16>(row, 42) >= (shdr.size() - 1))))
					{
						Fail(U"Invalid SoundFont sample header.", pos);
					}
				}
			}

			// Bound the expansion caused by reusing one instrument in many preset zones.
			void validateGenerators(const Table& gen, const Table& bag, const uint16 link, const Table& target) const
			{
				size_t regions = 0, visits = 0;
				for (size_t i = 0; (i + 1) < bag.size(); ++i)
				{
					const auto end = bag.word(i + 1);
					for (size_t j = bag.word(i); j < end; ++j)
					{
						const auto op = gen.word(j);
						const auto value = gen.word(j, 2);
						const size_t pos = (gen.offset + j * gen.stride);
						if (((op == 43) || (op == 44)) && ((value & 0x8080) || ((value & 0xFF) > (value >> 8))))
						{
							Fail(U"Invalid SoundFont key or velocity range.", pos);
						}
						if (op != link)
						{
							continue;
						}
						if (((j + 1) != end) || ((target.size() - 1) <= value))
						{
							Fail(U"Invalid instrument or sample reference.", pos);
						}
						if (link == 41)
						{
							const auto first = inst.word(value, 20);
							const auto last = inst.word(value + 1, 20);
							regions += (last - first);
							visits += (ibag.word(last) - ibag.word(first));
							if ((MaxRegions < regions) || ((MaxRegions * 64) < visits))
							{
								Fail(U"SoundFont region limit exceeded.", pos, Code::ResourceLimit);
							}
						}
					}
				}
			}

			String name(const size_t index) const
			{
				const auto first = reinterpret_cast<const char*>(phdr.bytes.data() + index * phdr.stride);
				const auto last = std::find(first, first + 20, '\0');
				return Unicode::FromUTF8({ first, static_cast<size_t>(last - first) });
			}
		};
	}

	SoundFont::SoundFont(std::shared_ptr<const Data> data)
		: m_data{ std::move(data) } {}

	Result<SoundFont, SoundFontError> SoundFont::LoadDefault(const SoundFontAttenuation attenuation)
	{
		try
		{
			const FilePath path = Resource(U"engine/soundfont/GMGSx.sf2.zstdcmp");
			if (not FileSystem::Exists(path))
			{
				return Err{ MakeError(Code::OpenFailed, U"The default SoundFont (GMGSx) is not bundled with this application.") };
			}

			Blob bytes;
			bytes.reserve(4ull << 20); // GMGSx expands to just under 4 MiB.
			if (not Compression::DecompressFile(path, bytes))
			{
				return Err{ MakeError(Code::ReadFailed, U"Cannot decompress the default SoundFont (GMGSx).") };
			}
			return Load(bytes.subspan(0), attenuation);
		}
		catch (const std::bad_alloc&)
		{
			return Err{ ResourceLimit() };
		}
	}

	Result<SoundFont, SoundFontError> SoundFont::Load(const FilePathView path, const SoundFontAttenuation attenuation)
	{
		BinaryFileReader reader{ path };
		if (not reader)
		{
			return Err{ MakeError(Code::OpenFailed, U"Cannot open the SoundFont file.") };
		}
		return Load(reader, attenuation);
	}

	Result<SoundFont, SoundFontError> SoundFont::Load(IReader& reader, const SoundFontAttenuation attenuation)
	{
		const auto pos = reader.getPos();
		const auto size = reader.size();
		if ((pos < 0) || (size < pos) || (not reader.isOpen()))
		{
			return Err{ MakeError(Code::ReadFailed, U"Cannot read the SoundFont stream.") };
		}
		const auto length = static_cast<size_t>(size - pos);
		if (MaxInputBytes < length)
		{
			return Err{ MakeError(Code::ResourceLimit, U"SoundFont input is too large.") };
		}
		try
		{
			auto data = std::make_unique_for_overwrite<Byte[]>(length);
			if (not reader.readFully(data.get(), static_cast<int64>(length)))
			{
				return Err{ MakeError(Code::ReadFailed, U"Incomplete SoundFont stream.") };
			}
			return Load(std::span<const Byte>{ data.get(), length }, attenuation);
		}
		catch (const std::bad_alloc&)
		{
			return Err{ ResourceLimit() };
		}
	}

	Result<SoundFont, SoundFontError> SoundFont::Load(const std::span<const Byte> bytes, const SoundFontAttenuation attenuation)
	{
		if (MaxInputBytes < bytes.size())
		{
			return Err{ MakeError(Code::ResourceLimit, U"SoundFont input is too large.") };
		}
		try
		{
			FontFile file{ bytes };
			file.parse();
			auto data = std::make_shared<Data>();
			data->source.reset(tsf_load_memory(bytes.data(), static_cast<int>(bytes.size())));
			if (not data->source)
			{
				return Err{ MakeError(Code::InvalidFont, U"Failed to decode the SoundFont regions.") };
			}

			if (attenuation == SoundFontAttenuation::EMU)
			{
				tsfb_apply_emu_attenuation(data->source.get());
			}
			using Kind = SoundFontDiagnostic::Kind;
			if (file.invalidOriginalPitches)
			{
				data->diagnostics.push_back({ Kind::InvalidOriginalPitch, none, none, file.invalidOriginalPitches });
			}
			if (file.modulators)
			{
				data->diagnostics.push_back({ Kind::UnsupportedModulator, none, none, file.modulators });
			}
			Optional<SoundFontPreset> previous;
			const auto count = tsf_get_presetcount(data->source.get());
			for (int32 i = 0; i < count; ++i)
			{
				const auto info = tsfb_preset(data->source.get(), i);
				const auto index = static_cast<uint32>(info.headerIndex);
				const SoundFontPreset preset{ info.bank, info.program };
				if (previous == preset)
				{
					data->diagnostics.push_back({ Kind::ShadowedPreset, index, preset, 1 });
				}
				else if ((128 < info.bank) || (127 < info.program) || (not info.playable))
				{
					data->diagnostics.push_back({ Kind::UnplayablePreset, index, preset, 1 });
				}
				else
				{
					data->presets.push_back({ preset, file.name(index) });
					data->indices.push_back(i);
				}
				previous = preset;
			}
			if (data->presets.empty())
			{
				return Err{ MakeError(Code::NoUsablePreset, U"SoundFont has no playable presets.") };
			}
			return SoundFont{ std::move(data) };
		}
		catch (const SoundFontError& error)
		{
			return Err{ error };
		}
		catch (const std::bad_alloc&)
		{
			return Err{ ResourceLimit() };
		}
	}
}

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
# include <Siv3D/WaveProcessing.hpp>
# include <Siv3D/detail/WaveTime.hpp>
# include <algorithm>
# include <cmath>
# include <limits>

namespace s3d
{
	namespace detail::soundfont
	{
		Result<size_t, SoundFontError> OutputLimit(const uint32 sampleRate, const double gain, const double pan,
			const Duration tail, const uint64 maxOutputBytes)
		{
			if ((sampleRate < 8'000) || (192'000 < sampleRate))
			{
				return Err{ MakeError(Code::UnsupportedSampleRate, U"SoundFont requires a sample rate between 8000 and 192000 Hz.") };
			}
			if ((not std::isfinite(gain)) || (gain < 0) || (std::numeric_limits<float>::max() < gain)
				|| (not std::isfinite(pan)) || (1 < std::abs(pan))
				|| (not std::isfinite(tail.count())) || (tail.count() < 0))
			{
				return Err{ MakeError(Code::InvalidArgument, U"Invalid SoundFont gain, pan or tail.") };
			}
			constexpr auto MaxBytes = static_cast<uint64>(std::numeric_limits<ptrdiff_t>::max());
			return static_cast<size_t>(std::min(MaxBytes, maxOutputBytes) / sizeof(Wave::value_type));
		}

		Result<size_t, SoundFontError> EndFrame(const Duration time, const uint32 sampleRate, const size_t limit)
		{
			const double frames = (time.count() * sampleRate);
			if (frames <= (static_cast<double>(limit) + 1))
			{
				const size_t rounded = RoundWaveFrames(frames);
				if (rounded <= limit)
				{
					return rounded;
				}
			}
			return Err{ MakeError(Code::OutputTooLarge, U"SoundFont output exceeds the size limit.") };
		}

		WaveRenderer::WaveRenderer(tsf* const source, Wave& output, const double gain, const double pan)
			: synth{ source }
			, wave{ output }
			, left{ static_cast<float>(gain * (1.0 - std::max(0.0, pan))) }
			, right{ static_cast<float>(gain * (1.0 + std::min(0.0, pan))) } {}

		void WaveRenderer::renderTo(const size_t end)
		{
			constexpr size_t Block = 512;
			float buffer[Block * 2];
			while (position < end)
			{
				const size_t count = std::min(Block, (end - position));
				tsf_render_float(synth, buffer, static_cast<int>(count));
				auto* out = (wave.data() + position);
				for (size_t i = 0; i < count; ++i)
				{
					out[i] = { (buffer[i * 2] * left), (buffer[i * 2 + 1] * right) };
				}
				position += count;
			}
		}

		bool WaveRenderer::renderTail(const size_t end, const bool natural)
		{
			if (not natural)
			{
				renderTo(end);
				return false;
			}

			while (tsf_active_voice_count(synth))
			{
				if (position == end)
				{
					return true;
				}
				const size_t next = std::min((position + 64), end);
				wave.resize(next);
				renderTo(next);
			}
			return false;
		}
	}

	using namespace detail::soundfont;

	SoundFontPreset SoundFontPreset::GM(const GMInstrument instrument) noexcept
	{
		return { 0, static_cast<int32>(instrument) };
	}

	SoundFontPreset SoundFontPreset::DrumKit(const int32 program) noexcept
	{
		return { 128, program };
	}

	SoundFontTail::SoundFontTail(const Mode mode, const Duration length) noexcept
		: m_mode{ mode }
		, m_length{ length } {}

	SoundFontTail SoundFontTail::None() noexcept
	{
		return { Mode::Cut, Duration::zero() };
	}

	SoundFontTail SoundFontTail::Fixed(const Duration duration) noexcept
	{
		return { Mode::Fixed, duration };
	}

	SoundFontTail SoundFontTail::Natural(const Duration limit) noexcept
	{
		return { Mode::Natural, limit };
	}

	std::unique_ptr<tsf, SoundFont::Data::CloseCopy> SoundFont::Data::makeSynth(const uint32 sampleRate) const
	{
		const std::lock_guard lock{ mutex };
		tsf* copy = tsf_copy(source.get());
		if (copy)
		{
			tsf_set_output(copy, TSF_STEREO_INTERLEAVED, static_cast<int>(sampleRate));
		}
		return std::unique_ptr<tsf, CloseCopy>{ copy, CloseCopy{ mutex } };
	}

	int32 SoundFont::Data::presetIndex(const SoundFontPreset preset) const noexcept
	{
		const auto it = std::lower_bound(presets.begin(), presets.end(), preset,
			[](const SoundFontPresetInfo& item, const SoundFontPreset value)
			{
				return (item.preset.bank == value.bank) ? (item.preset.program < value.program) : (item.preset.bank < value.bank);
			});
		return ((it != presets.end()) && (it->preset == preset)) ? indices[it - presets.begin()] : -1;
	}

	std::span<const SoundFontPresetInfo> SoundFont::presets() const& noexcept
	{
		return m_data->presets;
	}

	std::span<const SoundFontDiagnostic> SoundFont::diagnostics() const& noexcept
	{
		return m_data->diagnostics;
	}

	bool SoundFont::hasPreset(const SoundFontPreset preset) const noexcept
	{
		return (0 <= m_data->presetIndex(preset));
	}

	Result<SoundFontPreset, SoundFontError> SoundFont::findPreset(const StringView name) const
	{
		Optional<SoundFontPreset> found;
		for (const auto& item : m_data->presets)
		{
			if ((not name.empty()) && (item.name == name))
			{
				if (found)
				{
					return Err{ MakeError(Code::AmbiguousPresetName, U"Multiple SoundFont presets have this name.") };
				}
				found = item.preset;
			}
		}
		if (not found)
		{
			return Err{ MakeError(Code::PresetNotFound, U"SoundFont preset name was not found.") };
		}
		return *found;
	}

	bool SoundFont::hasMatchingRegion(const SoundFontPreset preset, const int32 key, const int32 velocity) const noexcept
	{
		const auto index = m_data->presetIndex(preset);
		return ((0 <= index) && (0 <= key) && (key <= 127) && (1 <= velocity) && (velocity <= 127)
			&& tsfb_matches(m_data->source.get(), index, key, velocity));
	}

	Result<SoundFontNoteResult, SoundFontError> SoundFont::renderNote(const int32 key,
		const Duration gate, const SoundFontNoteOptions& options) const
	{
		SoundFontNoteResult result;
		if (auto status = renderNote(key, gate, result, options); not status)
		{
			return Err{ std::move(status.error()) };
		}
		return result;
	}

	Result<SoundFontNoteResult, SoundFontError> SoundFont::renderNote(const SoundFontPreset preset,
		const int32 key, const Duration gate, const SoundFontNoteOptions& options) const
	{
		SoundFontNoteResult result;
		if (auto status = renderNote(preset, key, gate, result, options); not status)
		{
			return Err{ std::move(status.error()) };
		}
		return result;
	}

	Result<SoundFontNoteResult, SoundFontError> SoundFont::renderNote(const GMInstrument instrument,
		const int32 key, const Duration gate, const SoundFontNoteOptions& options) const
	{
		return renderNote(SoundFontPreset::GM(instrument), key, gate, options);
	}

	Result<void, SoundFontError> SoundFont::renderNote(const int32 key, const Duration gate,
		SoundFontNoteResult& dst, const SoundFontNoteOptions& options) const
	{
		if (m_data->presets.size() != 1)
		{
			return Err{ MakeError(Code::PresetRequired, U"Specify a SoundFont preset for this bank.") };
		}
		return renderNote(m_data->presets.front().preset, key, gate, dst, options);
	}

	Result<void, SoundFontError> SoundFont::renderNote(const GMInstrument instrument, const int32 key,
		const Duration gate, SoundFontNoteResult& dst, const SoundFontNoteOptions& options) const
	{
		return renderNote(SoundFontPreset::GM(instrument), key, gate, dst, options);
	}

	Result<void, SoundFontError> SoundFont::renderNote(const SoundFontPreset preset, const int32 key,
		const Duration gate, SoundFontNoteResult& dst, const SoundFontNoteOptions& options) const
	{
		const auto duration = options.tail.m_length;
		const auto limit = OutputLimit(options.sampleRate, options.gain, options.pan, duration, options.maxOutputBytes);
		if (not limit)
		{
			return Err{ limit.error() };
		}
		if ((key < 0) || (127 < key))
		{
			auto error = MakeError(Code::KeyOutOfRange, U"SoundFont key must be in [0, 127].", preset);
			error.key = key;
			return Err{ std::move(error) };
		}
		if ((options.velocity < 1) || (127 < options.velocity) || (not std::isfinite(options.tuningCents))
			|| (1'200 < std::abs(options.tuningCents)) || (not std::isfinite(gate.count())) || (gate.count() <= 0))
		{
			return Err{ MakeError(Code::InvalidArgument, U"Invalid SoundFont velocity, tuning or gate.", preset) };
		}
		const auto end = EndFrame((gate + duration), options.sampleRate, *limit);
		if (not end)
		{
			return Err{ end.error() };
		}
		const size_t keyUp = detail::WaveFrameCount(gate, options.sampleRate);
		if (not keyUp)
		{
			return Err{ MakeError(Code::InvalidArgument, U"SoundFont gate is shorter than one output frame.", preset) };
		}
		const int32 index = m_data->presetIndex(preset);
		if (index < 0)
		{
			return Err{ MakeError(Code::PresetNotFound, U"SoundFont preset was not found.", preset) };
		}
		if (not tsfb_matches(m_data->source.get(), index, key, options.velocity))
		{
			auto error = MakeError(Code::NoMatchingRegion, U"No region matches this key and velocity.", preset);
			error.key = key;
			return Err{ std::move(error) };
		}

		auto synth = m_data->makeSynth(options.sampleRate);
		if ((not synth) || (not tsf_channel_set_presetindex(synth.get(), 0, index))
			|| (not tsf_channel_set_tuning(synth.get(), 0, static_cast<float>(options.tuningCents / 100.0)))
			|| (not tsf_channel_note_on_id(synth.get(), 0, key, (options.velocity / 127.0f), 0)))
		{
			return Err{ ResourceLimit() };
		}

		try
		{
			const bool natural = (options.tail.m_mode == SoundFontTail::Mode::Natural);
			dst.wave.setSampleRate(options.sampleRate);
			dst.wave.resize(natural ? keyUp : *end);
			dst.keyUpFrame = keyUp;
			WaveRenderer renderer{ synth.get(), dst.wave, options.gain, options.pan };
			renderer.renderTo(keyUp);
			tsf_channel_note_off_id(synth.get(), 0, key, 0);
			dst.tailLimited = renderer.renderTail(*end, natural);
			return {};
		}
		catch (const std::bad_alloc&)
		{
			dst = {};
			return Err{ ResourceLimit() };
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	Wave::Note
	//
	////////////////////////////////////////////////////////////////

	Wave Wave::Note(const GMInstrument instrument, const int32 key, const Duration noteOn, const int32 velocity)
	{
		return Note(instrument, key, noteOn, Milliseconds{ 500 }, velocity);
	}

	Wave Wave::Note(const GMInstrument instrument, const int32 key, const Duration noteOn, const Duration tailLimit, const int32 velocity)
	{
		const auto font = SoundFont::LoadDefault();
		SoundFontNoteResult note;
		if ((not font) || (not font->renderNote(instrument, key, noteOn, note,
			{ .velocity = velocity, .tail = SoundFontTail::Natural(tailLimit) })))
		{
			return{};
		}

		Wave& wave = note.wave;
		if (note.tailLimited)
		{
			wave.fadeOut(wave.size() - note.keyUpFrame);
		}

		const auto range = WaveProcessing::NonSilentRange(wave);
		if (not range)
		{
			return{};
		}

		// 余分な容量が大きいときは、先頭を詰めてから再確保する代わりに必要な区間だけをコピーする。
		const size_t length = (range->end - range->begin);
		if ((wave.capacity() - length) > (length / 4))
		{
			return wave.slice(range->begin, length);
		}
		return std::move(wave).slice(range->begin, length);
	}
}

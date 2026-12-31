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
# include <mutex>
# include <Siv3D/SoundFont.hpp>
# include <ThirdParty/TinySoundFont/tsf.h>
# include <ThirdParty/TinySoundFont/tsf_bank.h>

namespace s3d
{
	struct SoundFont::Data
	{
		struct CloseCopy
		{
			std::mutex& mutex;

			void operator ()(tsf* synth) const
			{
				const std::lock_guard lock{ mutex };
				tsf_close(synth);
			}
		};

		std::unique_ptr<tsf, decltype(&tsf_close)> source{ nullptr, tsf_close };
		Array<SoundFontPresetInfo> presets;
		Array<int32> indices;
		Array<SoundFontDiagnostic> diagnostics;

		// Only the shared reference count in tsf_copy / tsf_close needs serialization.
		mutable std::mutex mutex;

		[[nodiscard]]
		std::unique_ptr<tsf, CloseCopy> makeSynth(uint32 sampleRate) const;

		[[nodiscard]]
		int32 presetIndex(SoundFontPreset preset) const noexcept;
	};

	namespace detail::soundfont
	{
		using Code = SoundFontErrorCode;

		[[nodiscard]]
		inline SoundFontError MakeError(const Code code, const StringView message, Optional<SoundFontPreset> preset = none)
		{
			return { code, String{ message }, preset, none, none, none, none, none };
		}

		[[nodiscard]]
		inline SoundFontError ResourceLimit()
		{
			return MakeError(Code::ResourceLimit, U"SoundFont synthesis exceeded the voice or memory limit.");
		}

		[[nodiscard]]
		Result<size_t, SoundFontError> OutputLimit(uint32 sampleRate, double gain, double pan, Duration tail, uint64 maxOutputBytes);

		// Convert the unrounded end time plus tail in one operation. The score boundary
		// itself is shared with the timeline and may have been computed in integer ticks.
		[[nodiscard]]
		Result<size_t, SoundFontError> EndFrame(Duration time, uint32 sampleRate, size_t limit);

		struct WaveRenderer
		{
			tsf* synth;
			Wave& wave;
			float left, right;
			size_t position = 0;

			WaveRenderer(tsf* synth, Wave& wave, double gain, double pan);
			void renderTo(size_t end);
			[[nodiscard]] bool renderTail(size_t end, bool natural);
		};
	}
}

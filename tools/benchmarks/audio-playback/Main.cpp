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

# include <Siv3D/Audio/AudioPlaybackSystem.hpp>
# include <Siv3D/Audio/AudioStream.hpp>
# include <Siv3D/AudioTrack.hpp>
# include <Siv3D/BinaryFileReader.hpp>
# include <Siv3D/SoundEffect.hpp>
# include <algorithm>
# include <array>
# include <atomic>
# include <charconv>
# include <cmath>
# include <cstdio>
# include <filesystem>
# include <numbers>
# include <stdexcept>
# include <string>
# include <string_view>
# include <thread>
# include <utility>
# if SIV3D_PLATFORM(WINDOWS)
#	include <Siv3D/Windows/Windows.hpp>
#	include <mmdeviceapi.h>
#	include <audioclient.h>
#	include <psapi.h>
#	include <wrl/client.h>
# else
#	include <sys/resource.h>
# endif

namespace
{
	using namespace s3d;
	using namespace std::chrono_literals;
	using Clock = std::chrono::steady_clock;
	using Player = s3d::detail::AudioPlaybackSystem;
	using Stream = s3d::detail::AudioStream;
	using Loop = s3d::detail::AudioLoop;
	using Mixer = s3d::detail::AudioMixer;
	constexpr uint32 Rate = Mixer::SampleRate;

	double Seconds(Clock::duration duration)
	{
		return std::chrono::duration<double>{ duration }.count();
	}

	// One output, one callback at a time. Only inspect these fields after device teardown.
	struct Measurements
	{
		std::array<uint32, 16384> microseconds{};
		uint64 calls = 0, frames = 0, overBudget = 0;
		uint32 minBlock = UINT32_MAX, maxBlock = 0;
		Clock::time_point last{};
		double maxGap = 0, total = 0, worst = 0;
		float peak = 0;
		bool invalid = false;

		void record(Clock::time_point start, double cost, const float* output, uint32 count) noexcept
		{
			if (calls)
			{
				maxGap = std::max(maxGap, Seconds(start - last));
			}
			last = start;
			++calls;
			frames += count;
			minBlock = std::min(minBlock, count);
			maxBlock = std::max(maxBlock, count);
			total += cost;
			worst = std::max(worst, cost);
			overBudget += (count && (count < cost * Rate));
			++microseconds[std::min(static_cast<size_t>(cost * 1e6), microseconds.size() - 1)];
			for (size_t i = 0; i < (2 * size_t{ count }); ++i)
			{
				invalid |= (not std::isfinite(output[i]));
				peak = std::max(peak, std::abs(output[i]));
			}
		}

		void report() const
		{
			uint64 sum = 0;
			size_t p99 = 0;
			while ((p99 < microseconds.size()) && (100 * sum < 99 * calls))
			{
				sum += microseconds[p99++];
			}
			std::printf("callbacks=%llu frames=%llu block_min=%u block_max=%u peak=%.8f invalid=%d\n",
				static_cast<unsigned long long>(calls), static_cast<unsigned long long>(frames), (calls ? minBlock : 0), maxBlock, peak, invalid);
			std::printf("render_us_mean=%.3f p99_us_lt=%s%zu render_us_max=%.3f over_budget=%llu max_interval_ms=%.3f\n",
				(calls ? total * 1e6 / static_cast<double>(calls) : 0), (p99 == microseconds.size() ? "overflow_" : ""), p99,
				worst * 1e6, static_cast<unsigned long long>(overBudget), maxGap * 1e3);
		}
	};

	Measurements stats;
	std::atomic<uint32> routes{ 0 }, stops{ 0 };
	ma_device_data_proc render;
	ma_device_notification_proc notify;

	// For silent probes only. The first sample of each marker is nonzero.
	// A reopen joins the previous device's callbacks before replacing its marker.
	bool silent = false;
	ma_device* currentOutput = nullptr;
	struct Marker
	{
		Clock::time_point ready{};
		float left = 0, right = 0;
	} marker;

	// A seek target can start with silence in an already audible mix. Timestamp the
	// first callback that consumes it. The stream outlives the playback system.
	std::atomic<const Stream*> pendingStream{ nullptr };
	Clock::time_point firstConsumption{};

	// The worker serializes batches per stream. Read and reset a stream's
	// counters only after detachment. Set the pointer table before starting it.
	struct DecodeTimes
	{
		uint64 seekBatches = 0, fillBatches = 0;
		Clock::time_point lastEnd{};
		Clock::duration longestSeek{}, longestFill{}, longestGap{};
	};
	std::array<const Stream*, 8> measuredStreams{};
	std::array<DecodeTimes, measuredStreams.size()> decodeTimes{};

	bool measureWait = false;
	void RecordWaitBatch(size_t index, bool seeking, uint32 written, Clock::time_point start, Clock::time_point end) noexcept;
	void FinishWaitBlock(Clock::time_point start, Clock::time_point end, const float* pcm, uint32 count) noexcept;

	void RecordBatch(const Stream& stream, bool seeking, uint32 written, Clock::time_point start, Clock::time_point end) noexcept
	{
		const auto it = std::ranges::find(measuredStreams, &stream);
		if (it == measuredStreams.end())
		{
			return;
		}
		const size_t index = (it - measuredStreams.begin());
		if (measureWait)
		{
			RecordWaitBatch(index, seeking, written, start, end);
		}
		auto& times = decodeTimes[index];
		if (times.lastEnd != Clock::time_point{})
		{
			times.longestGap = std::max(times.longestGap, start - times.lastEnd);
		}
		times.lastEnd = end;
		++(seeking ? times.seekBatches : times.fillBatches);
		auto& longest = (seeking ? times.longestSeek : times.longestFill);
		longest = std::max(longest, end - start);
	}

	// A single change of the default device can produce multiple notifications.
	// Take a snapshot on actual output, then query the matching endpoint on the control thread.
	struct Endpoint
	{
		ma_device_id id;
		uint32 backendHz, period;
	# if SIV3D_PLATFORM(WINDOWS)
		uint32 buffer;
	# endif
		bool converting;
		uint64 frame;
		double intervalMs;

		static auto Key(const ma_device_id& id)
		{
		# if SIV3D_PLATFORM(WINDOWS)
			return std::wstring_view{ id.wasapi };
		# else
			return std::string_view{ id.coreaudio };
		# endif
		}

		auto key() const
		{
			return Key(id);
		}
	};

	std::array<Endpoint, 64> outputs;
	std::atomic<size_t> published{ 0 };

	void Observe(const ma_device& device, const Clock::time_point start) noexcept
	{
		const size_t index = published.load(std::memory_order_relaxed);
		if (index == outputs.size())
		{
			return;
		}
		const auto& p = device.playback;
		if (index && (outputs[index - 1].key() == Endpoint::Key(p.id)) && (outputs[index - 1].backendHz == p.internalSampleRate))
		{
			return;
		}
		auto& entry = outputs[index];
		entry.id = p.id;
		entry.backendHz = p.internalSampleRate;
		entry.period = p.internalPeriodSizeInFrames;
		entry.converting = p.converter.hasResampler;
		entry.frame = stats.frames;
		entry.intervalMs = (index ? (Seconds(start - stats.last) * 1e3) : 0.0);
	# if SIV3D_PLATFORM(WINDOWS)
		entry.buffer = device.wasapi.actualBufferSizeInFramesPlayback;
	# endif
		published.store(index + 1, std::memory_order_release);
	}

	void ReportEndpoint(const Endpoint& entry)
	{
		std::printf("output=%s callback_frame=%llu backend_hz=%u period=%u ma_resampler=%d route_interval_ms=%.3f",
			(entry.key() == outputs.front().key() ? "initial" : "other"),
			static_cast<unsigned long long>(entry.frame), entry.backendHz, entry.period, entry.converting, entry.intervalMs);
	# if SIV3D_PLATFORM(WINDOWS)
		// WASAPI may accept 48 kHz and resample downstream of miniaudio.
		Microsoft::WRL::ComPtr<IMMDeviceEnumerator> devices;
		Microsoft::WRL::ComPtr<IMMDevice> endpoint;
		Microsoft::WRL::ComPtr<IAudioClient> client;
		WAVEFORMATEX* format = nullptr;
		HRESULT hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(devices.GetAddressOf()));
		if (SUCCEEDED(hr)) { hr = devices->GetDevice(entry.id.wasapi, endpoint.GetAddressOf()); }
		if (SUCCEEDED(hr)) { hr = endpoint->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, reinterpret_cast<void**>(client.GetAddressOf())); }
		if (SUCCEEDED(hr)) { hr = client->GetMixFormat(&format); }
		std::printf(" wasapi_buffer=%u shared_mix_hz=%lu mix_hr=0x%08lx", entry.buffer,
			(format ? format->nSamplesPerSec : 0UL), static_cast<unsigned long>(hr));
		CoTaskMemFree(format);
	# endif
		std::puts("");
	}

	bool RoundTrip()
	{
		const size_t count = published.load(std::memory_order_acquire);
		if ((count < 3) || (count == outputs.size()) || outputs[0].key().empty()
			|| (outputs[count - 1].key() != outputs[0].key()) || (stats.frames < outputs[count - 1].frame + Rate))
		{
			return false;
		}
		for (size_t i = 1; i + 1 < count; ++i)
		{
			if (!outputs[i].key().empty() && (outputs[i].key() != outputs[0].key())
				&& (outputs[i].frame + Rate <= outputs[i + 1].frame))
			{
				return true;
			}
		}
		return false;
	}

	ma_result OpenOutput(ma_context* context, const ma_device_config* config, ma_device* device)
	{
		auto measured = *config;
		render = config->dataCallback;
		notify = config->notificationCallback;
		measured.dataCallback = [](ma_device* d, void* output, const void* input, ma_uint32 count)
		{
			const auto start = Clock::now();
			render(d, output, input, count);
			const auto end = Clock::now();
			Observe(*d, start);
			auto* pcm = static_cast<float*>(output);
			stats.record(start, Seconds(end - start), pcm, count);
			if (silent && count)
			{
				if (measureWait)
				{
					FinishWaitBlock(start, end, pcm, count);
				}
				if (const auto* stream = pendingStream.load(std::memory_order_acquire); stream && stream->positionFrames())
				{
					firstConsumption = end;
					pendingStream.store(nullptr, std::memory_order_release);
				}
				if ((marker.ready == Clock::time_point{}) && (pcm[0] != 0))
				{
					marker = { end, pcm[0], pcm[1] };
				}
				std::fill_n(pcm, 2 * size_t{ count }, 0.0f);
			}
		};
		measured.notificationCallback = [](const ma_device_notification* event)
		{
			notify(event);
			if (event->type == ma_device_notification_type_rerouted)
			{
				routes.fetch_add(1, std::memory_order_relaxed);
			}
			if (event->type == ma_device_notification_type_stopped)
			{
				stops.fetch_add(1, std::memory_order_relaxed);
			}
		};
		marker = {};
		const auto result = ma_device_init(context, &measured, device);
		if (result == MA_SUCCESS)
		{
			currentOutput = device;
			if (not silent)
			{
				std::printf("open backend=%s mix_hz=%u backend_hz=%u period=%u\n", ma_get_backend_name(context->backend),
					device->sampleRate, device->playback.internalSampleRate, device->playback.internalPeriodSizeInFrames);
			}
		}
		return result;
	}
}

// Wrap the real callbacks only in this executable. The library pays no instrumentation cost.
# define ma_device_init OpenOutput
# include <Siv3D/Audio/AudioDevice.cpp>
# undef ma_device_init
# define SIV3D_AUDIO_DECODE_PROBE RecordBatch
# include <Siv3D/Audio/AudioStreamWorker.cpp>
# undef SIV3D_AUDIO_DECODE_PROBE

namespace
{
	void Require(bool success, const char* message)
	{
		if (not success)
		{
			throw std::runtime_error{ message };
		}
	}

	void InitPlayer(Player& player)
	{
	# if SIV3D_PLATFORM(WINDOWS)
		constexpr auto backend = ma_backend_wasapi;
	# else
		constexpr auto backend = ma_backend_coreaudio;
	# endif
		Require(player.init(backend) == MA_SUCCESS, "Native audio backend unavailable");
	}

	double ProcessCPU()
	{
	# if SIV3D_PLATFORM(WINDOWS)
		FILETIME start, end, kernel, user;
		Require(GetProcessTimes(GetCurrentProcess(), &start, &end, &kernel, &user), "GetProcessTimes");
		const auto ticks = [](FILETIME t) { return ((uint64{ t.dwHighDateTime } << 32) | t.dwLowDateTime); };
		return (ticks(kernel) + ticks(user)) * 1e-7;
	# else
		rusage usage{};
		Require(getrusage(RUSAGE_SELF, &usage) == 0, "getrusage");
		const auto seconds = [](timeval t) { return static_cast<double>(t.tv_sec) + 1e-6 * t.tv_usec; };
		return (seconds(usage.ru_utime) + seconds(usage.ru_stime));
	# endif
	}

	Wave Signal(const uint32 rate, const uint32 frequency, const uint32 frames)
	{
		Wave wave{ frames, Arg::sampleRate = rate };
		for (uint32 i = 0; i < frames; ++i)
		{
			const float sample = static_cast<float>(std::sin(2 * std::numbers::pi * frequency * i / rate) * 0.5);
			wave[i].set(sample, sample);
		}
		return wave;
	}

	struct Inputs
	{
		const std::filesystem::path directory = std::filesystem::temp_directory_path()
			/ ("siv8-audio-" + std::to_string(Clock::now().time_since_epoch().count()));
		const std::filesystem::path wav = directory / U"入力A.wav";
		const std::filesystem::path ogg = directory / U"入力B.ogg";

		Inputs()
		{
			Require(std::filesystem::create_directory(directory), "Create temporary audio directory");
		}

		~Inputs()
		{
			std::error_code ec;
			std::filesystem::remove(wav, ec);
			std::filesystem::remove(ogg, ec);
			std::filesystem::remove(directory, ec);
		}
	};

	void Run(uint32 seconds, uint32 voices, float gain, bool controls)
	{
		const Inputs inputs;
		const FilePath wav{ inputs.wav.u32string() };
		const FilePath ogg{ inputs.ogg.u32string() };
		Require(Signal(Rate, 330, Rate * 6).saveWAV(wav, WAVSaveFormat::Float32Stereo), "Write WAV");
		Require(Signal(44'100, 440, 44'100 * 6).saveOggVorbis(ogg), "Write Ogg Vorbis");
		const auto a = Stream::Open(std::make_unique<BinaryFileReader>(wav), AudioFormat::WAV, Stream::DefaultCapacity, Loop{ Rate, Rate * 6 });
		const auto b = Stream::Open(std::make_unique<BinaryFileReader>(ogg), AudioFormat::OggVorbis, Stream::DefaultCapacity, Loop{ 44'100, 44'100 * 6 });
		const auto effect = std::make_shared<const Wave>(Signal(Rate, 600, Rate / 10));
		Player player;
		InitPlayer(player);
		Require(a && b && player.prepareStream(a) && player.prepareStream(b), "Prepare streams");
		const auto deadline = Clock::now() + 5s;
		while ((player.readiness(*a) != Player::Readiness::Ready) || (player.readiness(*b) != Player::Readiness::Ready))
		{
			Require(Clock::now() < deadline, "Prefetch timed out");
			std::this_thread::sleep_for(1ms);
		}

		const uint64 target = uint64{ seconds } * Rate;
		const uint64 pcmTarget = (controls ? (target * 5 / 4) : target);
		const Mixer::Controls music = (controls ? Mixer::Controls{ .speed = 1.25f, .bus = 1 } : Mixer::Controls{});
		const std::array tracks{ Player::Track{ .stream = a, .gain = gain, .controls = music },
			Player::Track{ .stream = b, .gain = 0, .controls = music } };
		std::array<Player::VoiceID, 2> ids{};
		Require(player.queueSynchronized(tracks, 0, ids)
			&& player.queueStop(ids[0], target) && player.queueStop(ids[1], target), "Schedule streams");
		if (controls)
		{
			Require(player.queueBusGain(Mixer::MasterBus, 0.75f), "Set master level");
		}
		const float effectGain = gain / static_cast<float>(voices + 4);
		for (uint32 i = 0; i < voices; ++i)
		{
			Mixer::Controls settings;
			if (controls)
			{
				settings.volume = 0.75f;
				settings.pan = (static_cast<float>(i % 9) * 0.25f - 1.0f);
				settings.speed = (0.625f + 0.25f * static_cast<float>(i % 6));
				settings.bus = (2 + i % (Mixer::BusCount - 2));
			}
			const auto id = player.queuePlay(effect, { i * 37, effectGain, Loop{}, settings });
			Require(id && player.queueStop(*id, target), "Schedule resident voices");
		}
		Require(player.submit() == MA_SUCCESS, "Start playback");
		const auto start = Clock::now();
		const double cpu = ProcessCPU();
		uint32 changes = 0, fades = 0, shots = 0, reconnectFailures = 0;
		uint64 nextBurst = 0, nextFade = Rate, report = 0;
		size_t observed = 0;
		while (player.positionFrames() < target)
		{
			const auto result = player.update();
			if (result != MA_SUCCESS)
			{
				++reconnectFailures;
				std::printf("reconnect_error=%d\n", static_cast<int>(result));
			}
			const uint64 pos = player.positionFrames();
			const double elapsed = Seconds(Clock::now() - start);
			Require(elapsed < seconds + 20, "Playback progress timed out");
			// Voices can finish just before the mixer publishes the end of their final block.
			Require((player.contains(ids[0]) || (a->positionFrames() == pcmTarget))
				&& (player.contains(ids[1]) || (b->positionFrames() == pcmTarget)), "Premature end of stream");
			const auto current = routes.load();
			if ((observed != published.load(std::memory_order_acquire)) || (changes != current) || (report <= pos))
			{
				while (observed < published.load(std::memory_order_acquire))
				{
					ReportEndpoint(outputs[observed++]);
				}
				changes = current;
				std::printf("wall_s=%.3f mix_s=%.3f rerouted=%u stopped=%u\n", elapsed, static_cast<double>(pos) / Rate, changes, stops.load());
				report = pos + 30 * Rate;
			}
			if ((nextFade <= pos) && (pos + Rate * 2 < target))
			{
				const auto begin = pos + Rate / 4;
				const auto end = begin + Rate;
				const size_t outgoing = (fades % 2);
				Require(player.queueCrossfade(ids[outgoing], ids[1 - outgoing], begin, end, gain), "Schedule crossfade");
				if (controls)
				{
					Require(player.queueBusGain(1, (outgoing ? 1.0f : 0.5f), begin, end), "Schedule music bus fade");
				}
				++fades;
				nextFade = pos + 3 * Rate;
			}
			if ((nextBurst <= pos) && (pos + Rate / 2 < target))
			{
				for (uint32 i = 0; i < 4; ++i)
				{
					Require(!!player.queuePlay(effect, { pos + Rate / 20, effectGain }), "Schedule one-shot");
					++shots;
				}
				nextBurst = pos + Rate / 4;
			}
			Require(player.submit() == MA_SUCCESS, "Submit commands");
			std::this_thread::sleep_for(10ms);
		}
		const double elapsed = Seconds(Clock::now() - start);
		std::printf("wall_s=%.3f process_cpu_pct=%.3f resident=%u shots=%u fades=%u rerouted=%u stopped=%u reconnect_errors=%u\n",
			elapsed, 100 * (ProcessCPU() - cpu) / elapsed, voices, shots, fades, routes.load(), stops.load(), reconnectFailures);
		std::printf("target=%llu wav=%llu vorbis=%llu missing_wav=%llu missing_vorbis=%llu rejected=%llu\n",
			static_cast<unsigned long long>(pcmTarget), static_cast<unsigned long long>(a->positionFrames()),
			static_cast<unsigned long long>(b->positionFrames()), static_cast<unsigned long long>(a->underrunFrames()),
			static_cast<unsigned long long>(b->underrunFrames()), static_cast<unsigned long long>(player.rejectedCommands()));
		Require((a->positionFrames() == pcmTarget) && (b->positionFrames() == pcmTarget) && !a->underrunFrames() && !b->underrunFrames()
			&& !player.rejectedCommands() && !player.contains(ids[0]) && !player.contains(ids[1]), "Playback counters");
	}

	void WaitFor(Player& player, const auto& condition, std::chrono::seconds timeout = 5s)
	{
		const auto deadline = Clock::now() + timeout;
		while (not condition())
		{
			Require(Clock::now() < deadline, "Playback timed out");
			std::this_thread::sleep_for(1ms);
			Require(player.update() == MA_SUCCESS, "Output update failed");
		}
	}

	Wave Constant(uint32 frames, float left, float right)
	{
		return Wave{ Array<StereoSampleFloat32>(frames, StereoSampleFloat32{ left, right }) };
	}

	void RunStartup(std::string_view source, std::string_view mode, uint32 delayUs)
	{
		Require((source == "se") || (source == "track"), "Expected se or track");
		Require((mode == "idle") || (mode == "prepared") || (mode == "running"), "Invalid startup mode");
		Require(delayUs <= 100'000, "Invalid delay");
		double prep = 0, call = 0;
		Clock::time_point start;
		{
			Player player;
			InitPlayer(player);
			SoundEffect click{ Constant(Rate / 20, 0.5f, 0) };
			player.bindSoundEffect(click);
			const auto track = player.makeTrack(std::make_shared<const Wave>(Constant(Rate / 20, 0.5f, 0)));
			const bool effect = (source == "se");
			const auto bus = (effect ? AudioMixer::UI : AudioMixer::Music);
			Require(player.setBusVolume(bus.index(), 0.5) && player.setBusVolume(Mixer::MasterBus, 0.5), "Saved levels");
			if (mode != "idle")
			{
				const auto before = Clock::now();
				if (mode == "prepared")
				{
					Require(player.prepareOutput() == MA_SUCCESS, "Open output");
				}
				else
				{
					// Only a submitted batch starts the mix clock. No dummy voice.
					Require(player.queueBusGain(Mixer::BusCount - 1, 1) && (player.submit() == MA_SUCCESS), "Start empty mix");
				}
				prep = Seconds(Clock::now() - before);
			}
			if (mode == "running")
			{
				WaitFor(player, [&] { return player.positionFrames() != 0; });
			}
			std::this_thread::sleep_for(std::chrono::microseconds{ delayUs });
			Require((player.positionFrames() != 0) == (mode == "running"), "Unexpected mix clock");
			SoundEffect::Voice voice;
			start = Clock::now();
			if (effect)
			{
				voice = click.playOneShot(bus);
			}
			else
			{
				Require(track.play(), "Start track");
			}
			call = Seconds(Clock::now() - start);
			WaitFor(player, [&] { return (effect ? !voice.isPlaying() : !track.isPlaying()); });
			Require(!player.rejectedCommands() && (effect || (track.state() == AudioTrack::State::Ended)), "Startup playback");
		}
		Require((start <= marker.ready) && (marker.left == 0.125f), "Missing first PCM or incorrect saved levels");
		std::printf("prep_ms=%.6f call_ms=%.6f pcm_ms=%.6f\n", prep * 1e3, call * 1e3, Seconds(marker.ready - start) * 1e3);
	}

	void RunRecovery(uint32 shots)
	{
		Require(shots <= 256, "Too many shots");
		Clock::time_point stopped, reopened;
		uint32 accepted = 0;
		{
			Player player;
			InitPlayer(player);
			const auto music = player.makeTrack(std::make_shared<const Wave>(Constant(Rate, 0.125f, 0)));
			SoundEffect click{ Constant(Rate / 20, 0, 0.125f) };
			player.bindSoundEffect(click);
			Require(music.setLoop(true) && music.play(), "Start BGM");
			WaitFor(player, [&] { return Rate / 4 <= player.positionFrames(); });

			// Stop only this probe's real output. Let the regular update path reopen it.
			Require(currentOutput && (ma_device_stop(currentOutput) == MA_SUCCESS), "Stop output");
			stopped = Clock::now();
			Require(player.state() == s3d::detail::AudioDevice::State::Disconnected, "Stop not detected");
			const auto frozen = player.positionFrames();
			Require(player.prepareOutput() == MA_DEVICE_NOT_STARTED, "Preparation bypassed recovery");
			Require(player.update() == MA_SUCCESS, "Schedule reconnect");
			for (uint32 i = 0; i < shots; ++i)
			{
				std::this_thread::sleep_until(stopped + 600ms * (i + 1) / shots);
				if (click.playOneShot(AudioMixer::UI))
				{
					++accepted;
				}
			}
			Require((player.positionFrames() == frozen) && (music.positionFrames() == frozen % Rate), "Mix clock advanced");
			std::printf("frozen_frame=%llu queued=%u request_rejected=%u\n",
				static_cast<unsigned long long>(frozen), accepted, shots - accepted);
			Require(!accepted && !click.activeVoiceCount(), "Accepted a one-shot during the outage");
			WaitFor(player, [&] { return player.state() == s3d::detail::AudioDevice::State::Running; });
			reopened = Clock::now();
			WaitFor(player, [&] { return player.positionFrames() >= (frozen + Rate / 4); });
			// Only this fresh UI sound can raise the peak above the BGM's 0.125.
			const auto voice = click.playOneShot(AudioMixer::UI, { .volume = 2 });
			WaitFor(player, [&] { return !voice.isPlaying(); });
			Require(music.isPlaying() && !click.activeVoiceCount() && !player.rejectedCommands(), "Incomplete recovery");
		}
		Require((marker.ready >= stopped) && (marker.left == 0.125f) && (marker.right == 0),
			"Missing resumed BGM or unexpected UI at restart");
		Require(stats.peak == 0.25f, "Missing fresh UI after recovery");
		std::printf("reopen_ms=%.3f resumed_pcm_ms=%.3f left=%.3f right=%.3f\n",
			Seconds(reopened - stopped) * 1e3, Seconds(marker.ready - stopped) * 1e3, marker.left, marker.right);
	}
}

# include "Load.hpp"
# include "Wait.hpp"
# define SIV3D_AUDIO_MIX_PROBE RecordMix
# include <Siv3D/Audio/AudioMixer.cpp>
# undef SIV3D_AUDIO_MIX_PROBE

namespace
{
	uint32 Parse(const std::string_view text)
	{
		uint32 value = 0;
		const auto end = text.data() + text.size();
		const auto parsed = std::from_chars(text.data(), end, value);
		Require((parsed.ec == std::errc{}) && (parsed.ptr == end), "Expected unsigned integer");
		return value;
	}

	void RunProbe(int argc, char** argv)
	{
		const std::string_view mode{ argv[1] };
		if (mode == "--startup")
		{
			Require((argc == 4) || (argc == 5), "Expected source, mode and optional delay");
			silent = true;
			RunStartup(argv[2], argv[3], ((argc == 5) ? Parse(argv[4]) : 0));
			return;
		}
		if (mode == "--recover")
		{
			Require(argc <= 3, "Unexpected recovery argument");
			silent = true;
			RunRecovery((argc == 3) ? Parse(argv[2]) : 6);
			return;
		}
		if (mode == "--seek")
		{
			Require((argc == 4) || (argc == 5), "Expected format, file and optional speed");
			const auto speed = ((argc == 5) ? Parse(argv[4]) : 1);
			Require((speed == 1) || (speed == 4), "Expected speed 1 or 4");
			silent = true;
			RunSeek(argv[2], argv[3], speed);
			return;
		}
		if (mode == "--wait")
		{
			Require(argc == 6, "Expected speed, prefill, delayed readers and stall duration");
			const auto speed = Parse(argv[2]), prefill = Parse(argv[3]), blocked = Parse(argv[4]), stall = Parse(argv[5]);
			Require(((speed == 1) || (speed == 4))
				&& (!prefill || (prefill == 2048) || (prefill == 4095) || (prefill == 4096) || (prefill == Stream::DefaultCapacity))
				&& (blocked <= 2) && (stall <= 2000) && ((blocked == 0) == (stall == 0)), "Argument out of range");
			silent = measureWait = true;
			RunWait(speed, prefill, blocked, stall);
			return;
		}
		if (mode == "--load")
		{
			const bool serial = (std::string_view{ argv[argc - 1] } == "--serial");
			const int count = (argc - serial);
			Require((count == 6) || (count == 7), "Expected seconds, streams, speed, stall, optional ring capacity and optional --serial");
			const auto seconds = Parse(argv[2]), streams = Parse(argv[3]), speed = Parse(argv[4]), stall = Parse(argv[5]);
			const auto capacity = ((count == 7) ? Parse(argv[6]) : Stream::DefaultCapacity);
			Require((5 <= seconds) && (seconds <= 86400) && (2 <= streams) && (streams <= 8)
				&& ((speed == 1) || (speed == 4)) && (stall <= 2000)
				&& (4096 <= capacity) && (capacity <= 262144), "Argument out of range");
			silent = true;
			RunLoad(seconds, streams, speed, stall, capacity, serial);
			return;
		}
		Require((3 <= argc) && (argc <= 6), "Expected seconds, resident voices and optional flags");
		const auto seconds = Parse(mode);
		const auto voices = Parse(argv[2]);
		Require((5 <= seconds) && (seconds <= 86400) && (voices <= 120), "Argument out of range");
		bool switching = false, listen = false, controls = false;
		for (int i = 3; i < argc; ++i)
		{
			const std::string_view arg{ argv[i] };
			if (arg == "--switch") { switching = true; }
			else if (arg == "--listen") { listen = true; }
			else if (arg == "--controls") { controls = true; }
			else { throw std::runtime_error{ "Unknown argument" }; }
		}
		Run(seconds, voices, (listen ? 0.01f : 0.00001f), controls);
		Require(!switching || RoundTrip(), "Need a round trip with a second of callbacks on both the other and restored outputs");
	}
}

void Main() {}

int main(int argc, char** argv)
{
	std::setvbuf(stdout, nullptr, _IONBF, 0);
	if ((argc < 2) || (std::string_view{ argv[1] } == "--help"))
	{
		std::puts("Usage: audio-playback SECONDS(5..86400) RESIDENT(0..120) [--controls] [--switch] [--listen]");
		std::puts("       audio-playback --startup se|track idle|prepared|running [DELAY_US(0..100000)]");
		std::puts("       audio-playback --load SECONDS(5..86400) STREAMS(2..8) SPEED(1|4) STALL_MS(0..2000) [RING_FRAMES(4096..262144)] [--serial]");
		std::puts("       audio-playback --seek opus|mp3|wav|vorbis|flac|aiff ABSOLUTE_PATH(>=30s) [SPEED(1|4)]");
		std::puts("       audio-playback --wait SPEED(1|4) PREFILL(0|2048|4095|4096|32768) DELAYED(0..2) STALL_MS(0..2000)");
		std::puts("       audio-playback --recover [SHOTS(0..256)]");
		return (argc == 2) ? 0 : 2;
	}
	try
	{
		RunProbe(argc, argv);
		if (silent)
		{
		# if SIV3D_PLATFORM(WINDOWS)
			// The playback context has already released its COM initialization.
			const auto initialized = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
		# endif
			for (size_t i = 0; i < published.load(); ++i)
			{
				ReportEndpoint(outputs[i]);
			}
		# if SIV3D_PLATFORM(WINDOWS)
			if (SUCCEEDED(initialized))
			{
				CoUninitialize();
			}
		# endif
		}
		Require(stats.calls && (0 < stats.peak) && !stats.invalid, "Missing or invalid PCM");
	}
	catch (const std::exception& e)
	{
		stats.report();
		std::fprintf(stderr, "FAIL: %s\n", e.what());
		return 1;
	}
	stats.report();
	std::puts("PASS");
}

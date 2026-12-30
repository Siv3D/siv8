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
# include <Siv3D/BinaryFileReader.hpp>
# include <algorithm>
# include <array>
# include <charconv>
# include <cmath>
# include <cstdio>
# include <filesystem>
# include <numbers>
# include <stdexcept>
# include <string>
# include <string_view>
# include <thread>
# if SIV3D_PLATFORM(WINDOWS)
#	include <Siv3D/Windows/Windows.hpp>
#	include <mmdeviceapi.h>
#	include <audioclient.h>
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
				(calls ? total * 1e6 / calls : 0), (p99 == microseconds.size() ? "overflow_" : ""), p99,
				worst * 1e6, static_cast<unsigned long long>(overBudget), maxGap * 1e3);
		}
	};

	Measurements stats;
	std::atomic<uint32> routes{ 0 }, stops{ 0 };
	ma_device_data_proc render;
	ma_device_notification_proc notify;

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
			const double cost = Seconds(Clock::now() - start);
			Observe(*d, start);
			stats.record(start, cost, static_cast<const float*>(output), count);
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
		const auto result = ma_device_init(context, &measured, device);
		if (result == MA_SUCCESS)
		{
			std::printf("open backend=%s mix_hz=%u backend_hz=%u period=%u\n", ma_get_backend_name(context->backend),
				device->sampleRate, device->playback.internalSampleRate, device->playback.internalPeriodSizeInFrames);
		}
		return result;
	}
}

// Wrap the real callbacks only in this executable. The library pays no instrumentation cost.
# define ma_device_init OpenOutput
# include <Siv3D/Audio/AudioDevice.cpp>
# undef ma_device_init

namespace
{
	void Require(bool success, const char* message)
	{
		if (not success)
		{
			throw std::runtime_error{ message };
		}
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
		const auto seconds = [](timeval t) { return t.tv_sec + 1e-6 * t.tv_usec; };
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
		const auto a = Stream::Open(std::make_unique<BinaryFileReader>(wav), AudioFormat::WAV, 16384, Loop{ Rate, Rate * 6 });
		const auto b = Stream::Open(std::make_unique<BinaryFileReader>(ogg), AudioFormat::OggVorbis, 16384, Loop{ 44'100, 44'100 * 6 });
		const auto effect = std::make_shared<const Wave>(Signal(Rate, 600, Rate / 10));
		Player player;
	# if SIV3D_PLATFORM(WINDOWS)
		Require(player.init(ma_backend_wasapi) == MA_SUCCESS, "WASAPI unavailable");
	# else
		Require(player.init(ma_backend_coreaudio) == MA_SUCCESS, "Core Audio unavailable");
	# endif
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
		const float effectGain = gain / (voices + 4);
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

	uint32 Parse(const std::string_view text)
	{
		uint32 value = 0;
		const auto end = text.data() + text.size();
		const auto parsed = std::from_chars(text.data(), end, value);
		Require((parsed.ec == std::errc{}) && (parsed.ptr == end), "Expected unsigned integer");
		return value;
	}
}

void Main() {}

int main(int argc, char** argv)
{
	std::setvbuf(stdout, nullptr, _IONBF, 0);
	if ((argc < 3) || (argc > 6))
	{
		std::puts("Usage: audio-playback SECONDS(5..86400) RESIDENT(0..120) [--controls] [--switch] [--listen]");
		return ((argc == 2) && (std::string_view{ argv[1] } == "--help")) ? 0 : 2;
	}
	try
	{
		const auto seconds = Parse(argv[1]);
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
		Require(stats.calls && (0 < stats.peak) && !stats.invalid, "Missing or invalid PCM");
		Require(!switching || RoundTrip(), "Need a round trip with a second of callbacks on both the other and restored outputs");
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

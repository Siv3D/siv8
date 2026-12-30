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
# include <atomic>
# include <memory>
# include <mutex>
# include <Siv3D/MicrophoneInfo.hpp>
# include <Siv3D/Optional.hpp>
# include <ThirdParty/miniaudio/miniaudio.h>

namespace s3d::detail
{
	[[nodiscard]]
	MicrophoneInfo CopyMicrophoneInfo(ma_backend backend, const ma_device_info& src);

	// コンテキストと既定の共有出力を管理する。制御操作はコールバックの外から行う。
	class AudioDevice
	{
	public:

		enum class State : uint8
		{
			Unavailable,
			Idle,
			Prepared,
			Running,
			Disconnected,
		};

		// 48 kHz、左右交互の Float32。出力先は miniaudio が無音に初期化する。
		// userData は shutdown() またはデストラクタが戻るまで有効にしておく。
		using Render = void (*)(void* userData, float* output, uint32 frames) noexcept;

		explicit AudioDevice(Render render = nullptr, void* userData = nullptr) noexcept;

		~AudioDevice();

		// init() と shutdown() は同じ制御スレッドで呼ぶ。init() では機器を開かない。
		[[nodiscard]]
		ma_result init(Optional<ma_backend> backend = none, const ma_context_config* config = nullptr);

		[[nodiscard]]
		State state() const;

		[[nodiscard]]
		Array<MicrophoneInfo> enumerateMicrophones() const;

		[[nodiscard]]
		ma_result prepare();

		[[nodiscard]]
		ma_result start();

		[[nodiscard]]
		ma_result stop();

		void shutdown();

	private:

		mutable std::mutex m_mutex;
		std::unique_ptr<ma_context> m_context;
		std::unique_ptr<ma_device> m_device;
		Render m_render;
		void* m_userData;
		bool m_started = false;
		std::atomic<bool> m_stopNotified{ false };

		[[nodiscard]]
		State stateLocked() const noexcept;

		[[nodiscard]]
		ma_result prepareLocked();

		void closeDeviceLocked() noexcept;
	};
}

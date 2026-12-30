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
# include <limits>
# include <memory>
# include <span>
# include <Siv3D/FunctionRef.hpp>
# include <Siv3D/Wave.hpp>
# include <Siv3D/WaveView.hpp>
# include "../AudioFormat/AudioReadResult.hpp"

namespace s3d::detail
{
	// 検証済みのレート間で、音源全体の変換後の長さを求める。空でなければ最短で 1 フレーム。
	[[nodiscard]]
	uint64 ResampledFrameCount(uint64 frames, uint32 sourceRate, uint32 outputRate, uint64 maxFrames = std::numeric_limits<uint64>::max());

	// 入出力が重ならず、レートが異なる場合の一括変換。呼び出し側で空の波形とレートを確認する。
	void ResampleWave(WaveView src, Wave& dst, uint32 newSampleRate);

	// 復号側で使う固定レート変換器。変換中は同じ入力を使い、真の終端でのみ End を渡す。
	class AudioResampler
	{
	public:

		using ReadFunction = FunctionRef<AudioReadResult(std::span<StereoSampleFloat32>)>;

		AudioResampler(uint32 sourceRate, uint32 outputRate);
		AudioResampler(AudioResampler&&) noexcept;
		AudioResampler& operator =(AudioResampler&&) noexcept;
		~AudioResampler();

		// read はこの呼び出し中に限り使用する。Data では 1 フレーム以上を要求する。
		// End または Error まで出力先を埋める。Error では今回の出力全体を破棄する。
		[[nodiscard]]
		AudioReadResult readFrames(std::span<StereoSampleFloat32> dst, ReadFunction read);

		// 先読みした入力を含めず、呼び出し側に渡した出力フレームを数える。
		[[nodiscard]]
		uint64 positionFrames() const noexcept
		{
			return m_position;
		}

		// 別の音源や不連続な位置へ移るときに呼ぶ。連続したループでは状態を保つ。
		void reset();

	private:

		struct State;

		std::unique_ptr<State> m_state;
		uint64 m_position = 0;
		AudioReadStatus m_status = AudioReadStatus::Data;
	};
}

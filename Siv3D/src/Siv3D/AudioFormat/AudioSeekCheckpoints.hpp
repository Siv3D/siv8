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
# include <Siv3D/Types.hpp>

namespace s3d::detail
{
	// ループの折り返しと直近の長距離シークで、それぞれ 1 パケット分の復号履歴を保持する。
	template <class Checkpoint>
	class AudioSeekCheckpoints
	{
	public:

		void setLoopStart(const uint64 frame) noexcept
		{
			m_loopStart = frame;
			m_loop = {};
		}

		// 分割シークの最終目標から求める。少し手前にも戻れるようにし、短い音源には確保しない。
		[[nodiscard]]
		static constexpr uint64 SeekPoint(const uint64 target, const uint32 sampleRate) noexcept
		{
			return ((4 * sampleRate <= target) ? (target - sampleRate) : 0);
		}

		// 今回通過するパケットだけを対象とする。目標の変更後や通常の読み出しに保存予約を持ち越さない。
		void capture(const uint64 seekPoint, const uint64 packetFrame, const auto contains, const auto save)
		{
			if (m_loopStart && (not m_loop.state) && contains(m_loopStart))
			{
				save(m_loop);
			}
			if (seekPoint && contains(seekPoint) && ((not m_seek.state) || (m_seek.frame() != packetFrame)))
			{
				save(m_seek);
			}
		}

		// 後退時にだけ使い、前進中の復号量の上限や新しいループ始点の準備を保つ。
		[[nodiscard]]
		const Checkpoint* before(const uint64 frame) const noexcept
		{
			const auto* const loop = ((m_loop.state && (m_loop.frame() <= frame)) ? &m_loop : nullptr);
			if (m_seek.state && (m_seek.frame() <= frame) && ((not loop) || (loop->frame() < m_seek.frame())))
			{
				return &m_seek;
			}
			return loop;
		}

	private:

		uint64 m_loopStart = 0;
		Checkpoint m_loop{};
		Checkpoint m_seek{};
	};
}

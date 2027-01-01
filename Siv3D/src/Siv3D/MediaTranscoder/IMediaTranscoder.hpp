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
# include <Siv3D/Array.hpp>
# include <Siv3D/Optional.hpp>

namespace s3d
{
	class Wave;
	class IWriter;
	enum class AACQuality : uint8;
	enum class MP3Quality : uint8;

	class SIV3D_NOVTABLE ISiv3DMediaTranscoder
	{
	public:

		[[nodiscard]]
		static ISiv3DMediaTranscoder* Create();

		virtual ~ISiv3DMediaTranscoder() = default;

		virtual void init() = 0;

		virtual bool encodeAAC(const Wave& wave, IWriter& writer, AACQuality quality) const = 0;

		// write() 1 回につき ADTS ヘッダのない AAC-LC 1 パケットを渡す。
		// leadingFrames は OS が報告した遅延や明示的に追加した無音など、長さが分かる先頭の余白。不明な場合は none。
		virtual bool encodeAACPackets(const Wave& wave, IWriter& writer, AACQuality quality, Optional<uint32>& leadingFrames) const = 0;

		virtual Array<uint32> getAvailableAACSampleRates(uint32 channels = 2) const = 0;

		virtual Array<uint32> getAvailableAACPacketSampleRates(uint32 channels = 2) const
		{
			return getAvailableAACSampleRates(channels);
		}

		virtual bool encodeMP3(const Wave& wave, IWriter& writer, MP3Quality quality) const = 0;

		virtual Array<uint32> getAvailableMP3SampleRates(uint32 channels = 2) const = 0;
	};
}

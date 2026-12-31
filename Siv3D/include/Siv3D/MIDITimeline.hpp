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
# include <iterator>
# include <memory>
# include "MIDITypes.hpp"
# include "WaveProcessing.hpp"

namespace s3d
{
	namespace detail
	{
		struct MIDISequenceAccess;
		struct MIDITimelineData;
	}

	/// @brief 再生位置から見たノート。有限ループの境界では区間ごとに分割されます。
	struct MIDIRelativeNote
	{
		/// @brief 原譜のノート
		const MIDINote& note;

		/// @brief 演奏時の鍵番号（移調後）
		uint8 key;

		/// @brief 有限展開した反復区間内の周回番号（0 始まり）。区間外では none
		Optional<uint64> pass;

		/// @brief 再生位置に対する開始、離鍵、ペダル保持終了の相対時刻
		Duration startOffset, keyUpOffset, holdEndOffset;

		/// @brief 区間の先頭が実際の打鍵かを返します。
		[[nodiscard]]
		bool hasAttack() const noexcept;

		/// @brief この区間に実際の離鍵が含まれるかを返します。強制解放や曲末の補完では false です。
		[[nodiscard]]
		bool hasKeyUp() const noexcept;

		/// @brief 再生位置で押鍵中かを返します。
		[[nodiscard]]
		bool isKeyDown() const noexcept;

		/// @brief 再生位置で離鍵後のペダル保持中かを返します。
		[[nodiscard]]
		bool isPedalHeld() const noexcept;

	private:

		friend class MIDIRelativeNoteRange;

		MIDIRelativeNote(const MIDINote& source, uint8 playedKey, Optional<uint64> iteration,
			Duration start, Duration up, Duration end, bool attack, bool release) noexcept;

		bool m_attack;
		bool m_release;
	};

	/// @brief 出力フレーム上の連続区間に対応する展開前の範囲と周回番号
	struct MIDITimelineSegment
	{
		WaveRange originalFrames;
		size_t outputBegin;
		Optional<uint64> pass;
	};

	/// @brief 出力位置順に原音の区間を列挙する範囲
	class MIDISegmentRange
	{
	public:

		using value_type = MIDITimelineSegment;
		using difference_type = ptrdiff_t;
		using iterator_concept = std::input_iterator_tag;

		[[nodiscard]]
		MIDISegmentRange begin() const noexcept;

		[[nodiscard]]
		std::default_sentinel_t end() const noexcept;

		[[nodiscard]]
		bool operator ==(std::default_sentinel_t) const noexcept;

		[[nodiscard]]
		MIDITimelineSegment operator *() const;

		MIDISegmentRange& operator ++();

		void operator ++(int);

	private:

		friend class MIDITimeline;
		friend class MIDIRelativeNoteRange;

		MIDISegmentRange(WaveRange frames, WaveRange loop, uint64 repeats) noexcept;

		WaveRange m_frames;
		WaveRange m_loop;
		uint64 m_repeats;
	};

	/// @brief 再生位置周辺のノートを列挙する範囲
	class MIDIRelativeNoteRange
	{
	public:

		using value_type = MIDIRelativeNote;
		using difference_type = ptrdiff_t;
		using iterator_concept = std::input_iterator_tag;

		[[nodiscard]]
		MIDIRelativeNoteRange begin() const noexcept;

		[[nodiscard]]
		std::default_sentinel_t end() const noexcept;

		[[nodiscard]]
		bool operator ==(std::default_sentinel_t) const noexcept;

		[[nodiscard]]
		MIDIRelativeNote operator *() const;

		MIDIRelativeNoteRange& operator ++();

		void operator ++(int);

	private:

		friend class MIDITimeline;

		MIDIRelativeNoteRange(const detail::MIDITimelineData* data, uint64 frame, MIDISegmentRange segments);
		void findSegment();

		const detail::MIDITimelineData* m_data;
		uint64 m_frame;
		MIDISegmentRange m_segments;
		MIDITimelineSegment m_current{};
		size_t m_index = 0;
		size_t m_end = 0;
	};

	/// @brief 譜面を演奏時のサンプルレートや速度で原音フレームに変換した時系列
	/// @remark 列挙する範囲とノートはこのオブジェクトのデータを参照します。
	class MIDITimeline
	{
	public:

		/// @brief 空の時系列を作成します。
		MIDITimeline() noexcept = default;

		/// @brief 原音のサンプリング周波数 (Hz) を返します。空の場合は 0 です。
		[[nodiscard]]
		uint32 sampleRate() const noexcept;

		/// @brief 余韻を含まない、末尾休符までのフレーム数を返します。
		[[nodiscard]]
		uint64 scoreEndFrame() const noexcept;

		/// @brief 指定した tick の最初の出力位置を返します。曲外は終端に丸めます。
		[[nodiscard]]
		uint64 frameAtTick(uint64 tick) const;

		/// @brief 曲内の tick 範囲をフレーム範囲に変換します。
		/// @param ticks 変換する半開区間
		/// @return 対応するフレーム範囲。変換前後で空の範囲、曲外、ループ展開済みの場合は MIDIError
		[[nodiscard]]
		Result<WaveRange, MIDIError> frameRange(MIDITickRange ticks) const;

		/// @brief 再生位置の前後の半開区間に重なる演奏対象のノートを列挙します。
		/// @param frame 原音フレームでの再生位置。AudioTrack::positionFrames() の値を使えます。
		/// @param before 再生位置から遡る時間
		/// @param after 再生位置から先の時間
		/// @return 表示範囲の端では切り詰めずに、再生位置からの相対時刻を返す範囲
		/// @remark 負の時間は 0 として扱います。両方が 0、またはノートの保持時間が 0 フレームの場合は列挙しません。
		[[nodiscard]]
		MIDIRelativeNoteRange notesAround(uint64 frame, Duration before, Duration after) const&;

		/// @brief 出力範囲を余韻を除く曲内に収め、ループの境界で分割します。
		[[nodiscard]]
		MIDISegmentRange segments(WaveRange outputFrames) const&;

		auto notesAround(uint64, Duration, Duration) const&& = delete;
		auto segments(WaveRange) const&& = delete;

	private:

		friend struct detail::MIDISequenceAccess;

		std::shared_ptr<const detail::MIDITimelineData> m_data;
		WaveRange m_loop{};
		uint64 m_repeats = 0;
	};
}

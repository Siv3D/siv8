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
# include <span>
# include "Byte.hpp"
# include "Optional.hpp"
# include "String.hpp"
# include "Result.hpp"

namespace s3d
{
	/// @brief 標準 MIDI ファイルの形式
	enum class MIDIFileFormat : uint8
	{
		Format0, ///< 1 トラック
		Format1, ///< 同時に演奏する 1 個以上のトラック
	};

	/// @brief 終端を含まない絶対 tick の範囲 [begin, end)
	struct MIDITickRange
	{
		uint64 begin = 0;
		uint64 end = 0;
	};

	/// @brief 確定した 1 曲の中でのイベントの位置（0 始まり、End of Track を除く）
	struct MIDIEventID
	{
		uint32 track = 0;
		uint32 index = 0;

		[[nodiscard]]
		friend bool operator ==(const MIDIEventID&, const MIDIEventID&) = default;
	};

	/// @brief MIDI ファイルの読み込み条件
	struct MIDIReadOptions
	{
		/// @brief 完全なイベントの直後で終わったトラックに End of Track を補うか
		bool recoverMissingEnd = false;

		/// @brief 入力バイト数の上限
		uint64 maxInputBytes = (64ull << 20);

		/// @brief 全トラックのイベント総数の上限（End of Track を除く）
		uint32 maxEvents = 2'000'000;
	};

	/// @brief MIDI の入出力、編集、時間変換の失敗理由
	enum class MIDIErrorCode : uint8
	{
		OpenFailed, ReadFailed, WriteFailed, CommitFailed, UnsupportedFormat, UnsupportedSMPTE,
		InvalidHeader, InvalidDivision, InvalidTrack, InvalidChunk, Truncated, InvalidVLQ,
		InvalidStatus, InvalidData, InvalidMeta, InvalidTempo, InvalidTimeSignature,
		IncompleteSysEx, MissingEnd, InvalidEnd, InvalidRange, InvalidEvent, InvalidNote,
		OrderConflict, NotePairMismatch, DeltaTooLong, LimitExceeded, TimeOverflow,
		InvalidSampleRate, ExpandedTimeline,
	};

	/// @brief MIDI のエラーと特定できた発生位置（0 始まり）
	struct MIDIError
	{
		MIDIErrorCode code{};
		String message;
		Optional<uint64> byteOffset = none;
		Optional<uint64> tick = none;
		Optional<uint32> track = none;

		/// @brief ファイル内または build() で時刻順に並べた後のトラック内イベント番号
		Optional<uint32> event = none;

		/// @brief ビルダーの入力操作番号。addNote() の打鍵と離鍵は同じ番号です。
		Optional<uint64> operation = none;

		/// @brief replaceEvent() または removeEvent() の入力エラーで指定された編集元の ID
		Optional<MIDIEventID> originalEvent = none;
	};

	/// @brief 読み込みや編集に成功した曲の補正や曖昧さを種類ごとに集計した情報
	struct MIDIDiagnostic
	{
		enum class Kind : uint8
		{
			RecoveredEnd, TempoOutsideConductor, ConflictingTempo, UnpairedOff,
			OverlappingKey,

			/// @brief CC120 または CC123 で押鍵が終了した音符
			ForcedRelease,

			/// @brief 押鍵中またはペダルで保持中に曲末を迎えた音符
			ClosedAtEnd,

			/// @brief 強制解放後に離鍵が届いた音符、または離鍵の不足により再打鍵に離鍵を譲った音符
			UnpairedAfterReset,

			OpaqueChunkAfterEdit, TextDecoding,
		};

		Kind kind{};
		uint64 firstTick = 0;
		uint64 count = 0;
		Optional<MIDIEventID> firstEvent = none;
		Optional<uint32> track = none;
	};

	/// @brief MIDI イベント。チャンネルメッセージの status はチャンネル番号を含みます。
	/// @remark メタ (0xFF) は data1 に種類を指定します。使わないデータバイトは 0 にします。
	struct MIDIEvent
	{
		uint64 tick = 0;
		int32 status = 0;
		int32 data1 = 0;
		int32 data2 = 0;

		/// @brief メタ、0xF0、0xF7 の長さフィールドより後のデータへの参照
		std::span<const Byte> payload{};
	};

	/// @brief 曲のイベントとその位置および実効 MIDI ポート
	struct MIDIEventView
	{
		MIDIEventID id;
		uint8 port;
		MIDIEvent event;
	};

	/// @brief トラック名、末尾休符を含む終端、End of Track を除いたイベント数
	struct MIDITrackInfo
	{
		String name;
		uint64 endTick;
		uint32 eventCount;
	};

	/// @brief テンポ変更（四分音符あたりのマイクロ秒数）
	struct MIDITempoChange
	{
		uint64 tick;
		uint32 microsecondsPerQuarter;
		MIDIEventID source;
	};

	/// @brief 拍子の変更。分母は 2 の denominatorPower 乗です。
	struct MIDITimeSignature
	{
		uint64 tick;
		uint8 numerator;
		uint8 denominatorPower;
		MIDIEventID source;
	};

	/// @brief MIDI マーカー
	struct MIDIMarker
	{
		uint64 tick;
		String text;
		MIDIEventID source;
	};

	/// @brief 押鍵が終了した理由
	enum class MIDIKeyEnd : uint8
	{
		NoteOff, ZeroVelocity, AllNotesOff, AllSoundOff, SongEnd,
	};

	/// @brief 打鍵時の音色および押鍵・ペダル保持の区間。チャンネルと鍵は 0 始まりです。
	/// @remark 同じポート・チャンネル・鍵の離鍵は打鍵順に対応付けます。
	/// @remark CC120 または CC123 の後に同じ鍵を打ち直し、離鍵が不足する場合は押鍵中の音符を優先します。
	/// @remark 波形の余韻は含みません。
	struct MIDINote
	{
		uint64 startTick;
		uint64 keyUpTick;
		uint64 holdEndTick;
		uint32 track;
		uint8 port;
		uint8 channel;
		uint8 key;
		uint8 velocity;
		uint8 bankMSB;
		uint8 bankLSB;
		uint8 program;

		/// @brief 明示的な Note Off の場合の離鍵強度
		Optional<uint8> offVelocity;
		MIDIKeyEnd keyEnd;
		MIDIEventID onEvent;

		/// @brief 対応する実際の離鍵イベント。強制解放の後に届く場合があります。
		Optional<MIDIEventID> offEvent;
	};
}

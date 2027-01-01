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
# include "MIDITimeline.hpp"
# include "IWriter.hpp"

namespace s3d
{
	namespace detail
	{
		struct MIDISequenceData;
	}

	class MIDISequenceBuilder;

	/// @brief 確定した曲のイベントを列挙する範囲
	class MIDIEventRange
	{
	public:

		using value_type = MIDIEventView;
		using difference_type = ptrdiff_t;
		using iterator_concept = std::input_iterator_tag;

		[[nodiscard]]
		MIDIEventRange begin() const noexcept;

		[[nodiscard]]
		std::default_sentinel_t end() const noexcept;

		[[nodiscard]]
		bool operator ==(std::default_sentinel_t) const noexcept;

		[[nodiscard]]
		MIDIEventView operator *() const;

		MIDIEventRange& operator ++();

		void operator ++(int);

	private:

		friend class MIDISequence;

		MIDIEventRange(const detail::MIDISequenceData* data, uint32 track, size_t count) noexcept;

		const detail::MIDISequenceData* m_data;
		uint32 m_track;
		size_t m_index = 0;
		size_t m_end;
	};

	/// @brief 保持区間が検索範囲と重なるノートを打鍵順に列挙する範囲
	class MIDINoteRange
	{
	public:

		using value_type = MIDINote;
		using difference_type = ptrdiff_t;
		using iterator_concept = std::input_iterator_tag;

		[[nodiscard]]
		MIDINoteRange begin() const noexcept;

		[[nodiscard]]
		std::default_sentinel_t end() const noexcept;

		[[nodiscard]]
		bool operator ==(std::default_sentinel_t) const noexcept;

		[[nodiscard]]
		const MIDINote& operator *() const;

		MIDINoteRange& operator ++();

		void operator ++(int);

	private:

		friend class MIDISequence;

		MIDINoteRange(const detail::MIDISequenceData* data, MIDITickRange ticks);

		const detail::MIDISequenceData* m_data;
		uint64 m_beginTick;
		size_t m_index = 0;
		size_t m_end = 0;
	};

	/// @brief 標準 MIDI ファイルやビルダーから確定した読み取り専用の譜面
	/// @remark コピーはデータを共有します。span や列挙範囲の使用中は元の曲を保持してください。
	/// @remark Load() や build() の戻り値を変数に保存し、成功を確認してから notes() などを呼び出してください。
	class MIDISequence
	{
	public:

		/// @brief 標準 MIDI ファイル (Format 0 / 1、PPQ) を読み込みます。
		/// @param path 読み込むファイル
		/// @param options 読み込み条件
		/// @return 確定した譜面。失敗時は原因と特定できた位置を示す MIDIError
		[[nodiscard]]
		static Result<MIDISequence, MIDIError> Load(FilePathView path, const MIDIReadOptions& options = {});

		/// @brief 現在位置から末尾までを読み込みます。リーダーは閉じません。
		/// @param reader 読み込み元
		/// @param options 読み込み条件
		/// @return 確定した譜面。失敗時は MIDIError
		[[nodiscard]]
		static Result<MIDISequence, MIDIError> Load(IReader& reader, const MIDIReadOptions& options = {});

		/// @brief メモリ上の標準 MIDI ファイルを読み込みます。入力への参照は保持しません。
		/// @param bytes 読み込むファイル全体のデータ
		/// @param options 読み込み条件
		/// @return 確定した譜面。失敗時は MIDIError
		[[nodiscard]]
		static Result<MIDISequence, MIDIError> Load(std::span<const Byte> bytes, const MIDIReadOptions& options = {});

		/// @brief ファイルの形式を返します。
		[[nodiscard]]
		MIDIFileFormat format() const noexcept;

		/// @brief 四分音符あたりの tick 数を返します。
		[[nodiscard]]
		uint32 ticksPerQuarterNote() const noexcept;

		/// @brief 末尾休符を含む全トラックの最大終端 tick を返します。
		[[nodiscard]]
		uint64 endTick() const noexcept;

		/// @brief 余韻を含まない曲の長さを返します。
		[[nodiscard]]
		Duration duration() const noexcept;

		/// @brief 曲頭からの時間を返します。曲外は終端に丸めます。
		[[nodiscard]]
		Duration timeAtTick(uint64 tick) const;

		/// @brief 曲内で指定時刻以下の最後の整数 tick を返します。負の時間は 0 に丸めます。
		[[nodiscard]]
		uint64 tickAtTime(Duration time) const;

		/// @brief 物理トラック番号順のトラック情報を返します。
		[[nodiscard]]
		std::span<const MIDITrackInfo> tracks() const& noexcept;

		/// @brief 全イベントを tick、トラック番号、トラック内の位置の順で列挙します。
		[[nodiscard]]
		MIDIEventRange events() const&;

		/// @brief 指定したトラックのイベントを列挙します。範囲外では空です。
		[[nodiscard]]
		MIDIEventRange events(uint32 track) const&;

		/// @brief 指定したイベントを取得します。範囲外では none です。
		[[nodiscard]]
		Optional<MIDIEventView> event(MIDIEventID id) const&;

		/// @brief トラック 0 に明記されたテンポ変更を返します。同時刻では最後の値が有効です。
		[[nodiscard]]
		std::span<const MIDITempoChange> tempoChanges() const& noexcept;

		/// @brief トラック 0 に明記された拍子を返します。
		[[nodiscard]]
		std::span<const MIDITimeSignature> timeSignatures() const& noexcept;

		/// @brief 全トラックのマーカーを演奏順に返します。
		[[nodiscard]]
		std::span<const MIDIMarker> markers() const& noexcept;

		/// @brief 譜面の補正や推定に関する診断を返します。
		[[nodiscard]]
		std::span<const MIDIDiagnostic> diagnostics() const& noexcept;

		/// @brief 長さ 0 の音を含む全ノートを打鍵順に返します。
		[[nodiscard]]
		std::span<const MIDINote> notes() const& noexcept;

		/// @brief 指定範囲で打鍵したノートの連続範囲を返します。
		[[nodiscard]]
		std::span<const MIDINote> notesStartingIn(MIDITickRange ticks) const&;

		/// @brief ペダル保持を含めて指定範囲に重なるノートを列挙します。
		[[nodiscard]]
		MIDINoteRange notesOverlapping(MIDITickRange ticks) const&;

		/// @brief 指定した tick で押鍵中またはペダル保持中のノートを列挙します。
		[[nodiscard]]
		MIDINoteRange notesAt(uint64 tick) const&;

		/// @brief 原譜のテンポと鍵を用いて表示用の時系列を作成します。
		/// @param sampleRate サンプリング周波数 (Hz)。Wave::MinSampleRate ～ Wave::MaxSampleRate
		/// @return 全ノートの時系列。周波数が範囲外、または時系列を構築できない場合は MIDIError
		/// @remark フレーム変換と検索用の索引を作成します。毎フレームの表示には作成済みの時系列を再利用してください。
		[[nodiscard]]
		Result<MIDITimeline, MIDIError> createTimeline(uint32 sampleRate = Wave::DefaultSampleRate) const;

		/// @brief 原譜を複製して独立した編集用のビルダーを作成します。
		[[nodiscard]]
		MIDISequenceBuilder toBuilder() const;

		/// @brief 元の形式で標準 MIDI ファイルをメモリに出力します。
		/// @return 符号化されたデータ。失敗時は MIDIError
		[[nodiscard]]
		Result<Blob, MIDIError> encode() const;

		/// @brief 現在位置から書き込みます。失敗時は一部が書き込まれることがあります。
		/// @param writer 出力先。ライターは閉じません。
		/// @return 成功時は値なし。失敗時は MIDIError
		[[nodiscard]]
		Result<void, MIDIError> encode(IWriter& writer) const;

		/// @brief 標準 MIDI ファイルを保存します。失敗時は既存のファイルを保持します。
		/// @param path 保存先のファイルパス
		/// @return 成功時は値なし。失敗時は MIDIError
		[[nodiscard]]
		Result<void, MIDIError> save(FilePathView path) const;

		auto tracks() const&& = delete;
		auto events() const&& = delete;
		auto events(uint32) const&& = delete;
		auto event(MIDIEventID) const&& = delete;
		auto tempoChanges() const&& = delete;
		auto timeSignatures() const&& = delete;
		auto markers() const&& = delete;
		auto diagnostics() const&& = delete;
		auto notes() const&& = delete;
		auto notesStartingIn(MIDITickRange) const&& = delete;
		auto notesOverlapping(MIDITickRange) const&& = delete;
		auto notesAt(uint64) const&& = delete;

	private:

		friend struct detail::MIDISequenceAccess;

		explicit MIDISequence(std::shared_ptr<const detail::MIDISequenceData> data);

		std::shared_ptr<const detail::MIDISequenceData> m_data;
	};
}

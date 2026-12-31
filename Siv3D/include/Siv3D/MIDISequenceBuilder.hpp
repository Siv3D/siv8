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
# include <memory>
# include "MIDISequence.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	MIDINoteInput
	//
	////////////////////////////////////////////////////////////////

	/// @brief 打鍵から離鍵までを指定する MIDI ノートです。
	struct MIDINoteInput
	{
		/// @brief 曲頭から打鍵までの tick 数
		uint64 startTick = 0;

		/// @brief 離鍵までの正の tick 数。ペダルによる延長を含みません。
		uint64 durationTicks = 0;

		/// @brief 鍵番号 (0～127)
		int32 key = 60;

		/// @brief 打鍵の強さ (1～127)
		int32 velocity = 100;

		/// @brief MIDI チャンネル (0～15)
		int32 channel = 0;

		/// @brief 離鍵の強さ (0～127)
		int32 offVelocity = 0;
	};

	////////////////////////////////////////////////////////////////
	//
	//	MIDIControlChange
	//
	////////////////////////////////////////////////////////////////

	/// @brief MIDI コントロールチェンジです。
	struct MIDIControlChange
	{
		/// @brief 曲頭からの tick 数
		uint64 tick = 0;

		/// @brief コントローラー番号 (0～127)
		int32 controller = 0;

		/// @brief 値 (0～127)
		int32 value = 0;

		/// @brief MIDI チャンネル (0～15)
		int32 channel = 0;
	};

	////////////////////////////////////////////////////////////////
	//
	//	MIDIProgramChange
	//
	////////////////////////////////////////////////////////////////

	/// @brief MIDI プログラムチェンジです。
	struct MIDIProgramChange
	{
		/// @brief 曲頭からの tick 数
		uint64 tick = 0;

		/// @brief プログラム番号 (0～127)
		int32 program = 0;

		/// @brief MIDI チャンネル (0～15)
		int32 channel = 0;
	};

	////////////////////////////////////////////////////////////////
	//
	//	MIDIPitchBend
	//
	////////////////////////////////////////////////////////////////

	/// @brief MIDI ピッチベンドです。
	struct MIDIPitchBend
	{
		/// @brief 曲頭からの tick 数
		uint64 tick = 0;

		/// @brief 中央を 0 とする値 (-8192～8191)
		int32 value = 0;

		/// @brief MIDI チャンネル (0～15)
		int32 channel = 0;
	};

	////////////////////////////////////////////////////////////////
	//
	//	MIDISequenceBuilder
	//
	////////////////////////////////////////////////////////////////

	/// @brief MIDI シーケンスを新しく作成したり、MIDISequence::toBuilder() で既存の曲を編集したりします。
	/// @remark 時刻はすべて曲頭からの絶対 tick です。トラック番号は 0 から始まり、トラックを追加しても変わりません。
	/// 入力エラーがあると、失敗した操作と clearInputError() までの後続の入力は反映されず、build() はそのエラーを返します。
	/// MIDIError::operation はトラックを問わず追加・設定・置換・削除の呼び出しを 0 から数えます。反映されなかった入力も数えます。
	/// @code
	/// MIDISequenceBuilder builder;
	/// const uint32 track = builder.addTrack(U"Keys");
	/// builder.setTempo(0, 120.0);
	/// builder.addNote(track, { .durationTicks = 480, .key = 60 });
	/// builder.setEndTick(track, 960);
	/// const auto song = builder.build();
	/// @endcode
	class MIDISequenceBuilder
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief トラック 0 だけがある空の曲を作成します。
		/// @param ticksPerQuarterNote 四分音符あたりの tick 数 (1～32,767)
		/// @param format MIDI ファイルの形式。Format 0 では演奏もトラック 0 に追加します。
		[[nodiscard]]
		explicit MIDISequenceBuilder(uint32 ticksPerQuarterNote = 480, MIDIFileFormat format = MIDIFileFormat::Format1);

		/// @brief 作業中のデータを移動します。
		[[nodiscard]]
		MIDISequenceBuilder(MIDISequenceBuilder&&) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	(destructor)
		//
		////////////////////////////////////////////////////////////////

		~MIDISequenceBuilder();

		////////////////////////////////////////////////////////////////
		//
		//	operator =
		//
		////////////////////////////////////////////////////////////////

		/// @brief 作業中のデータを移動代入します。
		MIDISequenceBuilder& operator =(MIDISequenceBuilder&&) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	trackCount
		//
		////////////////////////////////////////////////////////////////

		/// @brief トラック数を返します。
		/// @return トラック 0 を含むトラック数
		[[nodiscard]]
		uint32 trackCount() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	inputError
		//
		////////////////////////////////////////////////////////////////

		/// @brief 作成時または入力時に検出した最初のエラーを返します。
		/// @return 入力エラーがなければ none。イベントの並びや離鍵の対応は build() で検査します。
		[[nodiscard]]
		Optional<MIDIError> inputError() const;

		////////////////////////////////////////////////////////////////
		//
		//	clearInputError
		//
		////////////////////////////////////////////////////////////////

		/// @brief 入力エラーを解除し、それまでに成功した編集を残して入力を再開します。
		/// @remark 操作番号は引き継ぎます。コンストラクタの引数の誤りは解除できません。
		void clearInputError() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	addTrack
		//
		////////////////////////////////////////////////////////////////

		/// @brief 曲の末尾にトラックを追加します。
		/// @param name トラック名。空でないとき、先頭に UTF-8 のトラック名イベントを追加します。
		/// @return 追加したトラックの番号。Format 0、既に 65,535 トラックある場合など、追加に失敗すると UINT32_MAX
		[[nodiscard]]
		uint32 addTrack(StringView name = {});

		////////////////////////////////////////////////////////////////
		//
		//	setTempo
		//
		////////////////////////////////////////////////////////////////

		/// @brief トラック 0 のテンポを設定します。
		/// @param tick 変更時刻
		/// @param bpm 1 分間の四分音符の数。正の有限値で、60,000,000 / bpm を四捨五入した値が 1～16,777,215 に収まる必要があります。
		/// @remark 同じ時刻にテンポがある場合はその最後のイベントを更新します。
		void setTempo(uint64 tick, double bpm);

		////////////////////////////////////////////////////////////////
		//
		//	setTimeSignature
		//
		////////////////////////////////////////////////////////////////

		/// @brief トラック 0 の拍子を設定します。
		/// @param tick 変更時刻
		/// @param numerator 分子 (1～255)
		/// @param denominator 分母 (正の 2 の累乗)。例えば 4 分の 3 拍子では setTimeSignature(0, 3, 4) とします。
		/// @remark 同じ時刻に拍子がある場合はその最後のイベントの分子・分母だけを更新します。
		void setTimeSignature(uint64 tick, int32 numerator, int32 denominator);

		////////////////////////////////////////////////////////////////
		//
		//	setEndTick
		//
		////////////////////////////////////////////////////////////////

		/// @brief 末尾の休符を含むトラックの終端を指定します。
		/// @param track トラック番号
		/// @param tick 終端の時刻。最終イベントより早い場合は build() が失敗します。
		/// @remark 省略時は最終イベントの時刻 (空なら 0) です。既存の曲の編集時は元の終端を下限とします。
		void setEndTick(uint32 track, uint64 tick);

		////////////////////////////////////////////////////////////////
		//
		//	addMarker
		//
		////////////////////////////////////////////////////////////////

		/// @brief マーカーを追加します。
		/// @param track トラック番号
		/// @param tick マーカーの時刻
		/// @param text マーカーの文字列。UTF-8 に変換して保持します。
		void addMarker(uint32 track, uint64 tick, StringView text);

		////////////////////////////////////////////////////////////////
		//
		//	addNote
		//
		////////////////////////////////////////////////////////////////

		/// @brief 打鍵と明示的な離鍵をまとめて追加します。
		/// @param track トラック番号
		/// @param note ノート
		/// @remark 同じポート・チャンネル・鍵の離鍵は打鍵順に対応します。
		/// 音の入れ子などで対応が崩れる場合は build() が失敗します。
		/// 同じトラック・時刻に並ぶ addNote() の同鍵の離鍵は打鍵順にし、再打鍵より先にします。
		/// 明示的に追加したイベントをまたぐ並べ替えが必要な場合は build() が失敗します。
		/// 間に制御イベントなどが必要なら、離鍵、制御、再打鍵の順で追加してください。
		void addNote(uint32 track, const MIDINoteInput& note);

		////////////////////////////////////////////////////////////////
		//
		//	addControlChange
		//
		////////////////////////////////////////////////////////////////

		/// @brief コントロールチェンジを追加します。
		/// @param track トラック番号
		/// @param cc コントロールチェンジ
		void addControlChange(uint32 track, const MIDIControlChange& cc);

		////////////////////////////////////////////////////////////////
		//
		//	addProgramChange
		//
		////////////////////////////////////////////////////////////////

		/// @brief プログラムチェンジを追加します。
		/// @param track トラック番号
		/// @param program プログラムチェンジ
		void addProgramChange(uint32 track, const MIDIProgramChange& program);

		////////////////////////////////////////////////////////////////
		//
		//	addPitchBend
		//
		////////////////////////////////////////////////////////////////

		/// @brief ピッチベンドを追加します。
		/// @param track トラック番号
		/// @param bend ピッチベンド
		void addPitchBend(uint32 track, const MIDIPitchBend& bend);

		////////////////////////////////////////////////////////////////
		//
		//	addEvent
		//
		////////////////////////////////////////////////////////////////

		/// @brief 生の MIDI イベントを追加します。同じトラック・時刻の生イベントは追加順を保ちます。
		/// @param track トラック番号
		/// @param event イベント。payload は呼び出し中にコピーします。
		/// @remark End of Track は追加できません。setEndTick() を使ってください。
		void addEvent(uint32 track, const MIDIEvent& event);

		////////////////////////////////////////////////////////////////
		//
		//	replaceEvent
		//
		////////////////////////////////////////////////////////////////

		/// @brief 編集元のイベントを置き換えます。
		/// @param original toBuilder() を呼び出した曲でのイベント ID。無効または削除済みの場合は build() が失敗します。
		/// @param event 置き換え後のイベント。入力条件とコピーは addEvent() と同じです。
		/// @remark 時刻を変更しても、以降の編集では元の ID を使います。
		void replaceEvent(MIDIEventID original, const MIDIEvent& event);

		////////////////////////////////////////////////////////////////
		//
		//	removeEvent
		//
		////////////////////////////////////////////////////////////////

		/// @brief 編集元のイベントを削除します。ほかのイベントの ID は変わりません。
		/// @param original toBuilder() を呼び出した曲でのイベント ID。無効または削除済みの場合は build() が失敗します。
		void removeEvent(MIDIEventID original);

		////////////////////////////////////////////////////////////////
		//
		//	build
		//
		////////////////////////////////////////////////////////////////

		/// @brief 編集を続けられるように作業中のデータをコピーし、曲を確定します。
		/// @return 確定した曲。入力値、イベント順序、離鍵の対応などに問題がある場合はエラー
		/// @remark 確定した曲のイベント ID は、その曲で改めて取得してください。
		[[nodiscard]]
		Result<MIDISequence, MIDIError> build() const&;

		/// @brief 作業中のデータを移動し、曲を確定します。
		/// @return 確定した曲、またはエラー
		/// @remark std::move(builder).build() とすると、作業中のデータのコピーを省けます。
		[[nodiscard]]
		Result<MIDISequence, MIDIError> build() &&;

	private:

		friend class MIDISequence;

		struct Data;

		std::unique_ptr<Data> m_data;

		explicit MIDISequenceBuilder(const MIDISequence& source);
	};
}

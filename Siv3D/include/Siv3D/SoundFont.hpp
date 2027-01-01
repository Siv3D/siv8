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
# include <span>
# include "AudioLoopInfo.hpp"
# include "GMInstrument.hpp"
# include "MIDISequence.hpp"
# include "Wave.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	SoundFontPreset
	//
	////////////////////////////////////////////////////////////////

	/// @brief サウンドフォント内の音色を番号で指定します。
	struct SoundFontPreset
	{
		/// @brief バンク番号（0～128）
		int32 bank = 0;

		/// @brief プログラム番号（0～127）
		int32 program = 0;

		/// @brief バンク 0 の GM 音色を指定します。
		/// @param instrument 楽器
		/// @return 対応する音色番号
		[[nodiscard]]
		static SoundFontPreset GM(GMInstrument instrument) noexcept;

		/// @brief バンク 128 の打楽器を指定します。
		/// @param program キットのプログラム番号
		/// @return 対応する音色番号
		[[nodiscard]]
		static SoundFontPreset DrumKit(int32 program = 0) noexcept;

		friend bool operator ==(const SoundFontPreset&, const SoundFontPreset&) = default;
	};

	/// @brief 音色の番号と表示名です。異なる音色が同名の場合があります。
	struct SoundFontPresetInfo
	{
		SoundFontPreset preset;
		String name;
	};

	////////////////////////////////////////////////////////////////
	//
	//	SoundFontTail
	//
	////////////////////////////////////////////////////////////////

	/// @brief 離鍵または曲末から後の余韻の長さを指定します。
	/// @remark 余韻を含む全長は秒数を加算してから最も近いフレームに丸めます。
	class SoundFontTail
	{
	public:

		/// @brief 余韻を付けずに切り取ります。
		/// @return 離鍵または曲末まで合成する設定
		[[nodiscard]]
		static SoundFontTail None() noexcept;

		/// @brief 音が尽きた後を無音で埋め、指定の時間だけ余韻を付けます。
		/// @param duration 追加時間（0 以上）
		/// @return 固定長の余韻設定
		[[nodiscard]]
		static SoundFontTail Fixed(Duration duration) noexcept;

		/// @brief 発音中の音がなくなるまで、または上限まで合成します。
		/// @param limit 追加時間の上限（0 以上）
		/// @return 余韻の終わりを離鍵または曲末から 64 フレームごとと上限で確認する設定
		[[nodiscard]]
		static SoundFontTail Natural(Duration limit = Duration{ 5 }) noexcept;

	private:

		friend class SoundFont;
		enum class Mode : uint8 { Cut, Fixed, Natural };
		SoundFontTail(Mode mode, Duration length) noexcept;
		Mode m_mode;
		Duration m_length;
	};

	////////////////////////////////////////////////////////////////
	//
	//	MIDILoop
	//
	////////////////////////////////////////////////////////////////

	/// @brief 曲の一部を繰り返す方法です。曲内で 1 フレーム以上になる半開区間を指定します。
	class MIDILoop
	{
	public:

		/// @brief 1 回分を合成し、再生用のループ位置を結果の loopInfo に返します。
		/// @param range 繰り返すティック区間
		/// @return 再生時にループする設定
		[[nodiscard]]
		static MIDILoop ForPlayback(MIDITickRange range) noexcept;

		/// @brief 合成済みの区間を波形とタイムラインで繰り返します。曲末の余韻は 1 回だけ付きます。
		/// @param range 繰り返すティック区間
		/// @param repeats 追加回数。2 なら区間は合計 3 回です。
		/// @return 繰り返しを含む波形を作る設定
		[[nodiscard]]
		static MIDILoop Expand(MIDITickRange range, uint64 repeats) noexcept;

	private:

		friend class SoundFont;
		MIDILoop(MIDITickRange range, Optional<uint64> repeats) noexcept;
		MIDITickRange m_range;
		Optional<uint64> m_repeats;
	};

	////////////////////////////////////////////////////////////////
	//
	//	MIDIRenderOptions
	//
	////////////////////////////////////////////////////////////////

	/// @brief 旋律楽器のバンク番号に使う Bank Select の値です。MSBAndLSB は MSB × 128 + LSB で、128 以上は未収録として扱います。
	enum class MIDIBankMode : uint8 { MSB, LSB, MSBAndLSB };

	/// @brief 曲が要求する音を発音できない場合の処理です。
	enum class MIDIMissingPreset : uint8
	{
		/// @brief 未収録なら旋律はバンク 0 の同じプログラム、打楽器はキット 0 を試します。発音できない打鍵は省略します。
		Fallback,

		/// @brief 代替音色を試さず打鍵を省略します。
		Skip,

		/// @brief 音色が未収録、発音領域が不一致、または移調後の鍵が範囲外なら合成に失敗します。
		Fail,
	};

	/// @brief MIDI のポートとチャンネルの組に適用する設定です。
	struct MIDIChannelOptions
	{
		/// @brief ポート番号（0～255）
		int32 port = 0;

		/// @brief チャンネル番号（0～15）
		int32 channel = 0;

		/// @brief 曲中の音色指定を上書きする固定音色。指定した音色が存在しない場合はエラーです。
		Optional<SoundFontPreset> preset;

		/// @brief 打楽器として扱うか。省略時は各ポートのチャンネル 9 が打楽器です。
		Optional<bool> percussion;

		/// @brief 曲の長さを変えずにこのパートの打鍵を除外します。
		bool mute = false;

		/// @brief パートごとの移調量（半音）。打楽器にも適用します。
		int32 transpose = 0;

		/// @brief MIDI の音量とエクスプレッションに乗算する線形倍率（0 以上）
		double gain = 1.0;
	};

	/// @brief 単音の波形合成の設定です。実数値と時間は有限値で指定します。
	struct SoundFontNoteOptions
	{
		/// @brief 打鍵の強さ（1～127）
		int32 velocity = 100;

		/// @brief 音色の発音領域を選択した後の音程調整（−1,200～1,200 セント）
		double tuningCents = 0.0;

		/// @brief 合成後の線形音量倍率（0 以上）
		double gain = 1.0;

		/// @brief 左右バランス（−1～1）。正なら左を 1−pan 倍、負なら右を 1+pan 倍にします。
		double pan = 0.0;

		/// @brief 離鍵後の余韻
		SoundFontTail tail = SoundFontTail::Natural();

		/// @brief 出力サンプリング周波数（8,000～192,000 Hz）
		uint32 sampleRate = Wave::DefaultSampleRate;

		/// @brief 余韻の上限を含む出力波形の最大バイト数
		uint64 maxOutputBytes = (512ull << 20);
	};

	/// @brief MIDI の波形合成の設定です。実数値と時間は有限値で指定します。
	struct MIDIRenderOptions
	{
		/// @brief テンポの倍率（正の値）。音高と余韻の長さは変わりません。
		double tempoScale = 1.0;

		/// @brief 旋律楽器の移調量（半音）。パートごとの移調量に加算します。
		int32 transpose = 0;

		/// @brief Bank Select を解釈する方法
		MIDIBankMode bankMode = MIDIBankMode::MSB;

		/// @brief 発音できない打鍵の処理
		MIDIMissingPreset missingPreset = MIDIMissingPreset::Fallback;

		/// @brief パートごとの設定。同じポートとチャンネルの組を複数回指定できません。
		Array<MIDIChannelOptions> channels;

		/// @brief ループの設定。省略時は曲全体を 1 回合成します。
		Optional<MIDILoop> loop;

		/// @brief 合成後の線形音量倍率（0 以上）
		double gain = 1.0;

		/// @brief 合成後の左右バランス（−1～1）。SoundFontNoteOptions::pan と同じ補正をします。
		double pan = 0.0;

		/// @brief 曲末の余韻
		SoundFontTail tail = SoundFontTail::Natural();

		/// @brief 出力サンプリング周波数（8,000～192,000 Hz）
		uint32 sampleRate = Wave::DefaultSampleRate;

		/// @brief ループ展開と余韻の上限を含む出力波形の最大バイト数
		uint64 maxOutputBytes = (512ull << 20);
	};

	////////////////////////////////////////////////////////////////
	//
	//	SoundFontError
	//
	////////////////////////////////////////////////////////////////

	/// @brief 音源の読み込み、音色検索、波形合成のエラーの種類です。
	enum class SoundFontErrorCode : uint8
	{
		OpenFailed, ReadFailed, InvalidFont, UnsupportedFormat, NoUsablePreset,
		InvalidArgument, UnsupportedSampleRate, PresetNotFound, AmbiguousPresetName,
		PresetRequired, NoMatchingRegion, NoRenderableNotes, KeyOutOfRange,
		InvalidLoop, OutputTooLarge, ResourceLimit, UnsupportedFeature, SynthesisFailed,
	};

	/// @brief エラーの内容と、特定できた音色や発生位置です。
	struct SoundFontError
	{
		SoundFontErrorCode code;
		String message;
		Optional<SoundFontPreset> preset;
		Optional<uint64> byteOffset, tick;
		Optional<int32> port, channel, key;
	};

	/// @brief SF2 の initialAttenuation による各発音領域の減衰量
	enum class SoundFontAttenuation : uint8
	{
		/// @brief EMU 互換。指定の 40% を適用します（600 cB なら 24 dB）。
		EMU,

		/// @brief SF2 の指定をそのまま適用します（600 cB なら 60 dB）。
		SF2,
	};

	/// @brief 音源の読み込み時に無視または補正した内容です。headerIndex は元ファイル内の 0 始まりの音色番号です。
	struct SoundFontDiagnostic
	{
		enum class Kind : uint8
		{
			ShadowedPreset, UnplayablePreset, UnsupportedModulator,

			/// @brief サンプルの基準鍵が 128～254 です。無音程を示す 255 と同様に、上書きがなければ 60 を使います。
			InvalidOriginalPitch,
		};
		Kind kind;
		Optional<uint32> headerIndex;
		Optional<SoundFontPreset> preset;
		uint64 count;
	};

	/// @brief 合成時の音色の代替や省略などの集計です。最初の位置と代表の鍵番号を記録します。
	struct MIDIRenderDiagnostic
	{
		enum class Kind : uint8
		{
			SubstitutedPreset, SkippedPreset, NoMatchingRegion, OutOfRangeKey,
			IgnoredEvent, LoopCrossing, OpenNoteAtEnd,
		};

		Kind kind;
		uint64 firstTick, count;
		Optional<int32> port, channel, key, status, controller;
		Optional<SoundFontPreset> requested, selected;
	};

	////////////////////////////////////////////////////////////////
	//
	//	SoundFontNoteResult
	//
	////////////////////////////////////////////////////////////////

	/// @brief 単音の合成結果です。
	struct SoundFontNoteResult
	{
		Wave wave;

		/// @brief 離鍵フレーム
		size_t keyUpFrame = 0;

		/// @brief Natural() の上限で発音が続いていた場合は true
		bool tailLimited = false;
	};

	/// @brief MIDI の合成結果です。
	struct MIDIRenderResult
	{
		Wave wave;

		/// @brief 発音対象の打鍵を移調・ループに合わせて参照できます。元の曲や波形がなくても使用できます。
		MIDITimeline timeline;

		/// @brief 反復を含み、余韻を除いた曲末のフレーム
		size_t scoreEndFrame = 0;

		/// @brief ForPlayback() を指定した場合に AudioTrack::setLoopFrames() に渡せる半開区間
		Optional<AudioLoopInfo> loopInfo;

		/// @brief Natural() の上限で発音が続いていた場合は true
		bool tailLimited = false;

		/// @brief ミュートされたパートを除く、元の曲 1 回分の打鍵数
		uint64 requestedNoteCount = 0;

		/// @brief そのうち合成対象になった打鍵数。音量や重なるレイヤーの数には依存しません。
		uint64 scheduledNoteCount = 0;

		/// @brief 代替・省略や未対応の制御などの情報
		Array<MIDIRenderDiagnostic> diagnostics;
	};

	////////////////////////////////////////////////////////////////
	//
	//	SoundFont
	//
	////////////////////////////////////////////////////////////////

	/// @brief SF2 サウンドフォントを使って単音や MIDI の演奏をステレオ波形に合成します。
	/// @remark コピーは音源を共有します。合成ごとに独立した状態で演奏し、自動的な正規化やクリップは行いません。
	/// @remark presets() や diagnostics() を参照する間は、読み込み結果を変数に保存し、成功を確認してから使ってください。
	class SoundFont
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	LoadDefault, Load
		//
		////////////////////////////////////////////////////////////////

		/// @brief アプリに同梱した標準サウンドフォント GMGSx を読み込みます。
		/// @param attenuation 音色やレイヤーごとの初期減衰量の解釈
		/// @return 標準音源。同梱されていない場合は SoundFontErrorCode::OpenFailed、展開や読み込みに失敗した場合は対応するエラー
		/// @remark 呼び出すたびに音源をメモリ上で展開します。繰り返し合成するときは、読み込んだ音源を使い回せます。
		[[nodiscard]]
		static Result<SoundFont, SoundFontError> LoadDefault(SoundFontAttenuation attenuation = SoundFontAttenuation::EMU);

		/// @brief 非圧縮 SF2 の 16 ビット PCM 層と音色を読み込みます。
		/// @param path サウンドフォントのパス
		/// @param attenuation 音色やレイヤーごとの初期減衰量の解釈
		/// @return 音源。読み込めない場合や使用可能な音色が 1 つもない場合はエラー
		[[nodiscard]]
		static Result<SoundFont, SoundFontError> Load(FilePathView path, SoundFontAttenuation attenuation = SoundFontAttenuation::EMU);

		/// @brief 現在位置から末尾までを SF2 として読み込みます。
		/// @param reader 呼び出し側が所有する Reader
		/// @param attenuation 音色やレイヤーごとの初期減衰量の解釈
		/// @return 読み込んだ音源、またはエラー
		[[nodiscard]]
		static Result<SoundFont, SoundFontError> Load(IReader& reader, SoundFontAttenuation attenuation = SoundFontAttenuation::EMU);

		/// @brief メモリ上の SF2 を読み込みます。入力への参照は保持しません。
		/// @param bytes サウンドフォントのデータ
		/// @param attenuation 音色やレイヤーごとの初期減衰量の解釈
		/// @return 読み込んだ音源、またはエラー
		[[nodiscard]]
		static Result<SoundFont, SoundFontError> Load(std::span<const Byte> bytes, SoundFontAttenuation attenuation = SoundFontAttenuation::EMU);

		////////////////////////////////////////////////////////////////
		//
		//	presets, diagnostics
		//
		////////////////////////////////////////////////////////////////

		/// @brief 使用可能な音色をバンク、プログラムの順で参照します。番号が重複する場合は先頭だけを採用します。
		/// @return 音源が所有する音色の一覧
		[[nodiscard]]
		std::span<const SoundFontPresetInfo> presets() const& noexcept;

		/// @brief 読み込み時の診断を参照します。
		/// @return 音源が所有する診断の一覧。診断がなければ空です。
		[[nodiscard]]
		std::span<const SoundFontDiagnostic> diagnostics() const& noexcept;

		auto presets() const&& = delete;
		auto diagnostics() const&& = delete;

		/// @brief 音色を番号で検索します。
		/// @param preset 音色番号
		/// @return 使用可能な音色がある場合は true
		[[nodiscard]]
		bool hasPreset(SoundFontPreset preset) const noexcept;

		/// @brief 表示名から音色番号を求めます。
		/// @param name 空でない音色名
		/// @return 完全一致する唯一の音色番号。該当なし、または同名の音色が複数ある場合はエラー
		[[nodiscard]]
		Result<SoundFontPreset, SoundFontError> findPreset(StringView name) const;

		/// @brief 鍵と強度の両方に対応する発音領域を調べます。
		/// @param preset 音色番号
		/// @param key 鍵番号（0～127）
		/// @param velocity 打鍵の強さ（1～127）
		/// @return 一致する領域があれば true。範囲外は false。試料が無音でも一致することがあります。
		[[nodiscard]]
		bool hasMatchingRegion(SoundFontPreset preset, int32 key, int32 velocity) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	renderNote
		//
		////////////////////////////////////////////////////////////////

		/// @anchor soundfont_note
		/// @brief 単音を合成します。
		/// @param preset 音色番号
		/// @param key 鍵番号（0～127）
		/// @param gate 離鍵までの時間。出力レートで 1 フレーム以上必要です。
		/// @param options 合成設定
		/// @return 波形と離鍵位置。音色や発音領域がない場合、設定が不正な場合、合成できない場合はエラー
		[[nodiscard]]
		Result<SoundFontNoteResult, SoundFontError> renderNote(SoundFontPreset preset,
			int32 key, Duration gate, const SoundFontNoteOptions& options = {}) const;

		/// @brief 音源に使用可能な音色が 1 つだけある場合に、その音色で単音を合成します。
		/// @param key 鍵番号
		/// @param gate 離鍵までの時間
		/// @param options 合成設定
		/// @return 単音の合成結果。音色が複数なら PresetRequired エラー
		/// @see @ref soundfont_note
		[[nodiscard]]
		Result<SoundFontNoteResult, SoundFontError> renderNote(int32 key,
			Duration gate, const SoundFontNoteOptions& options = {}) const;

		/// @brief バンク 0 の音色で単音を合成します。
		/// @param instrument GM 楽器
		/// @param key 鍵番号
		/// @param gate 離鍵までの時間
		/// @param options 合成設定
		/// @return 単音の合成結果、またはエラー
		/// @see @ref soundfont_note
		[[nodiscard]]
		Result<SoundFontNoteResult, SoundFontError> renderNote(GMInstrument instrument,
			int32 key, Duration gate, const SoundFontNoteOptions& options = {}) const;

		/// @anchor soundfont_render_into
		/// @brief 単音を合成し、出力先の波形の領域を再利用します。
		/// @param preset 音色番号
		/// @param key 鍵番号
		/// @param gate 離鍵までの時間
		/// @param dst 合成結果。事前検査に失敗した場合は維持し、出力開始後の失敗時には空にします。
		/// @param options 合成設定
		/// @return 成功時は空の成功値、失敗時はエラー
		/// @see @ref soundfont_note
		[[nodiscard]]
		Result<void, SoundFontError> renderNote(SoundFontPreset preset,
			int32 key, Duration gate, SoundFontNoteResult& dst, const SoundFontNoteOptions& options = {}) const;

		/// @brief 音色が 1 つだけの音源で単音を合成し、結果を出力先に格納します。
		/// @param key 鍵番号
		/// @param gate 離鍵までの時間
		/// @param dst 合成結果
		/// @param options 合成設定
		/// @return 成功時は空の成功値、失敗時はエラー
		/// @see @ref soundfont_render_into
		[[nodiscard]]
		Result<void, SoundFontError> renderNote(int32 key, Duration gate,
			SoundFontNoteResult& dst, const SoundFontNoteOptions& options = {}) const;

		/// @brief バンク 0 の音色で単音を合成し、結果を出力先に格納します。
		/// @param instrument GM 楽器
		/// @param key 鍵番号
		/// @param gate 離鍵までの時間
		/// @param dst 合成結果
		/// @param options 合成設定
		/// @return 成功時は空の成功値、失敗時はエラー
		/// @see @ref soundfont_render_into
		[[nodiscard]]
		Result<void, SoundFontError> renderNote(GMInstrument instrument, int32 key,
			Duration gate, SoundFontNoteResult& dst, const SoundFontNoteOptions& options = {}) const;

		////////////////////////////////////////////////////////////////
		//
		//	renderMIDI
		//
		////////////////////////////////////////////////////////////////

		/// @brief MIDI の演奏を波形と表示用タイムラインに合成します。
		/// @param sequence 演奏する曲
		/// @param options 合成設定
		/// @return 合成結果。設定やループが不正、合成に失敗、または Fallback で要求した打鍵がすべて欠落した場合はエラー
		[[nodiscard]]
		Result<MIDIRenderResult, SoundFontError> renderMIDI(const MIDISequence& sequence,
			const MIDIRenderOptions& options = {}) const;

		/// @brief MIDI の演奏を合成し、出力先の波形の領域を再利用します。
		/// @param sequence 演奏する曲
		/// @param dst 合成結果
		/// @param options 合成設定
		/// @return 成功時は空の成功値、失敗時はエラー
		/// @see @ref soundfont_render_into
		[[nodiscard]]
		Result<void, SoundFontError> renderMIDI(const MIDISequence& sequence,
			MIDIRenderResult& dst, const MIDIRenderOptions& options = {}) const;

	private:

		struct Data;
		explicit SoundFont(std::shared_ptr<const Data> data);
		std::shared_ptr<const Data> m_data;
	};
}

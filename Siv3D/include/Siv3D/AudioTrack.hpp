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
# include "Common.hpp"
# include "AudioFadeCurve.hpp"
# include "AudioFormat.hpp"
# include "AudioMixer.hpp"
# include "AudioPlaybackOptions.hpp"
# include "IReader.hpp"
# include "Optional.hpp"
# include "WaveView.hpp"

namespace s3d
{
	class Blob;

	namespace detail
	{
		class AudioPlaybackSystem;
		class AudioTrackPlayer;
	}

	////////////////////////////////////////////////////////////////
	//
	//	AudioTrack
	//
	////////////////////////////////////////////////////////////////

	/// @brief 1 つの再生位置を持つ音声トラックです。BGM やセリフなどの再生に使います。
	/// @remark 通常の構築では音声全体を読み込みます。長い曲を少ないメモリで再生するには Stream() を使います。
	/// @remark ストリーミング音源と 48 kHz 以外の常駐音源は、構築時に先読み用のメモリを確保し、再生時に先読み枠を使います。
	/// 多くの曲を同時に再生する場合、48 kHz の音源を常駐させると、音声全体を保持する代わりに先読みが不要になります。
	/// コピーは再生位置、先読み、設定を共有します。最後のハンドルを手放すと再生と先読みを取り消しますが、
	/// stop(Duration) や crossfadeTo() で停止を予約した場合はフェードアウトが完了するまで再生を続けます。
	/// 構築、操作、状態の確認、最後のハンドルの破棄はゲームスレッドで行ってください。
	/// @remark 操作の戻り値は要求を受け付けたときに true です。空のトラックへの操作は false を返します。
	/// フェード時間は再生速度に依存しません。0 秒で即時に切り替わり、負の時間は受理しません。
	/// AudioTrackGroup で同期再生中は、再生位置や速度の変更、一時停止、停止はグループ全体に対して行ってください。
	/// @code
	/// const auto music = AudioTrack::Stream(U"stage.ogg");
	/// music.setLoop(8s, 40s);
	/// music.setVolume(0.6);
	/// music.play(1s);
	/// @endcode
	class AudioTrack
	{
	public:

		/// @brief 停止後も保持する再生設定です。
		using Options = AudioPlaybackOptions;

		/// @brief トラックの再生状態です。
		enum class State : uint8
		{
			Stopped, //!< 停止中。再生前の先読み中を含みます。
			Starting, //!< 再生要求を受理し、開始を待っています。
			Playing, //!< 再生中
			Paused,  //!< 一時停止中
			Seeking, //!< 移動先の音声を準備中
			Starved, //!< 再生中に先読みが不足し、補充を待っています。
			Ended,   //!< 自然終了
			Failed,  //!< 受理後の開始や復号などに失敗しました。復号を続けられない場合は音源を開き直してください。
		};

		/// @brief 原音のフレーム単位のループ設定です。
		struct Loop
		{
			/// @brief 区間の先頭
			uint64 begin = 0;

			/// @brief 区間の終端。この位置のフレームは反復しません。
			uint64 end = 0;

			/// @brief 初回の後に区間の先頭へ戻る回数。none は無限です。
			Optional<uint64> repeats;
		};

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 空のトラックを作成します。
		[[nodiscard]]
		AudioTrack() noexcept = default;

		/// @brief ファイル全体を読み込みます。読み込めない場合や波形が空の場合は空のトラックになります。
		/// @param path 音声ファイルのパス
		/// @param format 音声形式。省略時は自動判定します。
		[[nodiscard]]
		explicit AudioTrack(FilePathView path, AudioFormat format = AudioFormat::Unspecified);

		/// @brief リーダーの所有権を受け取り、音声全体を読み込みます。失敗時は空のトラックになります。
		/// @param reader 音声データを読み込むリーダー
		/// @param format 音声形式。省略時は自動判定します。
		[[nodiscard]]
		explicit AudioTrack(std::unique_ptr<IReader> reader, AudioFormat format = AudioFormat::Unspecified);

		/// @brief 一時リーダーから音声全体を読み込みます。
		/// @see AudioTrack(std::unique_ptr<IReader>, AudioFormat)
		template <ReaderObject Reader>
		[[nodiscard]]
		explicit AudioTrack(Reader&& reader, AudioFormat format = AudioFormat::Unspecified);

		/// @brief 波形またはその一部をコピーします。構築後は元の波形を破棄できます。
		[[nodiscard]]
		explicit AudioTrack(WaveView wave);

		/// @brief 波形の所有権を受け取ります。
		[[nodiscard]]
		explicit AudioTrack(Wave&& wave);

		////////////////////////////////////////////////////////////////
		//
		//	Stream
		//
		////////////////////////////////////////////////////////////////

		/// @brief 再生に合わせて音声を少しずつ復号するトラックを作成します。
		/// @param path 音声ファイルのパス。再生に使う間はファイルを保持してください。
		/// @param format WAV、AIFF、総フレーム数が記録された FLAC、Ogg Vorbis、Ogg Opus、MP3 に対応します。省略時はヘッダを優先し、拡張子も参考にします。
		/// @return トラック。非対応形式、全長を取得できない場合、空の音声の場合は空のトラック
		/// @remark ファイルを開いたまま保持し、構築時に全長を確定します。再生用の先読みは prepare() または play() で開始します。
		/// @remark Ogg Opus のフレーム位置は、先頭と末尾の余白を除いた 48,000 Hz の音声を基準にします。
		/// @remark 総フレーム数が記録されていない MP3 は、構築時にファイル全体を走査します。
		/// @remark Ogg Opus や MP3 で曲の後半へ頻繁にシークする場合は、全体をメモリに読み込むと移動時の再復号を省けます。
		[[nodiscard]]
		static AudioTrack Stream(FilePathView path, AudioFormat format = AudioFormat::Unspecified);

		/// @brief メモリ上の音声ファイルを保持し、再生に合わせて復号します。
		/// @param data 音声ファイルのバイト列。std::move で渡すとコピーを省けます。
		/// @param format 音声形式。省略時はヘッダから判定します。
		/// @see Stream(FilePathView, AudioFormat)
		[[nodiscard]]
		static AudioTrack Stream(Blob data, AudioFormat format = AudioFormat::Unspecified);

		////////////////////////////////////////////////////////////////
		//
		//	isEmpty, operator bool, release, isStreaming
		//
		////////////////////////////////////////////////////////////////

		/// @brief トラックが空かを返します。
		[[nodiscard]]
		bool isEmpty() const noexcept;

		/// @brief 音源が有効な場合に true を返します。出力機器の状態は判定しません。
		[[nodiscard]]
		explicit operator bool() const noexcept;

		/// @brief このハンドルを空にします。ほかのコピーが残っている間は再生を継続します。
		void release() noexcept;

		/// @brief Stream() で作成した有効なトラックかを返します。
		[[nodiscard]]
		bool isStreaming() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	sampleRate, frameCount, duration
		//
		////////////////////////////////////////////////////////////////

		/// @brief 原音のサンプリング周波数（Hz）を返します。空の場合は 0 です。
		[[nodiscard]]
		uint32 sampleRate() const noexcept;

		/// @brief 反復とレート変換を行う前の原音のフレーム数を返します。左右 1 組で 1 フレームです。
		[[nodiscard]]
		uint64 frameCount() const noexcept;

		/// @brief 等速、反復なしでの原音の長さを返します。空の場合は 0 秒です。
		[[nodiscard]]
		Duration duration() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	prepare, play, pause, stop, restart
		//
		////////////////////////////////////////////////////////////////

		/// @brief 再生せずに先読みを開始します。play() 前の呼び出しは任意です。
		/// @return 先読みを受け付けた場合や準備済みの場合は true。先読み枠が足りない場合などは false
		bool prepare() const&;

		bool prepare() const&& = delete;

		/// @brief 再生を開始します。一時停止中は再開し、すでに再生中ならそのまま継続します。
		/// @return 開始待ちを含め、再生要求を受理した場合は true。再生枠や先読み枠が足りない場合などは false
		/// @remark 枠不足や出力の開始失敗で要求が拒否された場合は、停止中に指定した位置から再試行できます。
		/// @remark crossfadeTo() の切り替え元では、次の曲の準備待ちやフェードアウト中に呼ぶと false を返し、切り替えを続けます。
		/// @remark 自然終了後は先頭から再生します。受理後の復号失敗は state() で確認できます。
		bool play() const&;

		bool play() const&& = delete;

		/// @brief フェードインしながら再生を開始または再開します。
		/// @param fadeIn 通常の音量に達するまでの時間
		/// @remark pause() や stop() のフェード中は、その時点の倍率から通常の音量に戻します。
		/// 再生中のフェードインを繰り返し指示しても、進行中のフェードを継続します。
		/// @see play()
		bool play(Duration fadeIn) const&;

		bool play(Duration fadeIn) const&& = delete;

		/// @brief 開始待ちを含む再生を一時停止します。すでに一時停止中の場合も true を返します。
		bool pause() const noexcept;

		/// @brief フェードアウトが完了した位置で一時停止します。
		/// @param fadeOut 一時停止までの時間
		/// @remark フェードアウト中は isPlaying() が true で、完了すると isPaused() が true になります。
		/// 完了までに音源の末尾に達した場合は自然終了します。
		bool pause(Duration fadeOut) const noexcept;

		/// @brief 再生と先読みを取り消し、再生位置と経過時間を 0 に戻します。設定は保持します。
		bool stop() const noexcept;

		/// @brief フェードアウトしてから停止します。一時停止中はすぐに停止します。
		/// @param fadeOut 停止までの時間
		/// @remark 最後のハンドルを破棄しても、フェードアウトまたは音源の終了まで再生を続けます。
		/// 音源が先に終わった場合も停止し、再生位置と経過時間を 0 に戻します。
		/// @see stop()
		bool stop(Duration fadeOut) const noexcept;

		/// @brief 一時停止を解除し、経過時間を 0 に戻して先頭から再生します。
		/// @remark 停止中に再スタートが受理されなかった場合は、シーク済みの位置から play() で再試行できます。
		bool restart() const&;

		bool restart() const&& = delete;

		/// @brief 経過時間を 0 に戻し、先頭からフェードインします。
		/// @param fadeIn 通常の音量に達するまでの時間
		bool restart(Duration fadeIn) const&;

		bool restart(Duration fadeIn) const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	crossfadeTo
		//
		////////////////////////////////////////////////////////////////

		/// @brief このトラックをフェードアウトしながら別のトラックをフェードインし、切り替え後にこのトラックを停止します。
		/// @param next 切り替え先のトラック。停止中に指定した開始位置から再生します。
		/// @param duration 両方のフェードにかける時間
		/// @param curve 音量変化の曲線
		/// @return 要求を受理すると true。同じトラックのコピー同士や再生枠が不足する場合などは false
		/// @remark 枠不足で受理されなかった場合は next の開始位置と先読みを保ち、空きができたら再試行できます。
		/// 受理後は元の曲を破棄できます。next は再生する間保持してください。
		/// @remark next の準備が整うと両方のフェードを同時に開始します。待つ間に元の曲が通常再生のまま自然終了した場合は、
		/// 準備が整い次第 next だけをフェードインします。無音の時間を減らすには、早めに next.prepare() を呼んでください。
		/// 開始前に next をシークすると移動先の準備を待ち、末尾を指定すると next だけが自然終了します。
		/// 準備待ちの間に元の曲を一時停止または再スタートすると、再開後もこの切り替えは行われません。
		/// 切り替え開始前に next の復号に失敗すると next.state() は State::Failed になり、保持している元の曲は継続します。
		/// 開始後に next が先に終わっても元の曲のフェードアウトは続きます。両方を同期再生し続けるには AudioTrackGroup を使います。
		bool crossfadeTo(const AudioTrack& next, Duration duration, AudioFadeCurve curve = AudioFadeCurve::Linear) const&;

		bool crossfadeTo(const AudioTrack&, Duration, AudioFadeCurve = AudioFadeCurve::Linear) const&& = delete;

		bool crossfadeTo(const AudioTrack&&, Duration, AudioFadeCurve = AudioFadeCurve::Linear) const& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	isReady, state, isPlaying, isPaused, isFading
		//
		////////////////////////////////////////////////////////////////

		/// @brief 先読みの準備ができているかを返します。出力機器や発音枠の確保は保証しません。
		[[nodiscard]]
		bool isReady() const;

		/// @brief 再生状態を返します。空の場合は State::Stopped です。
		[[nodiscard]]
		State state() const noexcept;

		/// @brief 開始待ち、シーク待ち、補充待ちを含む再生中かを返します。一時停止中は false です。
		[[nodiscard]]
		bool isPlaying() const noexcept;

		/// @brief 一時停止中かを返します。
		[[nodiscard]]
		bool isPaused() const noexcept;

		/// @brief 再生や停止、音量変更、曲の切り替えによるフェード中かを返します。
		/// @remark フェードインを指定した再生の開始待ちを含みます。一時停止中は false です。
		[[nodiscard]]
		bool isFading() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	positionFrames, position, elapsed, seekFrame, seek
		//
		////////////////////////////////////////////////////////////////

		/// @brief 次に再生する原音のフレーム位置を返します。原音の末尾で自然終了した場合は frameCount() です。
		/// @remark 合成済みの位置と実際に聞こえる位置には、出力の遅延分の差があります。
		[[nodiscard]]
		uint64 positionFrames() const noexcept;

		/// @brief 原音上の再生位置を時間で返します。反復すると区間の先頭に戻ります。
		[[nodiscard]]
		Duration position() const noexcept;

		/// @brief 反復を含む再生経過時間を返します。一時停止やシーク、先読み待ちの時間は含みません。
		[[nodiscard]]
		Duration elapsed() const noexcept;

		/// @brief 原音のフレーム位置に移動します。停止中は次回の開始位置を指定します。
		/// @param frame 原音の先頭を 0 とする位置。末尾ちょうどを含み、範囲外は受理しません。
		/// @remark 再生中は一時停止の状態と経過時間を維持し、反復回数を初期化します。
		bool seekFrame(uint64 frame) const;

		/// @brief 原音上の時刻に移動します。範囲は 0 秒から duration() までです。
		/// @see seekFrame()
		bool seek(Duration time) const;

		////////////////////////////////////////////////////////////////
		//
		//	setLoop, setLoopFrames, getLoopFrames, exitLoop
		//
		////////////////////////////////////////////////////////////////

		/// @brief 音源全体の無限ループを有効または無効にします。
		/// @param enabled true で有効、false で無効
		/// @remark ループ設定は再生や先読みを開始する前に行います。変更するには一度 stop() してください。
		bool setLoop(Concept::ExactlyBool auto enabled) const noexcept;

		/// @brief 原音上の時間でループ区間を指定します。両端をそれぞれ最も近いフレーム境界に丸めます。
		/// @param begin 区間の先頭
		/// @param end 区間に含めない終端。省略時は音源の末尾
		/// @param repeats 初回の後に戻る回数。省略時は無限
		/// @return 区間が空または範囲外の場合や、再生中、先読み中、先読み済みの場合は false
		bool setLoop(Duration begin, Optional<Duration> end = none, Optional<uint64> repeats = none) const noexcept;

		/// @brief 原音のフレーム単位で [begin, end) を反復します。指定回数が終わると続きから末尾まで再生します。
		/// @param begin 区間の先頭
		/// @param end 区間に含めない終端。省略時は音源の末尾
		/// @param repeats 初回の後に戻る回数。省略時は無限
		/// @see setLoop(Duration, Optional<Duration>, Optional<uint64>)
		bool setLoopFrames(uint64 begin, Optional<uint64> end = none, Optional<uint64> repeats = none) const noexcept;

		/// @brief 保存された区間と反復回数を返します。終端の省略時は frameCount()、設定がない場合は none です。
		[[nodiscard]]
		Optional<Loop> getLoopFrames() const noexcept;

		/// @brief 今回の再生だけ反復を解除します。保存した設定は次のシークや再生時に使われます。
		/// @remark 先読み済みの折り返しは再生されます。周回数を厳密に決めるときは開始前に回数を設定してください。
		bool exitLoop() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setOptions, getOptions, setVolume, getVolume, setPan, getPan, setSpeed, getSpeed
		//
		////////////////////////////////////////////////////////////////

		/// @brief 音量、左右のバランス、再生速度を一括で置き換えます。停止後も設定を保持します。
		/// @return 全項目を受理すると true。範囲外の値がある場合はすべての設定を維持して false
		/// @remark 音量の変更中でも指定した音量に即時に切り替えます。変化を続けるには setPan() や setSpeed() を使ってください。
		bool setOptions(const Options& options) const noexcept;

		/// @brief 最後に受理された設定を返します。空の場合は音量 0、パン 0、速度 1 です。
		[[nodiscard]]
		Options getOptions() const noexcept;

		/// @brief 音量の倍率を変更します。
		/// @param volume 音量の倍率。範囲は AudioPlaybackOptions::volume と同じです。
		bool setVolume(double volume) const noexcept;

		/// @brief 指定した時間をかけて音量を変更します。再生や停止、曲の切り替えのフェードとは独立して変化します。
		/// @param volume 変更後の倍率。範囲は AudioPlaybackOptions::volume と同じです。
		/// @param fadeTime 指定した音量に達するまでの時間
		/// @remark 再生中の曲に対して次の合成までに音量を複数回指定すると、最後の即時変更の値から最後の指定音量へ変化します。
		/// 即時変更がない場合は、その時点の音量から変化します。
		bool setVolume(double volume, Duration fadeTime) const noexcept;

		/// @brief 最後に受理された設定音量を返します。音量変更の途中も変更先の値を返し、フェードの倍率は含みません。
		[[nodiscard]]
		double getVolume() const noexcept;

		/// @brief 左右のバランスを変更します。
		/// @param pan 左右のバランス（−1 ～ 1）
		bool setPan(double pan) const noexcept;

		/// @brief 最後に受理された左右のバランスを返します。
		[[nodiscard]]
		double getPan() const noexcept;

		/// @brief 再生速度を変更します。音の高さも変わります。
		/// @param speed 速度の倍率（0.25 ～ 4）
		bool setSpeed(double speed) const noexcept;

		/// @brief 最後に受理された再生速度の倍率を返します。
		/// @remark 同期再生中も単独再生時の設定を返します。同期再生の速度は AudioTrackGroup::getSpeed() で取得できます。
		[[nodiscard]]
		double getSpeed() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setBus, getBus
		//
		////////////////////////////////////////////////////////////////

		/// @brief このトラックの出力先を変更します。既定は AudioMixer::Music です。
		/// @param bus 出力先のミキサーバス
		/// @remark 再生中は再生位置やフェードを保ったまま切り替えます。停止や setOptions() でも出力先を保持します。
		bool setBus(AudioBus bus) const noexcept;

		/// @brief 最後に受理された出力先を返します。空の場合は AudioMixer::Music です。
		[[nodiscard]]
		AudioBus getBus() const noexcept;

	private:

		friend class detail::AudioPlaybackSystem;
		friend class AudioTrackGroup;

		struct AudioTrackDetail;
		std::shared_ptr<AudioTrackDetail> pImpl;

		[[nodiscard]]
		const detail::AudioTrackPlayer& player() const noexcept;

		bool setWholeLoop(bool enabled) const noexcept;

		[[nodiscard]]
		static AudioTrack OpenStream(std::unique_ptr<IReader> reader, FilePathView pathHint, AudioFormat format);
	};
}

# include "detail/AudioTrack.ipp"

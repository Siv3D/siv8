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
# include <initializer_list>
# include <memory>
# include "AudioTrack.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	AudioTrackGroup
	//
	////////////////////////////////////////////////////////////////

	/// @brief 複数のトラックを同期再生し、再生位置を保ったまま曲のアレンジを切り替えます。
	/// @remark 全曲を同時に開始し、聞こえない曲も同じ速度で再生します。テンポやループ区間の長さは素材側で揃えてください。
	/// 無音の曲も再生枠を使い、復号が続きます。切り替え後に元の曲を停止する場合は AudioTrack::crossfadeTo() を使えます。
	/// @remark 同期再生中も、音量、パン、出力先のバスは各トラックで設定できます。速度や再生位置の変更、一時停止、停止はグループに対して行います。
	/// 選択中の曲が終わると、切り替えの途中でも全曲がその時点で終了します。ほかの曲が先に終わっても選択中の曲は再生を続けます。
	/// 一部の曲が先に終了した場合、全曲のシークや再スタートには一度停止してから再生し直してください。
	/// コピーは同じ同期再生を共有します。最後のハンドルを破棄すると同期再生を停止しますが、stop() で指定したフェードアウトは完了まで続きます。
	/// @remark 構築、操作、状態の確認、最後のハンドルの破棄はゲームスレッドで行ってください。
	/// 操作の戻り値は要求を受け付けたときに true です。空のグループへの操作や負のフェード時間は受理しません。
	/// @code
	/// const auto field = AudioTrack::Stream(U"field.ogg");
	/// const auto battle = AudioTrack::Stream(U"battle.ogg");
	/// const AudioTrackGroup music{ field, battle };
	/// music.play(field);
	/// // 戦闘を始めるとき
	/// music.crossfadeTo(battle, 1s);
	/// @endcode
	class AudioTrackGroup
	{
	public:

		/// @brief 同期再生の状態です。
		using State = AudioTrack::State;

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 空のグループを作成します。
		[[nodiscard]]
		AudioTrackGroup() noexcept = default;

		/// @brief 同期再生するトラックをまとめます。構築後に元のハンドルを破棄できます。
		/// @param tracks トラックの一覧。空の一覧、空のトラック、同じトラックの重複がある場合は空のグループになります。
		[[nodiscard]]
		explicit AudioTrackGroup(std::initializer_list<AudioTrack> tracks);

		////////////////////////////////////////////////////////////////
		//
		//	isEmpty, operator bool, release
		//
		////////////////////////////////////////////////////////////////

		/// @brief グループが空かを返します。
		[[nodiscard]]
		bool isEmpty() const noexcept;

		/// @brief グループが空でない場合に true を返します。
		[[nodiscard]]
		explicit operator bool() const noexcept;

		/// @brief このハンドルを空にします。ほかのコピーが残っている間は同期再生を継続します。
		void release() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	prepare, play, pause, stop, restart
		//
		////////////////////////////////////////////////////////////////

		/// @brief 再生せずに全曲の先読みを開始します。play() 前の呼び出しは任意です。
		bool prepare() const&;

		bool prepare() const&& = delete;

		/// @brief 最初のトラックを聞こえる状態で同期再生を開始します。一時停止中は再開します。
		/// @param fadeIn フェードインの時間。0 秒で即時に再生
		/// @remark 一時停止へのフェード中に呼ぶと、一時停止を取り消してその時点の音量から戻します。
		/// @remark 再生に必要な枠が不足した場合や出力機器の開始に失敗した場合、停止中にシークした位置から再試行できます。
		bool play(Duration fadeIn = {}) const&;

		bool play(Duration = {}) const&& = delete;

		/// @brief 指定したトラックを聞こえる状態で全曲を同時に再生します。
		/// @param initial 最初に聞こえるトラック。グループに含まれるトラックまたはそのコピー
		/// @param fadeIn フェードインの時間。0 秒で即時に再生
		/// @see play(Duration)
		bool play(const AudioTrack& initial, Duration fadeIn = {}) const&;

		bool play(const AudioTrack&, Duration = {}) const&& = delete;

		/// @brief 同期したまま全曲を一時停止します。
		/// @param fadeOut 一時停止までのフェードアウト時間
		bool pause(Duration fadeOut = {}) const;

		/// @brief 全曲を停止し、グループの再生位置と経過時間を 0 に戻します。
		/// @param fadeOut 停止までのフェードアウト時間。一時停止中はすぐに停止します。
		/// @remark 同期再生の開始前に、あとから単独または別グループでシークした曲は、その開始位置と先読みを保ちます。
		bool stop(Duration fadeOut = {}) const;

		/// @brief 一時停止を解除し、直前に選択した曲を聞こえる状態で全曲を先頭から再生します。初回は先頭の曲を選びます。
		/// @param fadeIn フェードインの時間
		/// @remark 停止中に再スタートが受理されなかった場合は、シーク済みの位置から play() で再試行できます。
		bool restart(Duration fadeIn = {}) const&;

		bool restart(Duration = {}) const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	crossfadeTo
		//
		////////////////////////////////////////////////////////////////

		/// @brief 全曲の同期再生を続けながら、聞こえる曲を切り替えます。
		/// @param next 切り替え先。グループに含まれるトラックまたはそのコピー
		/// @param duration 切り替えにかける時間。0 秒で即時に切り替え
		/// @param curve 音量変化の曲線
		/// @remark グループと next が同期再生中の場合に切り替えられます。一時停止や停止へのフェード中は受け付けません。
		/// 選択中の曲をもう一度指定してもフェードはやり直しません。最初に聞こえる曲は play(initial) で指定します。
		bool crossfadeTo(const AudioTrack& next, Duration duration, AudioFadeCurve curve = AudioFadeCurve::Linear) const;

		////////////////////////////////////////////////////////////////
		//
		//	isReady, state, isPlaying, isPaused, isFading
		//
		////////////////////////////////////////////////////////////////

		/// @brief 全曲の先読みの準備ができているかを返します。全曲分の再生枠の確保は保証しません。
		[[nodiscard]]
		bool isReady() const;

		/// @brief 同期再生の状態を返します。空の場合は State::Stopped です。
		[[nodiscard]]
		State state() const noexcept;

		/// @brief 開始待ちや補充待ちを含めて再生中かを返します。
		[[nodiscard]]
		bool isPlaying() const noexcept;

		/// @brief 一時停止中かを返します。
		[[nodiscard]]
		bool isPaused() const noexcept;

		/// @brief グループ内でフェード中かを返します。先読みやシークのために保留中のフェードも含みます。
		/// @remark 一時停止中は false です。中断した曲の切り替えは再生を再開すると続きます。
		[[nodiscard]]
		bool isFading() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	position, elapsed, seek
		//
		////////////////////////////////////////////////////////////////

		/// @brief 原音上の再生位置を時間で返します。
		/// @remark 再生前の先読み中は次回の開始位置を返します。
		[[nodiscard]]
		Duration position() const noexcept;

		/// @brief 反復を含む再生経過時間を返します。
		[[nodiscard]]
		Duration elapsed() const noexcept;

		/// @brief 全曲を原音上の同じ時刻に移動します。
		/// @param time 全曲の範囲に収まる時刻
		/// @return 要求を受理すると true。停止中に先読み枠が不足した場合は、各曲の開始位置と先読みを保って false を返します。
		/// @remark 停止中に指定した時刻は同期再生の開始または stop() まで保持します。
		/// 途中で一部の曲を単独再生して停止しても、prepare() または play() で全曲をこの時刻に揃えます。
		bool seek(Duration time) const;

		////////////////////////////////////////////////////////////////
		//
		//	setVolume, getVolume, setSpeed, getSpeed
		//
		////////////////////////////////////////////////////////////////

		/// @brief 個別の音量に掛けるグループ全体の音量を変更します。
		/// @param volume 音量の倍率。範囲は AudioPlaybackOptions::volume と同じです。
		bool setVolume(double volume) const;

		/// @brief グループ全体の設定音量を返します。
		[[nodiscard]]
		double getVolume() const noexcept;

		/// @brief 全曲の再生速度を変更します。音の高さも変わります。
		/// @param speed 速度の倍率（0.25 ～ 4）
		bool setSpeed(double speed) const;

		/// @brief 同期再生の設定速度を返します。
		[[nodiscard]]
		double getSpeed() const noexcept;

	private:

		struct AudioTrackGroupDetail;
		std::shared_ptr<AudioTrackGroupDetail> pImpl;
	};
}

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
# include "Duration.hpp"

namespace s3d
{
	namespace detail
	{
		struct AudioBusFactory;
		class AudioTrackPlayer;
	}

	////////////////////////////////////////////////////////////////
	//
	//	AudioBus
	//
	////////////////////////////////////////////////////////////////

	/// @brief 複数の音をまとめて音量調整するための出力先です。
	/// @remark AudioMixer の定数を使用します。コピーは同じバスを操作します。
	/// 音量は各音の音量に乗算され、全バスの合成後に AudioMixer::Master の音量が適用されます。
	/// 設定と取得はゲームスレッドで行います。再生前の設定だけでは出力機器を起動しません。
	/// 出力機器が切断されている間は、マスターを含む音量フェードや曲の再生位置は進みません。
	/// @code
	/// const SoundEffect click{ U"click.wav" };
	/// AudioMixer::Music.setVolume(0.5);
	/// AudioMixer::Effects.setMuted(true);
	/// click.playOneShot(AudioMixer::UI);
	/// @endcode
	class AudioBus
	{
	public:

		/// @brief 音量の倍率を変更します。フェード中はその時点の音量から変更します。
		/// @param volume 変更後の倍率。初期値は 1 で、範囲は AudioPlaybackOptions::volume と同じです。
		/// @param fadeTime 変更にかける時間。0 秒で即時に変更し、負の時間は受理しません。
		/// @return 要求を受理すると true。音量や時間が範囲外の場合は設定を維持して false
		/// @remark 出力開始前に指定したフェードは最初の出力から始まり、バスに音がない間やミュート中も進みます。
		/// 指定時間をかけて直線的に変化します。毎フレーム指定すると、そのたびにフェードをやり直します。
		bool setVolume(double volume, Duration fadeTime = {}) const noexcept;

		/// @brief 最後に受理された設定音量を返します。フェード中も変更先の値を返し、ミュートは反映しません。
		[[nodiscard]]
		double getVolume() const noexcept;

		/// @brief 再生位置や音量の変化を止めずに、このバスの出力をミュートまたは解除します。
		/// @param muted ミュートする場合は true
		/// @return 要求を受理すると true
		bool setMuted(bool muted) const noexcept;

		/// @brief このバスのミュート設定を返します。初期値は false です。
		[[nodiscard]]
		bool isMuted() const noexcept;

		/// @brief このバスの音量フェードが開始待ちまたは進行中の場合に true を返します。
		[[nodiscard]]
		bool isFading() const noexcept;

		/// @brief 通常バスのインデックス (0～7) を返します。
		[[nodiscard]]
		constexpr uint32 index() const noexcept;

		/// @brief 同じ出力先かを返します。
		[[nodiscard]]
		constexpr bool operator ==(const AudioBus&) const noexcept = default;

	private:

		friend struct detail::AudioBusFactory;
		friend class detail::AudioTrackPlayer;

		uint32 m_index;

		explicit constexpr AudioBus(uint32 index) noexcept;
	};

	////////////////////////////////////////////////////////////////
	//
	//	AudioMaster
	//
	////////////////////////////////////////////////////////////////

	/// @brief 全バスを合成した後の音量を操作します。個別の音の出力先には指定できません。
	/// @remark 音量、フェード、ミュートの指定方法は AudioBus と共通です。
	class AudioMaster
	{
	public:

		/// @brief 全体の音量を変更します。
		/// @see AudioBus::setVolume()
		bool setVolume(double volume, Duration fadeTime = {}) const noexcept;

		/// @brief 全体の設定音量を返します。
		[[nodiscard]]
		double getVolume() const noexcept;

		/// @brief 全体のミュートを設定します。各バスの設定は維持されます。
		/// @see AudioBus::setMuted()
		bool setMuted(bool muted) const noexcept;

		/// @brief 全体のミュート設定を返します。
		[[nodiscard]]
		bool isMuted() const noexcept;

		/// @brief 全体の音量フェードが開始待ちまたは進行中の場合に true を返します。
		[[nodiscard]]
		bool isFading() const noexcept;
	};
}

# include "detail/AudioMixer.ipp"

namespace s3d::AudioMixer
{
	/// @brief 初回再生に備えて既定の音声出力機器を開きます。呼び出しは任意です。
	/// @return 機器を開けた場合や、すでに準備済みまたは出力中の場合は true。準備できない場合や出力の自動復帰待ちの場合は false
	/// @remark 初回再生時に機器を開く時間を省くため、ロード画面などでゲームスレッドから呼び出します。
	/// 機器が開くまで待ちます。音声出力やフェードは開始しません。曲の先読みには AudioTrack::prepare() を使います。
	bool PrepareOutput();

	/// @brief BGM 用のバス。AudioTrack の既定の出力先です。
	inline constexpr AudioBus Music = detail::AudioBusFactory::Make<0>();

	/// @brief 効果音用のバス。SoundEffect の既定の出力先です。
	inline constexpr AudioBus Effects = detail::AudioBusFactory::Make<1>();

	/// @brief セリフやナレーション用のバスです。
	inline constexpr AudioBus Dialogue = detail::AudioBusFactory::Make<2>();

	/// @brief 操作音や通知音用のバスです。
	inline constexpr AudioBus UI = detail::AudioBusFactory::Make<3>();

	/// @brief アプリケーションで自由に用途を決められるバスです。
	/// @{
	inline constexpr AudioBus User0 = detail::AudioBusFactory::Make<4>();
	inline constexpr AudioBus User1 = detail::AudioBusFactory::Make<5>();
	inline constexpr AudioBus User2 = detail::AudioBusFactory::Make<6>();
	inline constexpr AudioBus User3 = detail::AudioBusFactory::Make<7>();
	/// @}

	/// @brief 全バスの出力に共通の音量とミュートを設定します。
	inline constexpr AudioMaster Master{};
}

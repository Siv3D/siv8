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
# include "AudioFormat.hpp"
# include "AudioMixer.hpp"
# include "AudioPlaybackOptions.hpp"
# include "IReader.hpp"
# include "WaveView.hpp"

namespace s3d
{
	namespace detail
	{
		class AudioPlaybackSystem;
		struct AudioPlaybackContext;
	}

	////////////////////////////////////////////////////////////////
	//
	//	SoundEffect
	//
	////////////////////////////////////////////////////////////////

	/// @brief 同じ音を何度でも重ねて鳴らせる効果音です。
	/// @remark 構築時に音声全体を読み込んで再生用の波形を用意します。繰り返し鳴らすときは同じ素材を再利用してください。
	/// @remark コピーは同じ素材を共有します。発音後に素材や Voice を破棄しても音は鳴り続けます。
	/// 発音、再生状態の確認、再生中の音の操作はゲームスレッドで行ってください。
	/// @code
	/// const SoundEffect shot{ U"shot.wav" };
	/// shot.playOneShot();
	/// shot.playOneShot(0.5);
	/// auto voice = shot.playOneShot({ .pan = -0.5, .speed = 1.2 });
	/// voice.setVolume(0.8);
	/// @endcode
	class SoundEffect
	{
	public:

		/// @brief 1 回の発音に適用する設定です。
		using Options = AudioPlaybackOptions;

		////////////////////////////////////////////////////////////////
		//
		//	Voice
		//
		////////////////////////////////////////////////////////////////

		/// @brief playOneShot() で鳴らした 1 音を操作するハンドルです。
		/// @remark コピーは同じ発音を参照します。停止要求の受理後や再生終了後は無効になります。
		/// 設定の変更は受理されるとすべてのコピーから確認でき、音にはミキサーが指示を受け取った時点で反映されます。
		/// 無効なハンドルへの操作や、受け付けられなかった操作は false を返します。
		class Voice
		{
		public:

			/// @brief 無効なハンドルを作成します。
			[[nodiscard]]
			Voice() noexcept = default;

			/// @brief 開始待ちを含め、この音が再生中かを返します。
			[[nodiscard]]
			bool isPlaying() const noexcept;

			/// @brief isPlaying() と同じ結果を返します。
			[[nodiscard]]
			explicit operator bool() const noexcept;

			/// @brief この音だけを停止します。
			/// @return 停止要求が受理された場合は true
			/// @remark 受理直後にハンドルは無効になります。発音枠はミキサーが停止を処理した後で再利用できます。
			bool stop() const noexcept;

			/// @brief 音量の倍率を変更します。
			/// @param volume 変更後の倍率。範囲は AudioPlaybackOptions::volume と同じです。
			bool setVolume(double volume) const noexcept;

			/// @brief 左右のバランスを変更します。
			/// @param pan 左右のバランス（−1 ～ 1）
			bool setPan(double pan) const noexcept;

			/// @brief 再生速度を変更します。音の高さも変わります。
			/// @param speed 速度の倍率（0.25 ～ 4）
			bool setSpeed(double speed) const noexcept;

			/// @brief この音だけの出力先を変更します。再生位置や音量などの設定は維持します。
			/// @param bus 変更先のミキサーバス
			bool setBus(AudioBus bus) const noexcept;

			/// @brief 最後に受理された音量の倍率を返します。無効な場合は 0 です。
			[[nodiscard]]
			double getVolume() const noexcept;

			/// @brief 最後に受理された左右のバランスを返します。無効な場合は 0 です。
			[[nodiscard]]
			double getPan() const noexcept;

			/// @brief 最後に受理された再生速度の倍率を返します。無効な場合は 1 です。
			[[nodiscard]]
			double getSpeed() const noexcept;

			/// @brief 最後に受理された出力先を返します。無効な場合は AudioMixer::Effects です。
			[[nodiscard]]
			AudioBus getBus() const noexcept;

		private:

			friend class SoundEffect;

			std::weak_ptr<detail::AudioPlaybackContext> m_context;
			uint32 m_slot = 0;
			uint64 m_generation = 0;

			[[nodiscard]]
			Options options() const noexcept;
		};

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 空の効果音を作成します。
		[[nodiscard]]
		SoundEffect() noexcept = default;

		/// @brief ファイルから効果音を作成します。読み込めない場合や波形が空の場合は空になります。
		/// @param path 音声ファイルのパス
		/// @param format 音声形式。省略時は自動判定します。
		[[nodiscard]]
		explicit SoundEffect(FilePathView path, AudioFormat format = AudioFormat::Unspecified);

		/// @brief リーダーの所有権を受け取って効果音を作成します。読み込めない場合や波形が空の場合は空になります。
		/// @param reader 音声データを読み込むリーダー
		/// @param format 音声形式。省略時は自動判定します。
		[[nodiscard]]
		explicit SoundEffect(std::unique_ptr<IReader> reader, AudioFormat format = AudioFormat::Unspecified);

		/// @brief 一時リーダーを受け取って効果音を作成します。
		/// @see SoundEffect(std::unique_ptr<IReader>, AudioFormat)
		template <ReaderObject Reader>
		[[nodiscard]]
		explicit SoundEffect(Reader&& reader, AudioFormat format = AudioFormat::Unspecified);

		/// @brief 波形またはその一部から効果音を作成します。構築後は元の波形を破棄できます。
		[[nodiscard]]
		explicit SoundEffect(WaveView wave);

		/// @brief 波形の所有権を受け取って効果音を作成します。
		[[nodiscard]]
		explicit SoundEffect(Wave&& wave);

		////////////////////////////////////////////////////////////////
		//
		//	isEmpty, operator bool, release, duration
		//
		////////////////////////////////////////////////////////////////

		/// @brief 素材が空かを返します。
		[[nodiscard]]
		bool isEmpty() const noexcept;

		/// @brief 素材が空でない場合に true を返します。出力機器の状態は判定しません。
		[[nodiscard]]
		explicit operator bool() const noexcept;

		/// @brief このハンドルだけを空にします。再生中の音やコピーには影響しません。
		void release() noexcept;

		/// @brief 等速での原音の長さを返します。空の場合は 0 秒です。
		[[nodiscard]]
		Duration duration() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	playOneShot
		//
		////////////////////////////////////////////////////////////////

		/// @brief 既定の設定で 1 回鳴らします。呼び出すたびに別の音として重ねて再生できます。
		/// @return この音を操作するハンドル。再生要求に失敗した場合は無効なハンドル
		/// @remark 出力先を省略すると AudioMixer::Effects に出力します。
		/// @remark 戻り値は無視できます。素材が空のときや、出力開始に失敗したとき、発音枠が足りないときなどは発音できません。
		/// 初回の出力開始に繰り返し失敗すると、しばらく発音を見送ります。すぐに機器を開き直すには AudioMixer::PrepareOutput() を使います。
		/// 出力の停止を検知してから復帰するまでの新しい要求は受け付けず、復帰後にも持ち越しません。
		/// 短い音は戻り値を確認するまでに再生が終了していることがあります。
		Voice playOneShot() const;

		/// @brief 音量だけを指定して 1 回鳴らします。
		/// @param volume 音量の倍率。範囲は AudioPlaybackOptions::volume と同じです。
		/// @see playOneShot()
		Voice playOneShot(Concept::Number auto volume) const;

		/// @brief この発音にだけ設定を適用して 1 回鳴らします。
		/// @param options 音量、左右のバランス、再生速度
		/// @see playOneShot()
		Voice playOneShot(const Options& options) const;

		/// @brief 指定したミキサーバスに最初のフレームから出力します。
		/// @param bus この音の出力先
		/// @param options 音量、左右のバランス、再生速度
		/// @see playOneShot()
		/// @code
		/// const SoundEffect click{ U"click.wav" };
		/// click.playOneShot(AudioMixer::UI, { .volume = 0.5 });
		/// @endcode
		Voice playOneShot(AudioBus bus, const Options& options = {}) const;

		////////////////////////////////////////////////////////////////
		//
		//	isPlaying, activeVoiceCount, stopAll
		//
		////////////////////////////////////////////////////////////////

		/// @brief この素材から鳴らした音が 1 つ以上再生中かを返します。開始待ちを含みます。
		[[nodiscard]]
		bool isPlaying() const noexcept;

		/// @brief 開始待ちを含め、この素材とそのコピーから鳴らした再生中の音の数を返します。
		[[nodiscard]]
		size_t activeVoiceCount() const noexcept;

		/// @brief この素材とそのコピーから鳴らした音をすべて停止します。
		/// @return 全件を受理した場合や、有効な素材で停止対象がない場合は true。空または受理できない場合は false
		/// @remark 同じファイルから別に作成した素材には影響しません。一部の音だけに停止要求を送ることはありません。
		bool stopAll() const noexcept;

	private:

		friend class detail::AudioPlaybackSystem;

		std::shared_ptr<const Wave> m_wave;
		std::weak_ptr<detail::AudioPlaybackContext> m_context;
		Duration m_duration{};

		void init(Wave&& prepared, Duration duration);
	};
}

# include "detail/SoundEffect.ipp"

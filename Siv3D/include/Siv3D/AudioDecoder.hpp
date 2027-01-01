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
# include "Common.hpp"
# include "Wave.hpp"
# include "IAudioDecoder.hpp"

namespace s3d
{
	namespace AudioDecoder
	{
		////////////////////////////////////////////////////////////////
		//
		//	GetAudioFormat
		//
		////////////////////////////////////////////////////////////////

		/// @brief 音声ファイルのフォーマットを取得します。
		/// @param path 音声ファイルのパス
		/// @return 音声ファイルのフォーマット、取得に失敗した場合は AudioFormat::Unknown
		[[nodiscard]]
		AudioFormat GetAudioFormat(FilePathView path);

		/// @brief 音声ファイルのフォーマットを取得します。
		/// @param reader Reader オブジェクト
		/// @return 音声ファイルのフォーマット、取得に失敗した場合は AudioFormat::Unknown
		[[nodiscard]]
		AudioFormat GetAudioFormat(const IReader& reader);

		////////////////////////////////////////////////////////////////
		//
		//	GetAudioInfo
		//
		////////////////////////////////////////////////////////////////

		/// @anchor audio_decoder_info
		/// @brief 音声全体を Wave に展開せずに、音声ファイルの情報を取得します。
		/// @param path 音声ファイルのパス
		/// @param audioFormat 音声フォーマット。省略時はヘッダと拡張子から判定します。未登録の形式を指定すると失敗します。
		/// @return 音声の情報。デコーダが情報取得に対応しない場合や取得に失敗した場合は none
		/// @remark ヘッダから長さが分からない MP3 などでは frameCount が none になります。音声全体が正常にデコードできるかは検査しません。
		[[nodiscard]]
		Optional<AudioInfo> GetAudioInfo(FilePathView path, AudioFormat audioFormat = AudioFormat::Unspecified);

		/// @brief デコーダ名を指定して音声ファイルの情報を取得します。
		/// @param path 音声ファイルのパス
		/// @param decoderName デコーダ名。未登録の名前を指定すると失敗します。
		/// @return 音声の情報。取得できない場合は none
		/// @see @ref audio_decoder_info "音声情報の取得"
		[[nodiscard]]
		Optional<AudioInfo> GetAudioInfo(FilePathView path, StringView decoderName);

		/// @brief 読み込み位置を変えずに、現在位置から始まる音声の情報を取得します。
		/// @param reader 先読み可能な Reader
		/// @param audioFormat 音声フォーマット。省略時はヘッダから判定します。未登録の形式を指定すると失敗します。
		/// @return 音声の情報。取得できない場合は none
		/// @see @ref audio_decoder_info "音声情報の取得"
		[[nodiscard]]
		Optional<AudioInfo> GetAudioInfo(const IReader& reader, AudioFormat audioFormat = AudioFormat::Unspecified);

		/// @brief デコーダ名を指定し、読み込み位置を変えずに現在位置から始まる音声の情報を取得します。
		/// @param reader 先読み可能な Reader
		/// @param decoderName デコーダ名。未登録の名前を指定すると失敗します。
		/// @return 音声の情報。取得できない場合は none
		/// @see @ref audio_decoder_info "音声情報の取得"
		[[nodiscard]]
		Optional<AudioInfo> GetAudioInfo(const IReader& reader, StringView decoderName);

		////////////////////////////////////////////////////////////////
		//
		//	GetLoopInfo
		//
		////////////////////////////////////////////////////////////////

		/// @anchor audio_decoder_loop
		/// @brief 音声ファイルに記録されたループ区間を原音のフレーム単位で取得します。
		/// @param path 音声ファイルのパス
		/// @param audioFormat 音声フォーマット。省略時はヘッダと拡張子から判定します。
		/// @return ループ区間 [begin, end)。未設定、未対応、不正、または区間が一意に決まらない場合は none
		/// @remark WAV の smpl と、Ogg Vorbis・Ogg Opus・FLAC の LOOPSTART と LOOPLENGTH または LOOPEND（終端を含まない）に対応します。
		/// 音声全体は検査しないため、長さが不明な場合は範囲外の値を返すことがあります。
		/// 再生には先読み前に AudioTrack::setLoopFrames() で適用し、戻り値を確認してください。
		[[nodiscard]]
		Optional<AudioLoopInfo> GetLoopInfo(FilePathView path, AudioFormat audioFormat = AudioFormat::Unspecified);

		/// @brief デコーダ名を指定して音声ファイルのループ区間を取得します。
		/// @param path 音声ファイルのパス
		/// @param decoderName デコーダ名
		/// @return 原音のループ区間。取得できない場合は none
		/// @see @ref audio_decoder_loop "ループ区間の取得"
		[[nodiscard]]
		Optional<AudioLoopInfo> GetLoopInfo(FilePathView path, StringView decoderName);

		/// @brief 読み込み位置を変えずに、現在位置から始まる音声のループ区間を取得します。
		/// @param reader 先読み可能な Reader
		/// @param audioFormat 音声フォーマット。省略時はヘッダから判定します。
		/// @return 原音のループ区間。取得できない場合は none
		/// @see @ref audio_decoder_loop "ループ区間の取得"
		[[nodiscard]]
		Optional<AudioLoopInfo> GetLoopInfo(const IReader& reader, AudioFormat audioFormat = AudioFormat::Unspecified);

		/// @brief デコーダ名を指定し、読み込み位置を変えずに現在位置から始まる音声のループ区間を取得します。
		/// @param reader 先読み可能な Reader
		/// @param decoderName デコーダ名
		/// @return 原音のループ区間。取得できない場合は none
		/// @see @ref audio_decoder_loop "ループ区間の取得"
		[[nodiscard]]
		Optional<AudioLoopInfo> GetLoopInfo(const IReader& reader, StringView decoderName);

		////////////////////////////////////////////////////////////////
		//
		//	Decode
		//
		////////////////////////////////////////////////////////////////

		/// @brief 音声ファイルをデコードします。
		/// @param path 音声ファイルのパス
		/// @param audioFormat 音声フォーマット。省略時はヘッダと拡張子から判定します。未登録の形式を指定すると失敗します。
		/// @return デコードされた波形、デコードに失敗した場合は空の波形
		[[nodiscard]]
		Wave Decode(FilePathView path, AudioFormat audioFormat = AudioFormat::Unspecified);

		/// @brief 音声ファイルをデコードします。
		/// @param path 音声ファイルのパス
		/// @param decoderName 使用するデコーダの名前。未登録の名前を指定すると失敗します。
		/// @return デコードされた波形、デコードに失敗した場合は空の波形
		[[nodiscard]]
		Wave Decode(FilePathView path, StringView decoderName);

		/// @brief 音声ファイルをデコードします。
		/// @param reader Reader オブジェクト
		/// @param audioFormat 音声フォーマット。省略時はヘッダから判定します。未登録の形式を指定すると失敗します。
		/// @return デコードされた波形、デコードに失敗した場合は空の波形
		[[nodiscard]]
		Wave Decode(std::unique_ptr<IReader> reader, AudioFormat audioFormat = AudioFormat::Unspecified);

		/// @brief 音声ファイルをデコードします。
		/// @param reader Reader オブジェクト
		/// @param decoderName 使用するデコーダの名前。未登録の名前を指定すると失敗します。
		/// @return デコードされた波形、デコードに失敗した場合は空の波形
		[[nodiscard]]
		Wave Decode(std::unique_ptr<IReader> reader, StringView decoderName);

		/// @brief 音声ファイルをデコードします。
		/// @tparam Reader Reader オブジェクトの型
		/// @param reader Reader オブジェクト
		/// @param audioFormat 音声フォーマット。省略時はヘッダから判定します。未登録の形式を指定すると失敗します。
		/// @return デコードされた波形、デコードに失敗した場合は空の波形
		template <ReaderObject Reader>
		[[nodiscard]]
		Wave Decode(Reader&& reader, AudioFormat audioFormat = AudioFormat::Unspecified);

		/// @brief 音声ファイルをデコードします。
		/// @tparam Reader Reader オブジェクトの型
		/// @param reader Reader オブジェクト
		/// @param decoderName 使用するデコーダの名前。未登録の名前を指定すると失敗します。
		/// @return デコードされた波形、デコードに失敗した場合は空の波形
		template <ReaderObject Reader>
		[[nodiscard]]
		Wave Decode(Reader&& reader, StringView decoderName);

		////////////////////////////////////////////////////////////////
		//
		//	Add
		//
		////////////////////////////////////////////////////////////////

		/// @brief 音声デコーダを登録します。
		/// @tparam AudioDecoder 音声デコーダの型
		/// @return 登録に成功した場合 true, それ以外の場合は false
		template <class AudioDecoder>
			requires std::derived_from<AudioDecoder, IAudioDecoder>
		bool Add();

		/// @brief 音声デコーダを登録します。
		/// @param decoder 音声デコーダ
		/// @return 登録に成功した場合 true, それ以外の場合は false
		bool Add(std::unique_ptr<IAudioDecoder> decoder);

		////////////////////////////////////////////////////////////////
		//
		//	Remove
		//
		////////////////////////////////////////////////////////////////

		/// @brief 音声デコーダを登録解除します。
		/// @param decoderName 音声デコーダの名前
		void Remove(StringView decoderName);

		////////////////////////////////////////////////////////////////
		//
		//	IsRegistered
		//
		////////////////////////////////////////////////////////////////

		/// @brief 音声デコーダが登録されているかを返します。
		/// @param decoderName 音声デコーダの名前
		/// @return 登録されている場合 true, それ以外の場合は false
		[[nodiscard]]
		bool IsRegistered(StringView decoderName) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Enum
		//
		////////////////////////////////////////////////////////////////

		/// @brief 登録されている音声デコーダの一覧を返します。
		/// @return 登録されている音声デコーダの一覧
		[[nodiscard]]
		const Array<std::unique_ptr<IAudioDecoder>>& Enum() noexcept;
	}
}

# include "detail/AudioDecoder.ipp"

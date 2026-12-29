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
# include "AnimatedImageEncodeError.hpp"
# include "AnimatedWebPOptions.hpp"
# include "AnimatedImageFrame.hpp"

namespace s3d
{
	class IWriter;

	/// @brief アニメーション WebP を 1 フレームずつ書き出します。
	/// @remark ファイルは close() の成功で確定します。書き込みの失敗、再オープン、破棄は未確定のファイルを取り消します。
	/// @remark 圧縮結果は 1 枚分ずつ書き出します。可逆圧縮では前の画像を保持して差分を保存します。
	/// シークできない出力先には WebPEncoder の一括保存を使います。
	/// @see @ref animated_webp_options
	class AnimatedWebPWriter
	{
	public:

		/// @brief 閉じた状態のライターを作成します。
		[[nodiscard]]
		AnimatedWebPWriter() noexcept;

		/// @brief ファイルへの出力を開始します。
		/// @see @ref animated_webp_open
		[[nodiscard]]
		explicit AnimatedWebPWriter(FilePathView path, Size size, const AnimatedWebPWriterOptions& options = {});

		/// @brief 借用した出力先に書き込みを開始します。
		/// @see @ref animated_webp_writer_open
		[[nodiscard]]
		explicit AnimatedWebPWriter(IWriter& writer, Size size, const AnimatedWebPWriterOptions& options = {});

		AnimatedWebPWriter(const AnimatedWebPWriter&) = delete;
		AnimatedWebPWriter& operator =(const AnimatedWebPWriter&) = delete;
		AnimatedWebPWriter(AnimatedWebPWriter&&) noexcept;
		AnimatedWebPWriter& operator =(AnimatedWebPWriter&&) noexcept;
		~AnimatedWebPWriter();

		/// @anchor animated_webp_open
		/// @brief ファイルへの出力を開始します。close() が成功したときだけ既存のファイルを置き換えます。
		/// @param path 保存先のファイルパス（`U"output/movie.webp"` など）
		/// @param size キャンバスのサイズ。各辺は 1～16,383 ピクセルです。
		/// @param options 保存設定
		/// @return 出力を開始できた場合は true
		/// @remark 保存先のフォルダがなければ作成します。ファイル自体がシンボリックリンクの場合は、リンク先のパスを指定してください。
		bool open(FilePathView path, Size size, const AnimatedWebPWriterOptions& options = {});

		/// @anchor animated_webp_writer_open
		/// @brief シーク可能な writer の現在位置から書き込みを開始します。
		/// @param writer close() または取り消しまで借用する出力先。借用中は移動・破棄や別の書き込み、位置変更をしないでください。
		/// @return 出力を開始できた場合は true
		/// @remark close() でファイルサイズなどを書き戻し、書き込み位置をアニメーション WebP の末尾に戻します。
		/// writer は閉じません。途中の失敗や取り消しでも書き込まれたデータは残ります。
		/// @see @ref animated_webp_open
		bool open(IWriter& writer, Size size, const AnimatedWebPWriterOptions& options = {});

		/// @brief フレームを書き込める状態かを返します。
		[[nodiscard]]
		bool isOpen() const noexcept;

		/// @brief isOpen() と同じ値を返します。
		[[nodiscard]]
		explicit operator bool() const noexcept;

		/// @brief キャンバスのサイズを返します。サイズ、枚数、時間は close() 成功後も取得できます。
		[[nodiscard]]
		Size imageSize() const noexcept;

		/// @brief 書き込んだフレーム数を返します。
		[[nodiscard]]
		size_t frameCount() const noexcept;

		/// @brief アニメーション WebP に記録した 1 周分の表示時間の合計を返します。
		[[nodiscard]]
		Duration duration() const noexcept;

		/// @anchor animated_webp_frame
		/// @brief 合成済みの 1 フレームを書き込みます。
		/// @param image キャンバスと同じサイズの画像または部分領域。書き込み後はすぐに再利用できます。
		/// @param duration 表示時間（0～16,777.215 秒）。累積時間をミリ秒単位に丸めます。
		/// @return 書き込めた場合は true。失敗すると出力を中止します。
		/// @remark 例として 60 fps には (60_Hz).period() を指定します。短い表示時間は再生環境で補正される場合があります。
		bool writeFrame(ImageView image, Duration duration);

		/// @brief 一時画像も受け取れる画像全体の書き込みです。
		/// @see @ref animated_webp_frame
		bool writeFrame(const Image& image, Duration duration);

		/// @brief フレームの画像と表示時間を書き込みます。
		/// @see @ref animated_webp_frame
		bool writeFrame(const AnimatedImageFrame& frame);

		/// @brief 1 枚以上を書き込んだアニメーション WebP の出力を確定します。
		/// @return ヘッダの更新と出力の確定に成功した場合は true
		bool close();

		/// @brief 未確定の出力を取り消し、状態を初期化します。
		void cancel() noexcept;

		/// @brief 出力を中止した原因を返します。次の open() または cancel() でリセットします。
		[[nodiscard]]
		AnimatedImageEncodeError error() const noexcept;

	private:

		class Detail;
		std::unique_ptr<Detail> pImpl;
		AnimatedImageEncodeError m_error = AnimatedImageEncodeError::None_;

		bool openImpl(FilePathView path, IWriter* writer, Size size, const AnimatedWebPWriterOptions& options);
	};
}

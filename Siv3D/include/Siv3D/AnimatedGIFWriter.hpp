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
# include "AnimatedGIFOptions.hpp"
# include "AnimatedImageFrame.hpp"

namespace s3d
{
	class IWriter;

	/// @brief アニメーション GIF を 1 フレームずつ書き出します。
	/// @remark close() の成功で出力が確定します。書き込みの失敗、再オープン、破棄は未確定の出力を取り消します。
	/// @remark 全フレームを保持せず、指定した共通パレットの探索表を再利用します。
	/// 全フレームから共通パレットを自動生成するときは GIFEncoder の一括保存を使います。
	/// @see @ref animated_gif_options
	class AnimatedGIFWriter
	{
	public:

		/// @brief 閉じた状態のライターを作成します。
		[[nodiscard]]
		AnimatedGIFWriter() noexcept;

		/// @brief ファイルへの出力を開始します。
		/// @see @ref animated_gif_open
		[[nodiscard]]
		explicit AnimatedGIFWriter(FilePathView path, Size size, const AnimatedGIFWriterOptions& options = {});

		/// @brief 借用した出力先に書き込みを開始します。
		/// @see @ref animated_gif_writer_open
		[[nodiscard]]
		explicit AnimatedGIFWriter(IWriter& writer, Size size, const AnimatedGIFWriterOptions& options = {});

		AnimatedGIFWriter(const AnimatedGIFWriter&) = delete;
		AnimatedGIFWriter& operator =(const AnimatedGIFWriter&) = delete;
		AnimatedGIFWriter(AnimatedGIFWriter&&) noexcept;
		AnimatedGIFWriter& operator =(AnimatedGIFWriter&&) noexcept;
		~AnimatedGIFWriter();

		/// @anchor animated_gif_open
		/// @brief ファイルへの出力を開始します。既存のファイルは close() で確定するまで保持します。
		/// @param path アプリが管理する通常のファイルのパス。リソース、シンボリックリンクやジャンクションを含むパスは使えません。
		/// @param size キャンバスのサイズ。Image で作成できる空でない寸法を指定します。
		/// @param options 保存設定。パレットを指定した場合はコピーします。
		/// @return 出力を開始できた場合は true
		/// @remark 必要な親ディレクトリを作成します。取り消しても親ディレクトリは残ります。
		bool open(FilePathView path, Size size, const AnimatedGIFWriterOptions& options = {});

		/// @anchor animated_gif_writer_open
		/// @brief 開いている writer の現在位置から書き込みを開始します。
		/// @param writer close() または取り消しまで借用する出力先。借用中は移動・破棄や別の書き込み、位置変更をしないでください。
		/// @return 出力を開始できた場合は true
		/// @remark writer は閉じません。途中の失敗や取り消しでも書き込まれたデータは残ります。
		/// @see @ref animated_gif_open
		bool open(IWriter& writer, Size size, const AnimatedGIFWriterOptions& options = {});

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

		/// @brief GIF に記録した 1 周分の表示時間の合計を返します。
		[[nodiscard]]
		Duration duration() const noexcept;

		/// @anchor animated_gif_frame
		/// @brief 合成済みの 1 フレームを書き込みます。
		/// @param image キャンバスと同じサイズの画像または部分領域。戻った後は再利用できます。
		/// @param duration 表示時間（0～655.35 秒）。累積時間を 10 ms 単位に丸めます。
		/// @return 書き込めた場合は true。失敗すると出力を中止します。
		/// @remark 例として 30 fps には (30_Hz).period() を指定します。短い表示時間は再生環境で補正される場合があります。
		bool writeFrame(ImageView image, Duration duration);

		/// @brief 一時画像も受け取れる画像全体の書き込みです。
		/// @see @ref animated_gif_frame
		bool writeFrame(const Image& image, Duration duration);

		/// @brief フレームの画像と表示時間を書き込みます。
		/// @see @ref animated_gif_frame
		bool writeFrame(const AnimatedImageFrame& frame);

		/// @brief 1 枚以上を書き込んだ GIF の出力を確定します。
		/// @return 終端の書き込みと確定に成功した場合は true
		bool close();

		/// @brief 未確定の出力を取り消し、状態を初期化します。
		void cancel() noexcept;

		/// @brief 出力を中止した原因を返します。次の open() または cancel() でリセットします。
		[[nodiscard]]
		AnimatedGIFEncodeError error() const noexcept;

	private:

		class Detail;
		std::unique_ptr<Detail> pImpl;
		AnimatedGIFEncodeError m_error = AnimatedGIFEncodeError::None_;

		bool openImpl(FilePathView path, IWriter* writer, Size size, const AnimatedGIFWriterOptions& options);
		bool fail(AnimatedGIFEncodeError error) noexcept;
	};
}

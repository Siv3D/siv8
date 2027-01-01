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
# include "Array.hpp"
# include "String.hpp"
# include "InputTypes.hpp"

namespace s3d
{
	class Image;
	class DynamicTexture;

	/// @brief スクリーンショットに関連する機能
	/// @remark 設定されたショートカットキーでも、スクリーンショットを自動命名して保存します。
	namespace ScreenCapture
	{
		////////////////////////////////////////////////////////////////
		//
		//	GetScreenshotDirectory
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在設定されている、スクリーンショットの保存先のディレクトリを取得します。
		/// @remark 既定値は OS のピクチャフォルダ内の `Screenshot/` です。
		/// @return 保存先の絶対パス（末尾は `/`）。既定のピクチャフォルダを取得できず、保存先も設定されていない場合は空の文字列
		[[nodiscard]]
		FilePath GetScreenshotDirectory();

		////////////////////////////////////////////////////////////////
		//
		//	SetScreenshotDirectory
		//
		////////////////////////////////////////////////////////////////

		/// @brief スクリーンショットの保存先のディレクトリを変更します。
		/// @param path 新しい保存先のディレクトリ。末尾の区切り文字は省略できます。空のパス、NUL を含むパス、リソースパスは指定できません。
		/// @remark 相対パスは呼び出し時に `FileSystem::FullPath()` で解決します。存在しないディレクトリは保存時に作成します。
		/// @remark `SaveCurrentFrame()` とショートカットキーに適用します。予約済みの保存先や `SaveCurrentFrameTo()` には影響しません。
		/// @remark 指定できないパスを渡した場合や絶対パスを取得できない場合は、ログに記録して設定を維持します。
		void SetScreenshotDirectory(FilePathView path);

		////////////////////////////////////////////////////////////////
		//
		//	SaveCurrentFrame
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在のフレームを、自動命名した PNG ファイルとして保存予約します。
		/// @remark 呼び出し時の日時から `yyyyMMdd-HHmmss-SSS.png` 形式で命名し、設定された保存ディレクトリに保存します。
		/// @remark 保存のタイミングと失敗時の扱いは、ファイル名を指定するオーバーロードと同じです。
		void SaveCurrentFrame();

		/// @brief 現在のフレームを、設定された保存ディレクトリ内のファイルへ保存予約します。
		/// @param fileName ファイル名（例: `U"boss-clear.png"`）。空、`.`、`..`、および `/`・`\\`・`:`・NUL を含む名前は受け付けません。
		/// @remark 保存先は呼び出し時に確定し、次の `System::Update()` で保存します。同名のファイルは上書きし、画像形式は拡張子で決まります。
		/// @remark 不正な名前や保存先を解決できない要求はログに記録して無視します。画像取得やファイル保存の失敗もログに記録します。
		void SaveCurrentFrame(FilePathView fileName);

		////////////////////////////////////////////////////////////////
		//
		//	SaveCurrentFrameTo
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在のフレームを、指定したパスのファイルへ保存予約します。
		/// @param path 保存先の相対パスまたは絶対パス。空のパスや NUL を含むパスは指定できません。
		/// @remark 設定されたスクリーンショット保存ディレクトリは使いません。呼び出し時に `FileSystem::FullPath()` で保存先を確定します。
		/// @remark 次の `System::Update()` で保存します。親ディレクトリは必要に応じて作成し、同名のファイルは上書きします。画像形式は拡張子で決まります。
		/// @remark 指定できないパスを渡した場合や保存先を解決できない場合は、ログに記録して要求を無視します。画像取得やファイル保存の失敗もログに記録します。
		void SaveCurrentFrameTo(FilePathView path);

		////////////////////////////////////////////////////////////////
		//
		//	RequestCurrentFrame
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在のフレームのスクリーンショットを、次の `System::Update()` でメモリ上に保存します。
		/// @remark 保存されたスクリーンショットは、`ScreenCapture::GetFrame()` を通して取得できます。
		void RequestCurrentFrame();

		////////////////////////////////////////////////////////////////
		//
		//	HasNewFrame
		//
		////////////////////////////////////////////////////////////////

		/// @brief スクリーンショットが新しく取得されたかを返します。
		/// @remark 保存要求やショートカットキーによる取得も含みます。ファイル保存の成否には影響されません。
		/// @return 直近の `System::Update()` でメモリへの取得に成功した場合は true、それ以外は false
		[[nodiscard]]
		bool HasNewFrame();

		////////////////////////////////////////////////////////////////
		//
		//	GetFrame
		//
		////////////////////////////////////////////////////////////////

		/// @brief メモリ上に保持しているスクリーンショットを取得します。
		/// @remark `HasNewFrame()` が false でも前回の画像が残っていることがあります。
		/// 次の取得で参照先の内容が変わるため、画像を残すには `GetFrame(Image&)` でコピーします。
		/// @return 保持している画像への参照。画像がない場合は空の画像への参照
		[[nodiscard]]
		const Image& GetFrame();

		/// @brief `GetFrame()` が返す画像をコピーします。
		/// @param image コピー先。保持している画像がない場合は空になります。
		/// @return コピー後の `image` が空でなければ true、空なら false
		bool GetFrame(Image& image);

		/// @brief `GetFrame()` が返す画像を動的テクスチャに書き込みます。
		/// @param texture 書き込み先。空の場合は新しく作成します。既存のテクスチャには画像と同じサイズと対応する形式が必要です。
		/// @return テクスチャの作成または更新に成功した場合は true、それ以外は false
		/// @see DynamicTexture::fill(const Image&)
		bool GetFrame(DynamicTexture& texture);

		////////////////////////////////////////////////////////////////
		//
		//	SetShortcutKeys
		//
		////////////////////////////////////////////////////////////////

		/// @brief スクリーンショットのショートカットキーを設定します。
		/// @remark デフォルトでは `{ KeyPrintScreen, KeyF12 }` です。
		/// @param screenshotShortcutKeys スクリーンショットのショートカットキー
		void SetShortcutKeys(const Array<InputGroup>& screenshotShortcutKeys);

		////////////////////////////////////////////////////////////////
		//
		//	GetShortcutKeys
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在設定されているスクリーンショットのショートカットキーを取得します。
		/// @return スクリーンショットのショートカットキー
		[[nodiscard]]
		const Array<InputGroup>& GetShortcutKeys() noexcept;
	}
}

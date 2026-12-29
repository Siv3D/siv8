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
# include "MessageBox.hpp"
# include "FileDialogFilter.hpp"
# include "OpenFileDialogOptions.hpp"
# include "SaveFileDialogOptions.hpp"
# include "SelectFolderDialogOptions.hpp"
# include "Image.hpp"
# include "Texture.hpp"
# include "Wave.hpp"
//# include "Audio.hpp"

namespace s3d
{
	namespace Dialog
	{
		////////////////////////////////////////////////////////////////
		//
		//	OpenFile, OpenFiles
		//
		////////////////////////////////////////////////////////////////

		/// @brief ファイル選択ダイアログを表示します。
		/// @param options ダイアログのオプション
		/// @return ユーザーが選択したファイルのパス。選択されなかった場合は none
		[[nodiscard]]
		Optional<FilePath> OpenFile(const OpenFileDialogOptions& options = {});

		/// @brief 複数選択できるファイル選択ダイアログを表示します。
		/// @param options ダイアログのオプション
		/// @return ユーザーが選択したファイルのパスの配列。選択されなかった場合は空の配列
		[[nodiscard]]
		Array<FilePath> OpenFiles(const OpenFileDialogOptions& options = {});

		////////////////////////////////////////////////////////////////
		//
		//	SaveFile
		//
		////////////////////////////////////////////////////////////////

		/// @brief ファイルの保存先をダイアログで選択します。ファイルへの書き込みは呼び出し側で行います。
		/// @param options ダイアログのオプション
		/// @return ユーザーが選択したファイルのパス。選択されなかった場合は none
		[[nodiscard]]
		Optional<FilePath> SaveFile(const SaveFileDialogOptions& options = {});

		////////////////////////////////////////////////////////////////
		//
		//	SelectFolder
		//
		////////////////////////////////////////////////////////////////

		/// @brief フォルダ選択ダイアログを表示します。
		/// @param options ダイアログのオプション
		/// @return ユーザーが選択したフォルダのパス。選択されなかった場合は none
		[[nodiscard]]
		Optional<FilePath> SelectFolder(const SelectFolderDialogOptions& options = {});

		////////////////////////////////////////////////////////////////
		//
		//	OpenImage
		//
		////////////////////////////////////////////////////////////////
		
		[[nodiscard]]
		Image OpenImage(const OpenFileDialogOptions& options = {});

		[[nodiscard]]
		Image OpenImage(PremultiplyAlpha premultiplyAlpha, const OpenFileDialogOptions& options = {});

		////////////////////////////////////////////////////////////////
		//
		//	OpenTexture
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		Texture OpenTexture(const OpenFileDialogOptions& options = {});

		[[nodiscard]]
		Texture OpenTexture(TextureDesc textureDesc, const OpenFileDialogOptions& options = {});

		////////////////////////////////////////////////////////////////
		//
		//	OpenWave
		//
		////////////////////////////////////////////////////////////////
		
		/// @brief ダイアログで選択した音声ファイルを読み込みます。
		/// @param options フィルタが空の場合、登録済みのデコーダに対応する拡張子を使います。
		/// @return 読み込んだ波形。キャンセル時や読み込み失敗時は空の波形
		[[nodiscard]]
		Wave OpenWave(const OpenFileDialogOptions& options = {});

		////////////////////////////////////////////////////////////////
		//
		//	OpenAudio
		//
		////////////////////////////////////////////////////////////////

		////////////////////////////////////////////////////////////////
		//
		//	SaveImage
		//
		////////////////////////////////////////////////////////////////
	
		/// @brief 画像の保存先をダイアログで選択します。ファイルへの書き込みは呼び出し側で行います。
		/// @param options ダイアログのオプション。フィルタは画像用のものに置き換えます。
		/// @return 選択したパス。キャンセル時は none
		[[nodiscard]]
		Optional<FilePath> SaveImage(const SaveFileDialogOptions& options = {});

		////////////////////////////////////////////////////////////////
		//
		//	SaveWave
		//
		////////////////////////////////////////////////////////////////

		/// @brief 音声の保存先をダイアログで選択します。ファイルへの書き込みは呼び出し側で行います。
		/// @param options フィルタが空の場合、登録済みのエンコーダに対応する拡張子を使います。
		/// @return 選択したパス。キャンセル時は none
		[[nodiscard]]
		Optional<FilePath> SaveWave(const SaveFileDialogOptions& options = {});
	}
}

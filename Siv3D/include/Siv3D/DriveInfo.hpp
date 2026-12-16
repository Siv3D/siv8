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
# include "DriveType.hpp"
# include "Optional.hpp"
# include "String.hpp"
# include "Array.hpp"

namespace s3d
{		
	////////////////////////////////////////////////////////////////
	//
	//	DriveInfo
	//
	////////////////////////////////////////////////////////////////

	/// @brief ドライブの情報
	struct DriveInfo
	{
		/// @brief ルートパス（マウントポイント）
		String rootPath;

		/// @brief デバイスパス（Windows では空の場合あり）
		String devicePath;

		/// @brief ボリューム名
		String volumeName;

		/// @brief ボリュームの一意識別子（シリアルナンバーや UUID など）
		String volumeID;

		/// @brief ファイルシステム名（例: NTFS, APFS, ext4）
		String fileSystem;

		/// @brief ドライブの種類
		DriveType driveType = DriveType::Unknown;

		/// @brief 利用可能な空き容量（バイト）
		uint64 availableSpaceBytes = 0;

		/// @brief ファイルシステムの総空き容量（バイト）
		uint64 freeSpaceBytes = 0;

		/// @brief 総容量（バイト）
		uint64 totalSizeBytes = 0;

		/// @brief 読み取り専用であるか
		bool isReadOnly = false;

		/// @brief 大文字と小文字を区別するか
		bool isCaseSensitive = false;

		/// @brief システムドライブであるか
		bool isSystem = false;

		/// @brief SSD（ソリッドステート）であるか。判定できない場合は none
		Optional<bool> isSSD = none;
	};

	namespace System
	{		
		////////////////////////////////////////////////////////////////
		//
		//	EnumerateDrives
		//
		////////////////////////////////////////////////////////////////

		/// @brief ドライブの情報を列挙します。
		/// @return ドライブの情報の配列
		[[nodiscard]]
		Array<DriveInfo> EnumerateDrives();
	}
}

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
# include "P2ID.hpp"

namespace s3d
{
	/// @brief 判定や通知の対象となった形状の情報
	struct P2ShapeInfo
	{
		/// @brief 物体の ID
		P2BodyID body{};

		/// @brief 物体を構成する部品の ID
		P2ShapeID shape{};

		/// @brief 部品内の子形状の番号（0 から）
		uint32 child = 0;

		/// @brief 部品に設定したタグ
		uint64 tag = 0;
	};
}

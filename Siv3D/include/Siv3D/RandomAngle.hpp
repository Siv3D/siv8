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
# include "Random.hpp"
# include "Duration.hpp"
# include "MathConstants.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	RandomAngle
	//
	////////////////////////////////////////////////////////////////
	
	/// @brief 角度を 1 周の範囲から一様に選びます。
	/// @return 0 以上 2π 未満の角度（ラジアン）
	/// @remark 現在のスレッドの既定の乱数エンジンを使います。
	[[nodiscard]]
	double RandomAngle() noexcept;

	/// @brief 角度を 1 周の範囲から一様に選びます。
	/// @param urbg 使用する乱数エンジン
	/// @return 0 以上 2π 未満の角度（ラジアン）
	[[nodiscard]]
	double RandomAngle(Concept::UniformRandomBitGenerator auto&& urbg) noexcept;
}

# include "detail/RandomAngle.ipp"

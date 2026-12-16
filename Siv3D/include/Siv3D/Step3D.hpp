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
# include <ranges>
# include "MinMax.hpp"
# include "PointsAndVectors.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	step
	//
	////////////////////////////////////////////////////////////////

	/// @brief 原点から X、Y、Z の順に繰り上がる 3 次元の整数座標を列挙します。
	/// @param n 各軸の回数。1 軸でも 0 以下なら空の範囲になります。
	/// @return 各座標を Point3D として取得できる範囲
	[[nodiscard]]
	constexpr auto step(Size3D n) noexcept;

	/// @brief 指定した座標から 1 ずつ進む 3 次元の範囲を返します。
	/// @param start 開始座標
	/// @param n step(Size3D) と同じ各軸の回数
	/// @pre 列挙する座標が int32 の範囲に収まること。
	[[nodiscard]]
	constexpr auto step(Point3D start, Size3D n) noexcept;

	/// @brief 各軸の増分を指定して 3 次元の範囲を返します。
	/// @param start 開始座標
	/// @param n step(Size3D) と同じ各軸の回数
	/// @param stride 各軸の増分。負の値や 0 も指定できます。
	/// @pre 列挙する座標が int32 の範囲に収まること。
	[[nodiscard]]
	constexpr auto step(Point3D start, Size3D n, Size3D stride) noexcept;

	////////////////////////////////////////////////////////////////
	//
	//	step_backward
	//
	////////////////////////////////////////////////////////////////

	/// @brief step(n) の座標を逆順に列挙する範囲を返します。
	/// @param n step(Size3D) と同じ各軸の回数
	[[nodiscard]]
	constexpr auto step_backward(Size3D n) noexcept;
}

# include "detail/Step3D.ipp"

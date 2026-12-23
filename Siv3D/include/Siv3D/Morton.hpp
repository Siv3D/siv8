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
# include "PointsAndVectors.hpp"

namespace s3d
{
	/// @brief 32-bit にエンコードされたモートン順序
	using Morton32 = uint32;

	/// @brief 64-bit にエンコードされたモートン順序
	using Morton64 = uint64;

	/// @brief 各座標のビットを下位から x, y（3D は x, y, z）の順に交互に並べます。
	/// @remark 2D は各軸の下位 16 または 32 ビットを使います。3D は 32 ビット版で x, y, z の下位 11, 11, 10 ビット、64 ビット版で 22, 21, 21 ビットを使います。
	/// @remark 負の座標も同じビット配置で、範囲外の上位ビットは切り捨てます。復号結果は各軸が 32 ビットのときだけ負になることがあります。
	namespace Morton
	{
		/// @brief 2D 座標を 32-bit のモートン順序にエンコードして返します。
		/// @param x X 座標
		/// @param y Y 座標
		/// @return モートン順序
		[[nodiscard]]
		constexpr Morton32 Encode2D32(uint16 x, uint16 y) noexcept;

		/// @brief 2D 座標を 64-bit のモートン順序にエンコードして返します。
		/// @param x X 座標
		/// @param y Y 座標
		/// @return モートン順序
		[[nodiscard]]
		constexpr Morton64 Encode2D64(uint32 x, uint32 y) noexcept;

		/// @brief 2D 座標を 32-bit のモートン順序にエンコードして返します。
		/// @param pos 座標
		/// @return モートン順序
		[[nodiscard]]
		constexpr Morton32 Encode2D32(Point pos) noexcept;

		/// @brief 2D 座標を 64-bit のモートン順序にエンコードして返します。
		/// @param pos 座標
		/// @return モートン順序
		[[nodiscard]]
		constexpr Morton64 Encode2D64(Point pos) noexcept;

		/// @brief 32-bit のモートン順序を 2D 座標にデコードして返します。
		/// @param morton モートン順序
		/// @return 2D 座標
		[[nodiscard]]
		constexpr Point Decode2D32(Morton32 morton) noexcept;

		/// @brief 64-bit のモートン順序を 2D 座標にデコードして返します。
		/// @param morton モートン順序
		/// @return 2D 座標
		[[nodiscard]]
		constexpr Point Decode2D64(Morton64 morton) noexcept;

		/// @brief 3D 座標を 32-bit のモートン順序にエンコードして返します。
		/// @param x X 座標
		/// @param y Y 座標
		/// @param z Z 座標
		/// @return モートン順序
		[[nodiscard]]
		constexpr Morton32 Encode3D32(uint16 x, uint16 y, uint16 z) noexcept;

		/// @brief 3D 座標を 64-bit のモートン順序にエンコードして返します。
		/// @param x X 座標
		/// @param y Y 座標
		/// @param z Z 座標
		/// @return モートン順序
		[[nodiscard]]
		constexpr Morton64 Encode3D64(uint32 x, uint32 y, uint32 z) noexcept;

		/// @brief 3D 座標を 32-bit のモートン順序にエンコードして返します。
		/// @param pos 座標
		/// @return モートン順序
		[[nodiscard]]
		constexpr Morton32 Encode3D32(Point3D pos) noexcept;

		/// @brief 3D 座標を 64-bit のモートン順序にエンコードして返します。
		/// @param pos 座標
		/// @return モートン順序
		[[nodiscard]]
		constexpr Morton64 Encode3D64(Point3D pos) noexcept;

		/// @brief 32-bit のモートン順序を 3D 座標にデコードして返します。
		/// @param morton モートン順序
		/// @return 3D 座標
		[[nodiscard]]
		constexpr Point3D Decode3D32(Morton32 morton) noexcept;

		/// @brief 64-bit のモートン順序を 3D 座標にデコードして返します。
		/// @param morton モートン順序
		/// @return 3D 座標
		[[nodiscard]]
		constexpr Point3D Decode3D64(Morton64 morton) noexcept;
	}
}

# include "detail/Morton.ipp"

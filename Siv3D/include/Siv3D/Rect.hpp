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
# include "YesNo.hpp"
# include "Geometry2D/Geometry2DConcepts.hpp"
# include "PointsAndVectors.hpp"
# include "Colors.hpp"
# include "Brush2D.hpp"
# include "PredefinedNamedParameter.hpp"
# include "RectangularDashStyle.hpp"

namespace s3d
{
	struct RectF;
	enum class LinePattern : uint8;
	class Texture;
	struct TextureRegion;
	struct TexturedQuad;

	////////////////////////////////////////////////////////////////
	//
	//	Rect
	//
	////////////////////////////////////////////////////////////////

	/// @brief 長方形 (成分が int32 型)
	/// @remark
	///
	///  pos, tl()    top()     tr()
	///        +-----------------+
	///        |                 |
	/// left() |                 | right()
	///		   |                 |
	///        +-----------------+
	///       bl()   bottom()   br() 
	/// 
	struct Rect
	{
		/// @brief 長方形の座標を表現する型
		using position_type = Point;

		/// @brief 長方形のサイズを表現する型
		using size_type		= Size;

		/// @brief 長方形の座標やサイズの成分の型
		using value_type	= size_type::value_type;

	SIV3D_DISABLE_MSVC_WARNINGS_PUSH(4201)

		union
		{
			/// @brief 長方形の左上の点の位置
			position_type pos;

			struct
			{
				/// @brief 長方形の左上の点の X 座標
				value_type x;

				/// @brief 長方形の左上の点の Y 座標
				value_type y;
			};
		};

		union
		{
			/// @brief 長方形のサイズ
			size_type size;

			struct
			{
				/// @brief 長方形の幅
				/// @remark この値が負の時の挙動は未規定です。
				value_type w;

				/// @brief 長方形の高さ
				/// @remark この値が負の時の挙動は未規定です。
				value_type h;
			};
		};

	SIV3D_DISABLE_MSVC_WARNINGS_POP()

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デフォルトコンストラクタ
		[[nodiscard]]
		Rect() = default;

		/// @brief 長方形を作成します。
		/// @param _size 長方形の幅と高さ
		[[nodiscard]]
		explicit constexpr Rect(value_type _size) noexcept;

		/// @brief 長方形を作成します。
		/// @param _size 長方形の幅と高さ
		[[nodiscard]]
		explicit constexpr Rect(Concept::Integral auto _size) noexcept;

		/// @brief 長方形を作成します。
		/// @param _w 長方形の幅
		/// @param _h 長方形の高さ
		[[nodiscard]]
		constexpr Rect(value_type _w, value_type _h) noexcept;

		/// @brief 長方形を作成します。
		/// @param _w 長方形の幅
		/// @param _h 長方形の高さ
		[[nodiscard]]
		explicit constexpr Rect(Concept::Integral auto _w, Concept::Integral auto _h) noexcept;

		/// @brief 長方形を作成します。
		/// @param _size 長方形の幅と高さ
		[[nodiscard]]
		explicit constexpr Rect(size_type _size) noexcept;

		/// @brief 長方形を作成します。
		/// @param _x 長方形の左上の点の X 座標
		/// @param _y 長方形の左上の点の Y 座標
		/// @param _size 長方形の幅と高さ
		[[nodiscard]]
		constexpr Rect(value_type _x, value_type _y, value_type _size) noexcept;

		/// @brief 長方形を作成します。
		/// @param _x 長方形の左上の点の X 座標
		/// @param _y 長方形の左上の点の Y 座標
		/// @param _size 長方形の幅と高さ
		[[nodiscard]]
		constexpr Rect(Concept::Integral auto _x, Concept::Integral auto _y, Concept::Integral auto _size) noexcept;

		/// @brief 長方形を作成します。
		/// @param _x 長方形の左上の点の X 座標
		/// @param _y 長方形の左上の点の Y 座標
		/// @param _w 長方形の幅
		/// @param _h 	長方形の高さ
		[[nodiscard]]
		constexpr Rect(value_type _x, value_type _y, value_type _w, value_type _h) noexcept;

		/// @brief 長方形を作成します。
		/// @param _x 長方形の左上の点の X 座標
		/// @param _y 長方形の左上の点の Y 座標
		/// @param _w 長方形の幅
		/// @param _h 	長方形の高さ
		[[nodiscard]]
		constexpr Rect(Concept::Integral auto _x, Concept::Integral auto _y, Concept::Integral auto _w, Concept::Integral auto _h) noexcept;

		/// @brief 長方形を作成します。
		/// @param _x 長方形の左上の点の X 座標
		/// @param _y 長方形の左上の点の Y 座標
		/// @param _size 長方形の幅と高さ
		[[nodiscard]]
		constexpr Rect(value_type _x, value_type _y, size_type _size) noexcept;

		/// @brief 長方形を作成します。
		/// @param _x 長方形の左上の点の X 座標
		/// @param _y 長方形の左上の点の Y 座標
		/// @param _size 長方形の幅と高さ
		[[nodiscard]]
		constexpr Rect(Concept::Integral auto _x, Concept::Integral auto _y, size_type _size) noexcept;

		/// @brief 長方形を作成します。
		/// @param _pos 長方形の左上の点の座標
		/// @param _size 長方形の幅と高さ
		[[nodiscard]]
		constexpr Rect(position_type _pos, value_type _size) noexcept;

		/// @brief 長方形を作成します。
		/// @param _pos 長方形の左上の点の座標
		/// @param _size 長方形の幅と高さ
		[[nodiscard]]
		constexpr Rect(position_type _pos, Concept::Integral auto _size) noexcept;

		/// @brief 長方形を作成します。
		/// @param _pos 長方形の左上の点の座標
		/// @param _w 長方形の幅
		/// @param _h 長方形の高さ
		[[nodiscard]]
		constexpr Rect(position_type _pos, value_type _w, value_type _h) noexcept;

		/// @brief 長方形を作成します。
		/// @param _pos 長方形の左上の点の座標
		/// @param _w 長方形の幅
		/// @param _h 長方形の高さ
		[[nodiscard]]
		constexpr Rect(position_type _pos, Concept::Integral auto _w, Concept::Integral auto _h) noexcept;

		/// @brief 長方形を作成します。
		/// @param _pos 長方形の左上の点の座標
		/// @param _size 長方形の幅と高さ
		[[nodiscard]]
		constexpr Rect(position_type _pos, size_type _size) noexcept;

		/// @brief 長方形を作成します。
		/// @param _center 中心座標
		/// @param _size 長方形の幅と高さ
		[[nodiscard]]
		constexpr Rect(Arg::center_<position_type> _center, value_type _size) noexcept;

		/// @brief 長方形を作成します。
		/// @param _center 中心座標
		/// @param _size 長方形の幅と高さ
		[[nodiscard]]
		constexpr Rect(Arg::center_<position_type> _center, Concept::Integral auto _size) noexcept;

		/// @brief 長方形を作成します。
		/// @param _center 中心座標
		/// @param _w 長方形の幅
		/// @param _h 長方形の高さ
		[[nodiscard]]
		constexpr Rect(Arg::center_<position_type> _center, value_type _w, value_type _h) noexcept;

		/// @brief 長方形を作成します。
		/// @param _center 中心座標
		/// @param _w 長方形の幅
		/// @param _h 長方形の高さ
		[[nodiscard]]
		constexpr Rect(Arg::center_<position_type> _center, Concept::Integral auto _w, Concept::Integral auto _h) noexcept;

		/// @brief 長方形を作成します。
		/// @param _center 中心座標
		/// @param _size 長方形の幅と高さ
		[[nodiscard]]
		constexpr Rect(Arg::center_<position_type> _center, size_type _size) noexcept;

		/// @brief 指定したアンカーを基準に長方形を作成します。
		/// @param anchor アンカーの種類
		/// @param _x アンカーの X 座標
		/// @param _y アンカーの Y 座標
		/// @param _size 長方形の幅と高さ
		[[nodiscard]]
		constexpr Rect(Anchor anchor, value_type _x, value_type _y, value_type _size) noexcept;

		/// @brief 指定したアンカーを基準に長方形を作成します。
		/// @param anchor アンカーの種類
		/// @param _x アンカーの X 座標
		/// @param _y アンカーの Y 座標
		/// @param _size 長方形の幅と高さ
		[[nodiscard]]
		constexpr Rect(Anchor anchor, value_type _x, value_type _y, Concept::Integral auto _size) noexcept;

		/// @brief 指定したアンカーを基準に長方形を作成します。
		/// @param anchor アンカーの種類
		/// @param _x アンカーの X 座標
		/// @param _y アンカーの Y 座標
		/// @param _w 長方形の幅
		/// @param _h 長方形の高さ
		[[nodiscard]]
		constexpr Rect(Anchor anchor, value_type _x, value_type _y, value_type _w, value_type _h) noexcept;

		/// @brief 指定したアンカーを基準に長方形を作成します。
		/// @param anchor アンカーの種類
		/// @param _x アンカーの X 座標
		/// @param _y アンカーの Y 座標
		/// @param _w 長方形の幅
		/// @param _h 長方形の高さ
		[[nodiscard]]
		constexpr Rect(Anchor anchor, value_type _x, value_type _y, Concept::Integral auto _w, Concept::Integral auto _h) noexcept;

		/// @brief 指定したアンカーを基準に長方形を作成します。
		/// @param anchor アンカーの種類
		/// @param _x アンカーの X 座標
		/// @param _y アンカーの Y 座標
		/// @param _size 長方形の幅と高さ
		[[nodiscard]]
		constexpr Rect(Anchor anchor, value_type _x, value_type _y, size_type _size) noexcept;

		/// @brief 指定したアンカーを基準に長方形を作成します。
		/// @param anchor アンカーの種類
		/// @param _x アンカーの X 座標
		/// @param _y アンカーの Y 座標
		/// @param _size 長方形の幅と高さ
		[[nodiscard]]
		constexpr Rect(Anchor anchor, Concept::Integral auto _x, Concept::Integral auto _y, value_type _size) noexcept;

		/// @brief 指定したアンカーを基準に長方形を作成します。
		/// @param anchor アンカーの種類
		/// @param _x アンカーの X 座標
		/// @param _y アンカーの Y 座標
		/// @param _size 長方形の幅と高さ
		[[nodiscard]]
		constexpr Rect(Anchor anchor, Concept::Integral auto _x, Concept::Integral auto _y, Concept::Integral auto _size) noexcept;

		/// @brief 指定したアンカーを基準に長方形を作成します。
		/// @param anchor アンカーの種類
		/// @param _x アンカーの X 座標
		/// @param _y アンカーの Y 座標
		/// @param _w 長方形の幅
		/// @param _h 長方形の高さ
		[[nodiscard]]
		constexpr Rect(Anchor anchor, Concept::Integral auto _x, Concept::Integral auto _y, value_type _w, value_type _h) noexcept;

		/// @brief 指定したアンカーを基準に長方形を作成します。
		/// @param anchor アンカーの種類
		/// @param _x アンカーの X 座標
		/// @param _y アンカーの Y 座標
		/// @param _w 長方形の幅
		/// @param _h 長方形の高さ
		[[nodiscard]]
		constexpr Rect(Anchor anchor, Concept::Integral auto _x, Concept::Integral auto _y, Concept::Integral auto _w, Concept::Integral auto _h) noexcept;

		/// @brief 指定したアンカーを基準に長方形を作成します。
		/// @param anchor アンカーの種類
		/// @param _x アンカーの X 座標
		/// @param _y アンカーの Y 座標
		/// @param _size 長方形の幅と高さ
		[[nodiscard]]
		constexpr Rect(Anchor anchor, Concept::Integral auto _x, Concept::Integral auto _y, size_type _size) noexcept;

		/// @brief 指定したアンカーを基準に長方形を作成します。
		/// @param anchor アンカーの種類
		/// @param _pos アンカーの座標
		/// @param _size 長方形の幅と高さ
		[[nodiscard]]
		constexpr Rect(Anchor anchor, position_type _pos, value_type _size) noexcept;

		/// @brief 指定したアンカーを基準に長方形を作成します。
		/// @param anchor アンカーの種類
		/// @param _pos アンカーの座標
		/// @param _size 長方形の幅と高さ
		[[nodiscard]]
		constexpr Rect(Anchor anchor, position_type _pos, Concept::Integral auto _size) noexcept;

		/// @brief 指定したアンカーを基準に長方形を作成します。
		/// @param anchor アンカーの種類
		/// @param _pos アンカーの座標
		/// @param _w 長方形の幅
		/// @param _h 長方形の高さ
		[[nodiscard]]
		constexpr Rect(Anchor anchor, position_type _pos, value_type _w, value_type _h) noexcept;

		/// @brief 指定したアンカーを基準に長方形を作成します。
		/// @param anchor アンカーの種類
		/// @param _pos アンカーの座標
		/// @param _w 長方形の幅
		/// @param _h 長方形の高さ
		[[nodiscard]]
		constexpr Rect(Anchor anchor, position_type _pos, Concept::Integral auto _w, Concept::Integral auto _h) noexcept;

		/// @brief 指定したアンカーを基準に長方形を作成します。
		/// @param anchor アンカーの種類
		/// @param _pos アンカーの座標
		/// @param _size 長方形の幅と高さ
		[[nodiscard]]
		constexpr Rect(Anchor anchor, position_type _pos, size_type _size) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator ==
		//
		////////////////////////////////////////////////////////////////

		/// @brief 2 つの Rect が等しいかを返します。
		/// @param lhs 一方の Rect
		/// @param rhs もう一方の Rect
		/// @return 2 つの Rect が等しい場合 true, それ以外の場合は false
		[[nodiscard]]
		friend constexpr bool operator ==(const Rect& lhs, const Rect& rhs) noexcept
		{
			return ((lhs.pos == rhs.pos)
				&& (lhs.size == rhs.size));
		}

		////////////////////////////////////////////////////////////////
		//
		//	withX
		//
		////////////////////////////////////////////////////////////////

		/// @brief X 座標を変更した新しい長方形を返します。
		/// @param _x 新しい X 座標
		/// @return X 座標を変更した新しい長方形
		[[nodiscard]]
		constexpr Rect withX(Concept::Integral auto _x) const noexcept;

		/// @brief X 座標を変更した新しい長方形を返します。
		/// @param _x 新しい X 座標
		/// @return X 座標を変更した新しい長方形
		[[nodiscard]]
		constexpr RectF withX(Concept::FloatingPoint auto _x) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withY
		//
		////////////////////////////////////////////////////////////////

		/// @brief Y 座標を変更した新しい長方形を返します。
		/// @param _y 新しい Y 座標
		/// @return Y 座標を変更した新しい長方形
		[[nodiscard]]
		constexpr Rect withY(Concept::Integral auto _y) const noexcept;

		/// @brief Y 座標を変更した新しい長方形を返します。
		/// @param _y 新しい Y 座標
		/// @return Y 座標を変更した新しい長方形
		[[nodiscard]]
		constexpr RectF withY(Concept::FloatingPoint auto _y) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withPos
		//
		////////////////////////////////////////////////////////////////

		/// @brief 左上の座標を変更した新しい長方形を返します。
		/// @param _x 新しい左上の X 座標
		/// @param _y 新しい左上の Y 座標
		/// @return 左上の座標を変更した新しい長方形
		[[nodiscard]]
		constexpr Rect withPos(Concept::Integral auto _x, Concept::Integral auto _y) const noexcept;

		/// @brief 左上の座標を変更した新しい長方形を返します。
		/// @param _x 新しい左上の X 座標
		/// @param _y 新しい左上の Y 座標
		/// @return 左上の座標を変更した新しい長方形
		[[nodiscard]]
		constexpr RectF withPos(Concept::Arithmetic auto _x, Concept::Arithmetic auto _y) const noexcept;

		/// @brief 左上の座標を変更した新しい長方形を返します。
		/// @param _pos 新しい左上の座標
		/// @return 左上の座標を変更した新しい長方形
		[[nodiscard]]
		constexpr Rect withPos(position_type _pos) const noexcept;

		/// @brief 左上の座標を変更した新しい長方形を返します。
		/// @param _pos 新しい左上の座標
		/// @return 左上の座標を変更した新しい長方形
		[[nodiscard]]
		constexpr RectF withPos(Vec2 _pos) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withW
		//
		////////////////////////////////////////////////////////////////

		/// @brief 幅を変更した新しい長方形を返します。
		/// @param _w 新しい幅
		/// @return 幅を変更した新しい長方形
		[[nodiscard]]
		constexpr Rect withW(Concept::Integral auto _w) const noexcept;

		/// @brief 幅を変更した新しい長方形を返します。
		/// @param _w 新しい幅
		/// @return 幅を変更した新しい長方形
		[[nodiscard]]
		constexpr RectF withW(Concept::FloatingPoint auto _w) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withH
		//
		////////////////////////////////////////////////////////////////

		/// @brief 高さを変更した新しい長方形を返します。
		/// @param _h 新しい高さ
		/// @return 高さを変更した新しい長方形
		[[nodiscard]]
		constexpr Rect withH(Concept::Integral auto _h) const noexcept;

		/// @brief 高さを変更した新しい長方形を返します。
		/// @param _h 新しい高さ
		/// @return 高さを変更した新しい長方形
		[[nodiscard]]
		constexpr RectF withH(Concept::FloatingPoint auto _h) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withSize
		//
		////////////////////////////////////////////////////////////////

		/// @brief サイズを変更した新しい長方形を返します。
		/// @param _w 新しい幅
		/// @param _h 新しい高さ
		/// @return サイズを変更した新しい長方形
		[[nodiscard]]
		constexpr Rect withSize(Concept::Integral auto _w, Concept::Integral auto _h) const noexcept;

		/// @brief サイズを変更した新しい長方形を返します。
		/// @param _w 新しい幅
		/// @param _h 新しい高さ
		/// @return サイズを変更した新しい長方形
		[[nodiscard]]
		constexpr RectF withSize(Concept::Arithmetic auto _w, Concept::Arithmetic auto _h) const noexcept;

		/// @brief サイズを変更した新しい長方形を返します。
		/// @param _size 新しいサイズ
		/// @return サイズを変更した新しい長方形
		[[nodiscard]]
		constexpr Rect withSize(size_type _size) const noexcept;

		/// @brief サイズを変更した新しい長方形を返します。
		/// @param _size 新しいサイズ
		/// @return サイズを変更した新しい長方形
		[[nodiscard]]
		constexpr RectF withSize(SizeF _size) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withCenter
		//
		////////////////////////////////////////////////////////////////

		/// @brief 中心座標を変更した新しい長方形を返します。
		/// @param _cx 新しい中心の X 座標
		/// @param _cy 新しい中心の Y 座標
		/// @return 中心座標を変更した新しい長方形
		[[nodiscard]]
		constexpr Rect withCenter(Concept::Integral auto _cx, Concept::Integral auto _cy) const noexcept;

		/// @brief 中心座標を変更した新しい長方形を返します。
		/// @param _cx 新しい中心の X 座標
		/// @param _cy 新しい中心の Y 座標
		/// @return 中心座標を変更した新しい長方形
		[[nodiscard]]
		constexpr RectF withCenter(Concept::Arithmetic auto _cx, Concept::Arithmetic auto _cy) const noexcept;

		/// @brief 中心座標を変更した新しい長方形を返します。
		/// @param _center 新しい中心座標
		/// @return 中心座標を変更した新しい長方形
		[[nodiscard]]
		constexpr Rect withCenter(position_type _center) const noexcept;

		/// @brief 中心座標を変更した新しい長方形を返します。
		/// @param _center 新しい中心座標
		/// @return 中心座標を変更した新しい長方形
		[[nodiscard]]
		constexpr RectF withCenter(Vec2 _center) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setPos
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形の左上の点の座標を変更します。
		/// @param _x 新しい左上の X 座標
		/// @param _y 新しい左上の Y 座標
		/// @return *this
		constexpr Rect& setPos(value_type _x, value_type _y) noexcept;

		/// @brief 長方形の左上の点の座標を変更します。
		/// @param _pos 新しい左上の座標
		/// @return *this
		constexpr Rect& setPos(position_type _pos) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setCenter
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形の中心座標を変更します。
		/// @param _x 新しい中心座標の X 座標
		/// @param _y 新しい中心座標の Y 座標
		/// @return *this
		constexpr Rect& setCenter(value_type _x, value_type _y) noexcept;

		/// @brief 長方形の中心座標を変更します。
		/// @param _center 新しい中心座標
		/// @return *this
		constexpr Rect& setCenter(position_type _center) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setSize
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形のサイズを変更します。
		/// @param _size 新しい幅と高さ
		/// @return *this
		constexpr Rect& setSize(value_type _size) noexcept;

		/// @brief 長方形のサイズを変更します。
		/// @param _w 新しい幅
		/// @param _h 新しい高さ
		/// @return *this
		constexpr Rect& setSize(value_type _w, value_type _h) noexcept;

		/// @brief 長方形のサイズを変更します。
		/// @param _size 新しいサイズ
		/// @return *this
		constexpr Rect& setSize(size_type _size) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	set
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形の左上の座標とサイズを変更します。
		/// @param _x 新しい X 座標
		/// @param _y 新しい Y 座標
		/// @param _w 新しい幅
		/// @param _h 新しい高さ
		/// @return *this
		constexpr Rect& set(value_type _x, value_type _y, value_type _w, value_type _h) noexcept;

		/// @brief 長方形の左上の座標とサイズを変更します。
		/// @param _x 新しい X 座標
		/// @param _y 新しい Y 座標
		/// @param _size 新しい幅と高さ
		/// @return *this
		constexpr Rect& set(value_type _x, value_type _y, value_type _size) noexcept;

		/// @brief 長方形の左上の座標とサイズを変更します。
		/// @param _x 新しい X 座標
		/// @param _y 新しい Y 座標
		/// @param _size 新しいサイズ
		/// @return *this
		constexpr Rect& set(value_type _x, value_type _y, size_type _size) noexcept;
		
		/// @brief 長方形の左上の座標とサイズを変更します。
		/// @param _pos 新しい座標
		/// @param _size 新しい幅と高さ
		/// @return *this
		constexpr Rect& set(position_type _pos, value_type _size) noexcept;

		/// @brief 長方形の左上の座標とサイズを変更します。
		/// @param _pos 新しい座標
		/// @param _w 新しい幅
		/// @param _h 新しい高さ
		/// @return *this
		constexpr Rect& set(position_type _pos, value_type _w, value_type _h) noexcept;

		/// @brief 長方形の左上の座標とサイズを変更します。
		/// @param _pos 新しい座標
		/// @param _size 新しいサイズ
		/// @return *this
		constexpr Rect& set(position_type _pos, size_type _size) noexcept;

		/// @brief 長方形の左上の座標とサイズを変更します。
		/// @param rect 新しい長方形
		/// @return *this
		constexpr Rect& set(const Rect& rect) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	movedBy
		//
		////////////////////////////////////////////////////////////////

		/// @brief 座標を移動した新しい長方形を返します。
		/// @param _x X 軸方向の移動量
		/// @param _y Y 軸方向の移動量
		/// @return 新しい長方形
		[[nodiscard]]
		constexpr Rect movedBy(Concept::Integral auto _x, Concept::Integral auto _y) const noexcept;

		/// @brief 座標を移動した新しい長方形を返します。
		/// @param _x X 軸方向の移動量
		/// @param _y Y 軸方向の移動量
		/// @return 新しい長方形
		[[nodiscard]]
		constexpr RectF movedBy(Concept::Arithmetic auto _x, Concept::Arithmetic auto _y) const noexcept;

		/// @brief 座標を移動した新しい長方形を返します。
		/// @param v 移動量
		/// @return 新しい長方形
		[[nodiscard]]
		constexpr Rect movedBy(size_type v) const noexcept;

		/// @brief 座標を移動した新しい長方形を返します。
		/// @param v 移動量
		/// @return 新しい長方形
		[[nodiscard]]
		constexpr RectF movedBy(Vec2 v) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	moveBy
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形を移動させます。
		/// @param _x X 軸方向の移動量
		/// @param _y Y 軸方向の移動量
		/// @return *this
		constexpr Rect& moveBy(value_type _x, value_type _y) noexcept;

		/// @brief 長方形を移動させます。
		/// @param v 移動量
		/// @return *this
		constexpr Rect& moveBy(size_type v) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withOffset
		//
		////////////////////////////////////////////////////////////////

		/// @brief 座標をオフセットした新しい長方形を返します。
		/// @param _x X 軸方向のオフセット量
		/// @param _y Y 軸方向のオフセット量
		/// @return 新しい長方形
		[[nodiscard]]
		constexpr Rect withOffset(Concept::Integral auto _x, Concept::Integral auto _y) const noexcept;

		/// @brief 座標をオフセットした新しい長方形を返します。
		/// @param _x X 軸方向のオフセット量
		///	@param _y Y 軸方向のオフセット量
		/// @return 新しい長方形
		[[nodiscard]]
		constexpr RectF withOffset(Concept::Arithmetic auto _x, Concept::Arithmetic auto _y) const noexcept;

		/// @brief 座標をオフセットした新しい長方形を返します。
		/// @param v オフセット量
		/// @return 新しい長方形
		[[nodiscard]]
		constexpr Rect withOffset(size_type v) const noexcept;

		/// @brief 座標をオフセットした新しい長方形を返します。
		/// @param v オフセット量
		/// @return 新しい長方形
		[[nodiscard]]
		constexpr RectF withOffset(Vec2 v) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withOffsetX, withOffsetY
		//
		////////////////////////////////////////////////////////////////

		/// @brief X 軸方向にオフセットした新しい長方形を返します。
		/// @param _x オフセット量
		/// @return オフセットした新しい長方形
		[[nodiscard]]
		constexpr Rect withOffsetX(Concept::Integral auto _x) const noexcept;

		/// @brief X 軸方向にオフセットした新しい長方形を返します。
		/// @param _x オフセット量
		/// @return オフセットした新しい長方形
		[[nodiscard]]
		constexpr RectF withOffsetX(Concept::FloatingPoint auto _x) const noexcept;

		/// @brief Y 軸方向にオフセットした新しい長方形を返します。
		/// @param _y オフセット量
		/// @return オフセットした新しい長方形
		[[nodiscard]]
		constexpr Rect withOffsetY(Concept::Integral auto _y) const noexcept;

		/// @brief Y 軸方向にオフセットした新しい長方形を返します。
		/// @param _y オフセット量
		/// @return オフセットした新しい長方形
		[[nodiscard]]
		constexpr RectF withOffsetY(Concept::FloatingPoint auto _y) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	stretched
		//
		////////////////////////////////////////////////////////////////

		/// @brief 左右・上下方向に拡大縮小した長方形を返します。
		/// @param xy 左方向・右方向・上方向・下方向のそれぞれの拡大縮小量
		/// @return 左右・上下方向に拡大縮小した長方形
		[[nodiscard]]
		constexpr Rect stretched(Concept::Integral auto xy) const noexcept;

		/// @brief 左右・上下方向に拡大縮小した長方形を返します。
		/// @param _x 左方向と右方向のそれぞれの拡大縮小量
		/// @param _y 上方向と下方向のそれぞれの拡大縮小量
		/// @return 左右・上下方向に拡大縮小した長方形
		[[nodiscard]]
		constexpr Rect stretched(Concept::Integral auto _x, Concept::Integral auto _y) const noexcept;

		/// @brief 左右・上下方向に拡大縮小した長方形を返します。
		/// @param xy 左方向と右方向・上方向と下方向のそれぞれの拡大縮小量
		/// @return 左右・上下方向に拡大縮小した長方形
		[[nodiscard]]
		constexpr Rect stretched(size_type xy) const noexcept;

		/// @brief 上下左右方向に拡大縮小した長方形を返します。
		/// @param top 上方向の拡大縮小量
		/// @param right 右方向の拡大縮小量
		/// @param bottom 下方向の拡大縮小量
		/// @param left 左方向の拡大縮小量
		/// @return 上下左右方向に拡大縮小した長方形
		[[nodiscard]]
		constexpr Rect stretched(Concept::Integral auto top, Concept::Integral auto right, Concept::Integral auto bottom, Concept::Integral auto left) const noexcept;

		/// @brief 左右・上下方向に拡大縮小した長方形を返します。
		/// @param xy 左方向・右方向・上方向・下方向のそれぞれの拡大縮小量
		/// @return 左右・上下方向に拡大縮小した長方形
		[[nodiscard]]
		constexpr RectF stretched(Concept::FloatingPoint auto xy) const noexcept;

		/// @brief 左右・上下方向に拡大縮小した長方形を返します。
		/// @param _x 左方向と右方向のそれぞれの拡大縮小量
		/// @param _y 上方向と下方向のそれぞれの拡大縮小量
		/// @return 左右・上下方向に拡大縮小した長方形
		[[nodiscard]]
		constexpr RectF stretched(Concept::Arithmetic auto _x, Concept::Arithmetic auto _y) const noexcept;

		/// @brief 左右・上下方向に拡大縮小した長方形を返します。
		/// @param xy 左方向と右方向・上方向と下方向のそれぞれの拡大縮小量
		/// @return 左右・上下方向に拡大縮小した長方形
		[[nodiscard]]
		constexpr RectF stretched(SizeF xy) const noexcept;

		/// @brief 上下左右方向に拡大縮小した長方形を返します。
		/// @param top 上方向の拡大縮小量
		/// @param right 右方向の拡大縮小量
		/// @param bottom 下方向の拡大縮小量
		/// @param left 左方向の拡大縮小量
		/// @return 上下左右方向に拡大縮小した長方形
		[[nodiscard]]
		constexpr RectF stretched(Concept::Arithmetic auto top, Concept::Arithmetic auto right, Concept::Arithmetic auto bottom, Concept::Arithmetic auto left) const noexcept;
		
		/// @brief 上方向に拡大縮小した長方形を返します。
		/// @tparam Integral 拡大縮小量の型
		/// @param top 上方向の拡大縮小量
		/// @return 上方向に拡大縮小した長方形
		template <Concept::Integral Integral>
		[[nodiscard]]
		constexpr Rect stretched(Arg::top_<Integral> top) const noexcept;
		
		/// @brief 右方向に拡大縮小した長方形を返します。
		/// @tparam Integral 拡大縮小量の型
		/// @param right 右方向の拡大縮小量
		/// @return 右方向に拡大縮小した長方形
		template <Concept::Integral Integral>
		[[nodiscard]]
		constexpr Rect stretched(Arg::right_<Integral> right) const noexcept;
		
		/// @brief 下方向に拡大縮小した長方形を返します。
		/// @tparam Integral 拡大縮小量の型
		/// @param bottom 下方向の拡大縮小量
		/// @return 下方向に拡大縮小した長方形
		template <Concept::Integral Integral>
		[[nodiscard]]
		constexpr Rect stretched(Arg::bottom_<Integral> bottom) const noexcept;
		
		/// @brief 左方向に拡大縮小した長方形を返します。
		/// @tparam Integral 拡大縮小量の型
		/// @param left 左方向の拡大縮小量
		/// @return 左方向に拡大縮小した長方形
		template <Concept::Integral Integral>
		[[nodiscard]]
		constexpr Rect stretched(Arg::left_<Integral> left) const noexcept;

		/// @brief 上方向に拡大縮小した長方形を返します。
		/// @tparam FloatingPoint 拡大縮小量の型
		/// @param top 上方向の拡大縮小量
		/// @return 上方向に拡大縮小した長方形
		template <Concept::FloatingPoint FloatingPoint>
		[[nodiscard]]
		constexpr RectF stretched(Arg::top_<FloatingPoint> top) const noexcept;

		/// @brief 右方向に拡大縮小した長方形を返します。
		/// @tparam FloatingPoint 拡大縮小量の型
		/// @param right 右方向の拡大縮小量
		/// @return 右方向に拡大縮小した長方形
		template <Concept::FloatingPoint FloatingPoint>
		[[nodiscard]]
		constexpr RectF stretched(Arg::right_<FloatingPoint> right) const noexcept;

		/// @brief 下方向に拡大縮小した長方形を返します。
		/// @tparam FloatingPoint 拡大縮小量の型
		/// @param bottom 下方向の拡大縮小量
		/// @return 下方向に拡大縮小した長方形
		template <Concept::FloatingPoint FloatingPoint>
		[[nodiscard]]
		constexpr RectF stretched(Arg::bottom_<FloatingPoint> bottom) const noexcept;

		/// @brief 左方向に拡大縮小した長方形を返します。
		/// @tparam FloatingPoint 拡大縮小量の型
		/// @param left 左方向の拡大縮小量
		/// @return 左方向に拡大縮小した長方形
		template <Concept::FloatingPoint FloatingPoint>
		[[nodiscard]]
		constexpr RectF stretched(Arg::left_<FloatingPoint> left) const noexcept;

		/// @brief `Arg::top(10)` のように指定した方向に拡大縮小した長方形を返します。
		/// @param side 上下左右いずれかの方向と拡大縮小量
		/// @return 拡大縮小量が整数の場合は Rect、浮動小数点数の場合は RectF
		template <class Tag, Concept::Arithmetic T>
			requires (std::same_as<Tag, Arg::top_tag> || std::same_as<Tag, Arg::right_tag>
				|| std::same_as<Tag, Arg::bottom_tag> || std::same_as<Tag, Arg::left_tag>)
		[[nodiscard]]
		constexpr auto stretched(NamedParameter<Tag, detail::NamedArgs<T>> side) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	scaledFromCenter
		//
		////////////////////////////////////////////////////////////////

		/// @brief 中心を固定して拡大縮小した長方形を返します。
		/// @param s 拡大倍率
		/// @return 中心を固定して拡大縮小した長方形
		[[nodiscard]]
		constexpr RectF scaledFromCenter(double s) const noexcept;

		/// @brief 中心を固定して拡大縮小した長方形を返します。
		/// @param sx X 軸方向の拡大倍率
		/// @param sy Y 軸方向の拡大倍率
		/// @return 中心を固定して拡大縮小した長方形
		[[nodiscard]]
		constexpr RectF scaledFromCenter(double sx, double sy) const noexcept;

		/// @brief 中心を固定して拡大縮小した長方形を返します。
		/// @param s X 軸方向と Y 軸方向のそれぞれの拡大倍率
		/// @return 中心を基準に拡大縮小した長方形
		[[nodiscard]]
		constexpr RectF scaledFromCenter(Vec2 s) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	scaledFromTopLeft
		//
		////////////////////////////////////////////////////////////////

		/// @brief 左上を固定して拡大縮小した長方形を返します。
		/// @param s 拡大倍率
		/// @return 左上を固定して拡大縮小した長方形
		[[nodiscard]]
		constexpr RectF scaledFromTopLeft(double s) const noexcept;

		/// @brief 左上を固定して拡大縮小した長方形を返します。
		/// @param sx X 軸方向の拡大倍率
		/// @param sy Y 軸方向の拡大倍率
		/// @return 左上を固定して拡大縮小した長方形
		[[nodiscard]]
		constexpr RectF scaledFromTopLeft(double sx, double sy) const noexcept;

		/// @brief 左上を固定して拡大縮小した長方形を返します。
		/// @param s X 軸方向と Y 軸方向のそれぞれの拡大倍率
		/// @return 左上を固定して拡大縮小した長方形
		[[nodiscard]]
		constexpr RectF scaledFromTopLeft(Vec2 s) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	scaledFrom
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した座標を起点に拡大縮小した長方形を返します。
		/// @param _pos 拡大縮小の起点となる座標
		/// @param s 拡大倍率
		/// @return 指定した座標を起点に拡大縮小した長方形
		[[nodiscard]]
		constexpr RectF scaledFrom(Vec2 _pos, double s) const noexcept;

		/// @brief 指定した座標を起点に拡大縮小した長方形を返します。
		/// @param _pos 拡大縮小の起点となる座標
		/// @param sx X 軸方向の拡大倍率
		/// @param sy Y 軸方向の拡大倍率
		/// @return 指定した座標を起点に拡大縮小した長方形
		[[nodiscard]]
		constexpr RectF scaledFrom(Vec2 _pos, double sx, double sy) const noexcept;

		/// @brief 指定した座標を起点に拡大縮小した長方形を返します。
		/// @param _pos 拡大縮小の起点となる座標
		/// @param s X 軸方向と Y 軸方向のそれぞれの拡大倍率
		/// @return 指定した座標を起点に拡大縮小した長方形
		[[nodiscard]]
		constexpr RectF scaledFrom(Vec2 _pos, Vec2 s) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator bool
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形が空でないかを返します。
		/// @remark `hasArea()` と同じです。
		/// @return 長方形が空でない場合 true, それ以外の場合は false
		[[nodiscard]]
		constexpr explicit operator bool() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isEmpty
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形が空であるかを返します。
		/// @return 空の長方形である場合 true, それ以外の場合は false
		[[nodiscard]]
		constexpr bool isEmpty() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	hasArea
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形が面積を持っているかを返します。
		/// @return 長方形が面積を持っている場合 true, それ以外の場合は false
		[[nodiscard]]
		constexpr bool hasArea() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	leftX, rightX, topY, bottomY
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形の左辺の X 座標を返します。
		/// @return 長方形の左辺の X 座標
		[[nodiscard]]
		constexpr value_type leftX() const noexcept;

		/// @brief 長方形の右辺の X 座標を返します。
		/// @return 長方形の右辺の X 座標
		[[nodiscard]]
		constexpr value_type rightX() const noexcept;

		/// @brief 長方形の上辺の Y 座標を返します。
		/// @return 長方形の上辺の Y 座標
		[[nodiscard]]
		constexpr value_type topY() const noexcept;

		/// @brief 長方形の下辺の Y 座標を返します。
		/// @return 長方形の下辺の Y 座標
		[[nodiscard]]
		constexpr value_type bottomY() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	centerX, centerY
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形の中心の X 座標を返します。
		/// @return 長方形の中心の X 座標
		[[nodiscard]]
		constexpr double centerX() const noexcept;

		/// @brief 長方形の中心の Y 座標を返します。
		/// @return 長方形の中心の Y 座標
		[[nodiscard]]
		constexpr double centerY() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	tl, tr, br, bl
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形の左上の座標を返します。
		/// @return 長方形の左上の座標
		[[nodiscard]]
		constexpr position_type tl() const noexcept;

		/// @brief 長方形の右上の座標を返します。
		/// @return 長方形の右上の座標
		[[nodiscard]]
		constexpr position_type tr() const noexcept;

		/// @brief 長方形の右下の座標を返します。
		/// @return 長方形の右下の座標
		[[nodiscard]]
		constexpr position_type br() const noexcept;

		/// @brief 長方形の左下の座標を返します。
		/// @return 長方形の左下の座標
		[[nodiscard]]
		constexpr position_type bl() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	topCenter, middleRight, bottomCenter, middleLeft
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形の上辺の中心座標を返します。
		/// @return 長方形の上辺の中心座標
		[[nodiscard]]
		constexpr Vec2 topCenter() const noexcept;

		/// @brief 長方形の右辺の中心座標を返します。
		/// @return 長方形の右辺の中心座標
		[[nodiscard]]
		constexpr Vec2 middleRight() const noexcept;

		/// @brief 長方形の下辺の中心座標を返します。
		/// @return 長方形の下辺の中心座標
		[[nodiscard]]
		constexpr Vec2 bottomCenter() const noexcept;

		/// @brief 長方形の左辺の中心座標を返します。
		/// @return 長方形の左辺の中心座標
		[[nodiscard]]
		constexpr Vec2 middleLeft() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	center
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形の中心座標を返します。
		/// @return 長方形の中心座標
		[[nodiscard]]
		constexpr Vec2 center() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	getRelativePoint
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形の左上を (0 ,0), 右下を (1, 1) としたときの (relativeX, relativeY) の座標を返します。
		/// @param relativeX X 座標の相対的な位置
		/// @param relativeY Y 座標の相対的な位置
		/// @return 長方形の左上を (0 ,0), 右下を (1, 1) としたときの (relativeX, relativeY) の座標
		[[nodiscard]]
		constexpr Vec2 getRelativePoint(double relativeX, double relativeY) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	top, right, bottom, left
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形の上辺を Line として返します。
		/// @return 長方形の上辺
		[[nodiscard]]
		constexpr Line top() const noexcept;

		/// @brief 長方形の右辺を Line として返します。
		/// @return 長方形の右辺
		[[nodiscard]]
		constexpr Line right() const noexcept;

		/// @brief 長方形の下辺を Line として返します。
		/// @return 長方形の下辺
		[[nodiscard]]
		constexpr Line bottom() const noexcept;

		/// @brief 長方形の左辺を Line として返します。
		/// @return 長方形の左辺
		[[nodiscard]]
		constexpr Line left() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	middleHorizontal, centerVertical
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形の左右の中心を結ぶ Line を返します。
		/// @return 長方形の左右の中心を結ぶ Line
		[[nodiscard]]
		constexpr Line middleHorizontal() const noexcept;

		/// @brief 長方形の上下の中心を結ぶ Line を返します。
		/// @return 長方形の上下の中心を結ぶ Line
		[[nodiscard]]
		constexpr Line centerVertical() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	vertices
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形の頂点座標を左上、右上、右下、左下の順に std::array で返します。
		/// @return 長方形の各頂点の座標
		[[nodiscard]]
		constexpr std::array<position_type, 4> vertices() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	sides
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形の辺を上、右、下、左の順に std::array で返します。
		/// @return 長方形の各辺
		[[nodiscard]]
		constexpr std::array<Line, 4> sides() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	vertexAtIndex
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したインデックスの頂点座標を返します。
		/// @param index インデックス（0 が左上、1 が右上、2 が右下、3 が左下）
		/// @return 指定したインデックスの頂点座標
		/// @throw std::out_of_range index が範囲外の場合
		[[nodiscard]]
		constexpr position_type vertexAtIndex(size_t index) const;

		////////////////////////////////////////////////////////////////
		//
		//	pointAtLength
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形の周上の指定した距離に対応する座標を返します。
		/// @param length 距離（左上から時計回り）
		/// @return 長方形の周上の指定した距離に対応する座標
		[[nodiscard]]
		Vec2 pointAtLength(double length) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	interpolatedPointAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形の周の長さを 1 として、周上の指定した位置に対応する座標を返します。
		/// @param t 位置（左上から時計回り、周の長さを 1 とした場合の位置）
		/// @return 長方形の周上の指定した位置に対応する座標
		[[nodiscard]]
		Vec2 interpolatedPointAt(double t) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	sideAtIndex
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したインデックスの辺を Line として返します。
		/// @param index インデックス（0 が上辺、1 が右辺、2 が下辺、3 が左辺）
		/// @return 指定したインデックスの辺
		/// @throw std::out_of_range index が範囲外の場合
		[[nodiscard]]
		constexpr Line sideAtIndex(size_t index) const;

		////////////////////////////////////////////////////////////////
		//
		//	sideIndexAtLength
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形の周上の指定した距離に対応する辺のインデックスを返します。
		/// @param length 距離（左上から時計回り）
		/// @return 長方形の周上の指定した距離に対応する辺のインデックス（0 が上辺、1 が右辺、2 が下辺、3 が左辺）
		[[nodiscard]]
		size_t sideIndexAtLength(double length) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	triangleAtIndex
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したインデックスの三角形を返します。
		/// @param index インデックス（0 が tl-tr-bl, 1 が bl-tr-br）
		/// @return 指定したインデックスの三角形
		/// @throw std::out_of_range index が範囲外の場合
		[[nodiscard]]
		constexpr Triangle triangleAtIndex(size_t index) const;

		////////////////////////////////////////////////////////////////
		//
		//	area
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形の面積を返します。
		/// @return 長方形の面積
		[[nodiscard]]
		constexpr int64 area() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	perimeter
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形の周の長さを返します。
		/// @return 長方形の周の長さ
		[[nodiscard]]
		constexpr int64 perimeter() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	horizontalAspectRatio
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形の横縦比（幅 / 高さ）を返します。
		/// @tparam Float 横縦比の型
		/// @return 長方形の横縦比（幅 / 高さ）。高さが 0 の場合は 0
		template <Concept::FloatingPoint Float = double>
		[[nodiscard]]
		constexpr Float horizontalAspectRatio() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	copiedToTop
		//
		////////////////////////////////////////////////////////////////

		/// @brief 同じ大きさで、上に配置された長方形を返します。
		/// @param distance 配置のすき間の大きさ
		/// @return 上に配置された長方形
		[[nodiscard]]
		constexpr Rect copiedToTop(value_type distance = 0) const noexcept;

		/// @brief 同じ大きさで、上に配置された長方形を返します。
		/// @param distance 配置のすき間の大きさ
		/// @return 上に配置された長方形
		[[nodiscard]]
		constexpr RectF copiedToTop(Concept::FloatingPoint auto distance) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	copiedToRight
		//
		////////////////////////////////////////////////////////////////

		/// @brief 同じ大きさで、右に配置された長方形を返します。
		/// @param distance 配置のすき間の大きさ
		/// @return 右に配置された長方形
		[[nodiscard]]
		constexpr Rect copiedToRight(value_type distance = 0) const noexcept;

		/// @brief 同じ大きさで、右に配置された長方形を返します。
		/// @param distance 配置のすき間の大きさ
		/// @return 右に配置された長方形
		[[nodiscard]]
		constexpr RectF copiedToRight(Concept::FloatingPoint auto distance) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	copiedToBottom
		//
		////////////////////////////////////////////////////////////////

		/// @brief 同じ大きさで、下に配置された長方形を返します。
		/// @param distance 配置のすき間の大きさ
		/// @return 下に配置された長方形
		[[nodiscard]]
		constexpr Rect copiedToBottom(value_type distance = 0) const noexcept;

		/// @brief 同じ大きさで、下に配置された長方形を返します。
		/// @param distance 配置のすき間の大きさ
		/// @return 下に配置された長方形
		[[nodiscard]]
		constexpr RectF copiedToBottom(Concept::FloatingPoint auto distance) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	copiedToLeft
		//
		////////////////////////////////////////////////////////////////

		/// @brief 同じ大きさで、左に配置された長方形を返します。
		/// @param distance 配置のすき間の大きさ
		/// @return 左に配置された長方形
		[[nodiscard]]
		constexpr Rect copiedToLeft(value_type distance = 0) const noexcept;

		/// @brief 同じ大きさで、左に配置された長方形を返します。
		/// @param distance 配置のすき間の大きさ
		/// @return 左に配置された長方形
		[[nodiscard]]
		constexpr RectF copiedToLeft(Concept::FloatingPoint auto distance) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	rotated
		//
		////////////////////////////////////////////////////////////////

		/// @brief 中心を軸に、時計回りに回転した長方形を返します。
		/// @param angle 回転角度（ラジアン）
		/// @return 回転した長方形
		[[nodiscard]]
		Quad rotated(double angle) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	rotatedAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した座標を軸として、時計回りに回転した長方形を返します。
		/// @param _x 回転軸の X 座標
		/// @param _y 回転軸の Y 座標
		/// @param angle 回転角度（ラジアン）
		/// @return 回転した長方形
		[[nodiscard]]
		Quad rotatedAt(double _x, double _y, double angle) const noexcept;

		/// @brief 指定した座標を軸として、時計回りに回転した長方形を返します。
		/// @param _pos 回転軸の座標
		/// @param angle 回転角度（ラジアン）
		/// @return 回転した長方形
		[[nodiscard]]
		Quad rotatedAt(Vec2 _pos, double angle) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	rotated90At
		//
		////////////////////////////////////////////////////////////////

		/// @brief _posを中心とし、時計回りに 90° * n 回転した長方形を返します。
		/// @param _pos 回転の中心座標
		/// @param n 時計回りに 90° 回転させる回数（負の場合は反時計回り）
		/// @return _posを中心とし、時計回りに 90° * n 回転した長方形
		[[nodiscard]]
		constexpr Rect rotated90At(const position_type& _pos, int32 n = 1) const noexcept;

		/// @brief _posを中心とし、自身を時計回りに 90° * n 回転します。
		/// @param _pos 回転の中心座標
		/// @param n 時計回りに 90° 回転させる回数（負の場合は反時計回り）
		/// @return *this
		constexpr Rect& rotate90At(const position_type& _pos, int32 n = 1) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	shearedX, shearedY
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形を X 方向にせん断した平行四辺形を返します。
		/// @param vx X 方向のせん断量
		/// @return X 方向にせん断した平行四辺形
		/// @remark 長方形の左上の頂点は (x + vx, y) に移動します。
		[[nodiscard]]
		constexpr Quad shearedX(double vx) const noexcept;

		/// @brief 長方形を Y 方向にせん断した平行四辺形を返します。
		/// @param vy Y 方向のせん断量
		/// @return Y 方向にせん断した平行四辺形
		/// @remark 長方形の左上の頂点は (x, y - vy) に移動します。
		[[nodiscard]]
		constexpr Quad shearedY(double vy) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	skewedX, skewedY
		//
		////////////////////////////////////////////////////////////////
		
		/// @brief 長方形を X 方向に傾斜した平行四辺形を返します。
		/// @param angle X 方向の傾斜角度（ラジアン）
		/// @return X 方向に傾斜した平行四辺形
		[[nodiscard]]
		Quad skewedX(double angle) const noexcept;

		/// @brief 長方形を Y 方向に傾斜した平行四辺形を返します。
		/// @param angle Y 方向の傾斜角度（ラジアン）
		/// @return Y 方向に傾斜した平行四辺形
		[[nodiscard]]
		Quad skewedY(double angle) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	rounded
		//
		////////////////////////////////////////////////////////////////

		/// @brief 角を丸めた RoundRect を作成して返します。
		/// @param r 角の半径
		/// @return 作成した RoundRect
		[[nodiscard]]
		constexpr RoundRect rounded(double r) const noexcept;

		/// @brief 四隅を丸めた Polygon を作成して返します。
		/// @param tl 左上の角の半径
		/// @param tr 右上の角の半径
		/// @param br 右下の角の半径
		/// @param bl 左下の角の半径
		/// @return 作成した Polygon
		[[nodiscard]]
		Polygon rounded(double tl, double tr, double br, double bl) const;

		////////////////////////////////////////////////////////////////
		//
		//	chamfered
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形を 45°の直線で面取りした Polygon を返します。
		/// @param size 面取りの大きさ
		/// @return 面取りした Polygon
		[[nodiscard]]
		Polygon chamfered(double size) const;
	
		/// @brief 長方形を 45°の直線で面取りした Polygon を返します。
		/// @param tl 左上の面取りの大きさ
		/// @param tr 右上の面取りの大きさ
		/// @param br 右下の面取りの大きさ
		/// @param bl 左下の面取りの大きさ
		/// @return 面取りした Polygon
		[[nodiscard]]
		Polygon chamfered(double tl, double tr, double br, double bl) const;

		////////////////////////////////////////////////////////////////
		//
		//	inscribedDiamond
		//
		////////////////////////////////////////////////////////////////

		/// @brief 内接するひし形を返します。
		/// @return 内接するひし形
		[[nodiscard]]
		constexpr Quad inscribedDiamond() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	trapezoid
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形を台形に変形した Quad を返します。
		/// @param topOffset 上辺のオフセット量
		/// @param bottomOffset 下辺のオフセット量
		/// @return 台形
		[[nodiscard]]
		constexpr Quad trapezoid(Arg::top_<double> topOffset, Arg::bottom_<double> bottomOffset) const noexcept;

		/// @brief 長方形を台形に変形した Quad を返します。
		/// @param leftOffset 左辺のオフセット量
		/// @param rightOffset 右辺のオフセット量
		/// @return 台形
		[[nodiscard]]
		constexpr Quad trapezoid(Arg::left_<double> leftOffset, Arg::right_<double> rightOffset) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	pointed
		//
		////////////////////////////////////////////////////////////////

		/// @brief 上辺の中央を法線方向に動かして、辺を V 字型に変形した Polygon を返します。
		/// @param topOffset 上辺の中央を法線方向に動かす量（外側が正の値、内側が負の値）
		/// @return 上辺を V 字型に変形した Polygon
		[[nodiscard]]
		Polygon pointed(Arg::top_<double> topOffset) const;

		/// @brief 右辺の中央を法線方向に動かして、辺を V 字型に変形した Polygon を返します。
		/// @param rightOffset 右辺の中央を法線方向に動かす量（外側が正の値、内側が負の値）
		/// @return 右辺を V 字型に変形した Polygon
		[[nodiscard]]
		Polygon pointed(Arg::right_<double> rightOffset) const;

		/// @brief 下辺の中央を法線方向に動かして、辺を V 字型に変形した Polygon を返します。
		/// @param bottomOffset 下辺の中央を法線方向に動かす量（外側が正の値、内側が負の値）
		/// @return 下辺を V 字型に変形した Polygon
		[[nodiscard]]
		Polygon pointed(Arg::bottom_<double> bottomOffset) const;

		/// @brief 左辺の中央を法線方向に動かして、辺を V 字型に変形した Polygon を返します。
		/// @param leftOffset 左辺の中央を法線方向に動かす量（外側が正の値、内側が負の値）
		/// @return 左辺を V 字型に変形した Polygon
		[[nodiscard]]
		Polygon pointed(Arg::left_<double> leftOffset) const;

		////////////////////////////////////////////////////////////////
		//
		//	stepped
		//
		////////////////////////////////////////////////////////////////

		/// @brief 角を正方形でくり抜いた Polygon を返します。
		/// @param s くり抜く正方形の一辺の長さ
		/// @return 角を正方形でくり抜いた Polygon
		[[nodiscard]]
		Polygon stepped(double s) const;

		/// @brief 角を正方形でくり抜いた Polygon を返します。
		/// @param tl 左上をくり抜く正方形の一辺の長さ
		/// @param tr 右上をくり抜く正方形の一辺の長さ
		/// @param br 右下をくり抜く正方形の一辺の長さ
		/// @param bl 左下をくり抜く正方形の一辺の長さ
		/// @return 角を正方形でくり抜いた Polygon
		[[nodiscard]]
		Polygon stepped(double tl, double tr, double br, double bl) const;

		////////////////////////////////////////////////////////////////
		//
		//	scooped
		//
		////////////////////////////////////////////////////////////////

		/// @brief 角を円形でくり抜いた Polygon を返します。
		/// @param r くり抜く円の半径
		/// @return 角を円形でくり抜いた Polygon
		[[nodiscard]]
		Polygon scooped(double r) const;

		/// @brief 角を円形でくり抜いた Polygon を返します。
		/// @param tl 左上をくり抜く円の半径
		/// @param tr 右上をくり抜く円の半径
		/// @param br 右下をくり抜く円の半径
		/// @param bl 左下をくり抜く円の半径
		/// @return 角を円形でくり抜いた Polygon
		[[nodiscard]]
		Polygon scooped(double tl, double tr, double br, double bl) const;

		////////////////////////////////////////////////////////////////
		//
		//	asQuad
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形を Quad として返します。
		/// @return 長方形の Quad
		[[nodiscard]]
		constexpr Quad asQuad() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	subdivided
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形を指定した行数と列数で分割した長方形の配列を返します。
		/// @param xCount 分割する列数
		/// @param yCount 分割する行数
		/// @return 分割された長方形の配列
		[[nodiscard]]
		constexpr Array<RectF> subdivided(size_t xCount, size_t yCount) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	frame
		//
		////////////////////////////////////////////////////////////////

		/// @brief 枠の形状の Polygon を返します。
		/// @param thickness 枠の太さ
		/// @return 枠の形状の Polygon
		[[nodiscard]]
		Polygon frame(double thickness) const;
		
		/// @brief 枠の形状の Polygon を返します。
		/// @param innerThickness 内側の太さ
		/// @param outerThickness 外側の太さ
		/// @return 枠の形状の Polygon
		[[nodiscard]]
		Polygon frame(double innerThickness, double outerThickness) const;

		////////////////////////////////////////////////////////////////
		//
		//	outline
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形の輪郭を LineString として返します。
		/// @param closeRing 頂点配列の終点を始点と重ねるか
		/// @return 長方形の輪郭の LineString
		[[nodiscard]]
		LineString outline(CloseRing closeRing = CloseRing::No) const;

		/// @brief 長方形の輪郭の一部を LineString として返します。
		/// @param distanceFromOrigin 開始地点の距離（長方形の左上の頂点から時計回りでの距離）
		/// @param length 長さ
		/// @return 長方形の輪郭の一部の LineString
		[[nodiscard]]
		LineString outline(double distanceFromOrigin, double length) const;

		////////////////////////////////////////////////////////////////
		//
		//	outer
		//
		////////////////////////////////////////////////////////////////

		/// @brief 点列 { tl(), tr(), br(), bl() } を返します。
		/// @return 点列 { tl(), tr(), br(), bl() }
		[[nodiscard]]
		Array<Point> outer() const;

		////////////////////////////////////////////////////////////////
		//
		//	ring
		//
		////////////////////////////////////////////////////////////////

		/// @brief 点列 { tl(), tr(), br(), bl(), tl() } を返します。
		/// @return 点列 { tl(), tr(), br(), bl(), tl() }
		[[nodiscard]]
		Array<Point> ring() const;

		////////////////////////////////////////////////////////////////
		//
		//	asPolygon
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形を Polygon として返します。
		/// @return 長方形の Polygon
		[[nodiscard]]
		Polygon asPolygon() const;

		////////////////////////////////////////////////////////////////
		//
		//	lerp
		//
		////////////////////////////////////////////////////////////////

		/// @brief 別の長方形との線形補間を返します。
		/// @param other 別の長方形
		/// @param f 補間係数
		/// @return 線形補間された長方形
		[[nodiscard]]
		constexpr RectF lerp(const Rect& other, double f) const noexcept;

		/// @brief 別の長方形との線形補間を返します。
		/// @param other 別の長方形
		/// @param f 補間係数
		/// @return 線形補間された長方形
		[[nodiscard]]
		constexpr RectF lerp(const RectF& other, double f) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	getOverlap
		//
		////////////////////////////////////////////////////////////////

		/// @brief 別の長方形と重なる領域を返します。重ならない場合は空の長方形を返します。
		/// @param other 別の長方形
		/// @return 別の長方形と重なる領域。重ならない場合は空の長方形
		[[nodiscard]]
		constexpr Rect getOverlap(const Rect& other) const noexcept;

		/// @brief 別の長方形と重なる領域を返します。重ならない場合は空の長方形を返します。
		/// @param other 別の長方形
		/// @return 別の長方形と重なる領域。重ならない場合は空の長方形
		[[nodiscard]]
		constexpr RectF getOverlap(const RectF& other) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	clamped
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形を指定された範囲内にクランプした長方形を返します。
		/// @param area クランプする範囲
		/// @return クランプされた長方形
		[[nodiscard]]
		constexpr Rect clamped(const Rect& area) const noexcept;

		/// @brief 長方形を指定された範囲内にクランプした長方形を返します。
		/// @param area クランプする範囲
		/// @return クランプされた長方形
		[[nodiscard]]
		constexpr RectF clamped(const RectF& area) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	containsIndex
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したインデックスが長方形の範囲内に含まれているかを返します。
		/// @param indexX インデックスの X 座標
		/// @param indexY インデックスの Y 座標
		/// @return 指定したインデックスが長方形の範囲内に含まれている場合 true, それ以外の場合は false
		[[nodiscard]]
		constexpr bool containsIndex(int32 indexX, int32 indexY) const noexcept;

		/// @brief 指定したインデックスが長方形の範囲内に含まれているかを返します。
		/// @param index インデックスの座標
		/// @return 指定したインデックスが長方形の範囲内に含まれている場合 true, それ以外の場合は false
		[[nodiscard]]
		constexpr bool containsIndex(Point index) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	hash
		//
		////////////////////////////////////////////////////////////////

		/// @brief ハッシュ値を返します。
		/// @return ハッシュ値
		[[nodiscard]]
		uint64 hash() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	intersects
		//
		////////////////////////////////////////////////////////////////

		/// @brief 別の図形と交差しているかを返します。
		/// @tparam Shape2DType 別の図形の型
		/// @param other 別の図形
		/// @return 別の図形と交差している場合 true, それ以外の場合は false
		/// @see @ref geometry2d_queries
		template <class Shape2DType>
		[[nodiscard]]
		constexpr bool intersects(const Shape2DType& other) const;

		////////////////////////////////////////////////////////////////
		//
		//	overlaps
		//
		////////////////////////////////////////////////////////////////

		/// @brief 別の図形と交差する領域が面積を持つかを返します。
		/// @tparam Shape2DType `Geometry2D::Overlaps(*this, other)` が呼び出せる型
		/// @param other 別の図形
		/// @return 別の図形と交差する領域が面積を持つ場合 true, それ以外の場合は false
		/// @see @ref geometry2d_queries
		template <class Shape2DType>
			requires detail::SupportsOverlaps<Rect, Shape2DType>
		[[nodiscard]]
		constexpr bool overlaps(const Shape2DType& other) const;

		////////////////////////////////////////////////////////////////
		//
		//	contains
		//
		////////////////////////////////////////////////////////////////

		/// @brief 別の図形を完全に含んでいるかを返します。
		/// @tparam Shape2DType `Geometry2D::Contains(*this, other)` が呼び出せる型
		/// @param other 別の図形
		/// @return 別の図形を完全に含んでいる場合 true, それ以外の場合は false
		/// @see @ref geometry2d_queries
		template <class Shape2DType>
			requires detail::SupportsContains<Rect, Shape2DType>
		[[nodiscard]]
		constexpr bool contains(const Shape2DType& other) const;

		////////////////////////////////////////////////////////////////
		//
		//	intersectsAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 別の図形との孤立した交点を返します。
		/// @tparam Shape2DType 別の図形の型
		/// @param other 別の図形
		/// @return 交点の配列、または none。空配列を含む返り値の意味は @ref geometry2d_intersection_points を参照。
		template <class Shape2DType>
		[[nodiscard]]
		Optional<Array<Vec2>> intersectsAt(const Shape2DType& other) const;

		////////////////////////////////////////////////////////////////
		//
		//	leftClicked, leftPressed, leftReleased
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形が現在のフレームで左クリックされ始めたかを返します。
		/// @return 長方形が現在のフレームで左クリックされ始めた場合 true, それ以外の場合は false
		[[nodiscard]]
		bool leftClicked() const noexcept;

		/// @brief 長方形が左クリックされているかを返します。
		/// @return 長方形が左クリックされている場合 true, それ以外の場合は false
		[[nodiscard]]
		bool leftPressed() const noexcept;

		/// @brief 現在のフレームで長方形への左クリックが離されたかを返します。
		/// @return 現在のフレームで長方形への左クリックが離された場合 true, それ以外の場合は false
		[[nodiscard]]
		bool leftReleased() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	rightClicked, rightPressed, rightReleased
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形が現在のフレームで右クリックされ始めたかを返します。
		/// @return 長方形が現在のフレームで右クリックされ始めた場合 true, それ以外の場合は false
		[[nodiscard]]
		bool rightClicked() const noexcept;

		/// @brief 長方形が右クリックされているかを返します。
		/// @return 長方形が右クリックされている場合 true, それ以外の場合は false
		[[nodiscard]]
		bool rightPressed() const noexcept;

		/// @brief 現在のフレームで長方形への右クリックが離されたかを返します。
		/// @return 現在のフレームで長方形への右クリックが離された場合 true, それ以外の場合は false
		[[nodiscard]]
		bool rightReleased() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	mouseOver
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形上にマウスカーソルがあるかを返します。
		/// @return 長方形上にマウスカーソルがある場合 true, それ以外の場合は false
		[[nodiscard]]
		bool mouseOver() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	paint
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param color アルファ未乗算の色
		/// @return *this
		const Rect& paint(ImagePaintTarget dst, const Color& color) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwrite
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @return *this
		const Rect& overwrite(MutableImageView dst, const Color& color) const;

		////////////////////////////////////////////////////////////////
		//
		//	paintFrame
		//
		////////////////////////////////////////////////////////////////

		/// @brief 中央配置の枠を画像に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param thickness 枠の太さ
		/// @param color アルファ未乗算の色
		/// @return *this
		const Rect& paintFrame(ImagePaintTarget dst, double thickness, const Color& color) const;

		/// @brief 長方形の枠を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param innerThickness 基準の長方形から内側方向への枠の太さ
		/// @param outerThickness 基準の長方形から外側方向への枠の太さ
		/// @param color アルファ未乗算の色
		/// @return *this
		const Rect& paintFrame(ImagePaintTarget dst, int32 innerThickness, int32 outerThickness, const Color& color) const;

		/// @brief 長方形の枠を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param innerThickness 基準の長方形から内側方向への枠の太さ
		/// @param outerThickness 基準の長方形から外側方向への枠の太さ
		/// @param color アルファ未乗算の色
		/// @return *this
		const Rect& paintFrame(ImagePaintTarget dst, double innerThickness, double outerThickness, const Color& color) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwriteFrame
		//
		////////////////////////////////////////////////////////////////

		/// @brief 中央配置の枠を画像に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param thickness 枠の太さ
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @return *this
		const Rect& overwriteFrame(MutableImageView dst, double thickness, const Color& color) const;

		/// @brief 長方形の枠を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param innerThickness 基準の長方形から内側方向への枠の太さ
		/// @param outerThickness 基準の長方形から外側方向への枠の太さ
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @return *this
		const Rect& overwriteFrame(MutableImageView dst, int32 innerThickness, int32 outerThickness, const Color& color) const;

		/// @brief 長方形の枠を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param innerThickness 基準の長方形から内側方向への枠の太さ
		/// @param outerThickness 基準の長方形から外側方向への枠の太さ
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @return *this
		const Rect& overwriteFrame(MutableImageView dst, double innerThickness, double outerThickness, const Color& color) const;

		////////////////////////////////////////////////////////////////
		//
		//	paintRounded
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四隅別の角丸長方形を画像に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param tl 左上の角半径
		/// @param tr 右上の角半径
		/// @param br 右下の角半径
		/// @param bl 左下の角半径
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアス設定
		/// @return *this
		/// @see RectF::paintRounded
		const Rect& paintRounded(ImagePaintTarget dst, double tl, double tr, double br, double bl, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	paintRoundedFrame
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四隅別の角丸枠を画像に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param tl 左上の角半径
		/// @param tr 右上の角半径
		/// @param br 右下の角半径
		/// @param bl 左下の角半径
		/// @param thickness 中央配置の枠の太さ
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアス設定
		/// @return *this
		/// @see RectF::paintRoundedFrame
		const Rect& paintRoundedFrame(ImagePaintTarget dst, double tl, double tr, double br, double bl, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 四隅別の角丸枠を画像に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param tl 左上の角半径
		/// @param tr 右上の角半径
		/// @param br 右下の角半径
		/// @param bl 左下の角半径
		/// @param innerThickness 内側の太さ
		/// @param outerThickness 外側の太さ
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアス設定
		/// @return *this
		/// @see RectF::paintRoundedFrame
		const Rect& paintRoundedFrame(ImagePaintTarget dst, double tl, double tr, double br, double bl, double innerThickness, double outerThickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwriteRounded
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四隅別の角丸長方形を画像に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param tl 左上の角半径
		/// @param tr 右上の角半径
		/// @param br 右下の角半径
		/// @param bl 左下の角半径
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアス設定
		/// @return *this
		/// @see RectF::overwriteRounded
		const Rect& overwriteRounded(MutableImageView dst, double tl, double tr, double br, double bl, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwriteRoundedFrame
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四隅別の角丸枠を画像に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param tl 左上の角半径
		/// @param tr 右上の角半径
		/// @param br 右下の角半径
		/// @param bl 左下の角半径
		/// @param thickness 中央配置の枠の太さ
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアス設定
		/// @return *this
		/// @see RectF::overwriteRoundedFrame
		const Rect& overwriteRoundedFrame(MutableImageView dst, double tl, double tr, double br, double bl, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 四隅別の角丸枠を画像に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param tl 左上の角半径
		/// @param tr 右上の角半径
		/// @param br 右下の角半径
		/// @param bl 左下の角半径
		/// @param innerThickness 内側の太さ
		/// @param outerThickness 外側の太さ
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアス設定
		/// @return *this
		/// @see RectF::overwriteRoundedFrame
		const Rect& overwriteRoundedFrame(MutableImageView dst, double tl, double tr, double br, double bl, double innerThickness, double outerThickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	draw
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形を描きます。
		/// @param color 色
		/// @return *this
		const Rect& draw(const ColorF& color = Palette::White) const;

		/// @brief 長方形を描きます。
		/// @param colors 左上、右上、右下、左下の各頂点の色
		/// @remark 描画時には 2 つの三角形に分割されるため、斜め方向のグラデーションは方向によってグラデーションのかかり方が変わります。上下、左右方向のグラデーションには影響しません。
		/// @return *this
		const Rect& draw(const std::array<ColorF, 4>& colors) const;

		/// @brief 長方形を描きます。
		/// @param colors 左上、右上、右下、左下の各頂点の色
		/// @remark 描画時には 2 つの三角形に分割されるため、斜め方向のグラデーションは方向によってグラデーションのかかり方が変わります。上下、左右方向のグラデーションには影響しません。
		/// @return *this
		const Rect& draw(std::span<const ColorF, 4> colors) const;

		/// @brief 長方形を描きます。
		/// @param topColor 長方形の上側の色
		/// @param bottomColor 長方形の下側の色
		/// @remark `rect.draw(Arg::top = ColorF{ 0.0 }, Arg::bottom = ColorF{ 1.0 })` のように呼びます。
		/// @return *this
		const Rect& draw(Arg::top_<ColorF> topColor, Arg::bottom_<ColorF> bottomColor) const;

		/// @brief 長方形を描きます。
		/// @param leftColor 長方形の左側の色
		/// @param rightColor 長方形の右側の色
		/// @remark `rect.draw(Arg::left = ColorF{ 0.0 }, Arg::right = ColorF{ 1.0 })` のように呼びます。
		/// @return *this
		const Rect& draw(Arg::left_<ColorF> leftColor, Arg::right_<ColorF> rightColor) const;

		/// @brief 長方形を描きます。
		/// @param topLeftColor 長方形の左上の色
		/// @param bottomRightColor 長方形の右下の色
		/// @remark `rect.draw(Arg::topLeft = ColorF{ 0.0 }, Arg::bottomRight = ColorF{ 1.0 })` のように呼びます。
		/// @return *this
		const Rect& draw(Arg::topLeft_<ColorF> topLeftColor, Arg::bottomRight_<ColorF> bottomRightColor) const;

		/// @brief 長方形を描きます。
		/// @param topRightColor 長方形の右上の色
		/// @param bottomLeftColor 長方形の左下の色
		/// @remark `rect.draw(Arg::topRight = ColorF{ 0.0 }, Arg::bottomLeft = ColorF{ 1.0 })` のように呼びます。
		/// @return 
		const Rect& draw(Arg::topRight_<ColorF> topRightColor, Arg::bottomLeft_<ColorF> bottomLeftColor) const;

		/// @brief 長方形を描きます。
		/// @param brush 模様またはグラデーション
		/// @return *this
		const Rect& draw(const Brush2D& brush) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawRounded
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四隅の半径を指定して角丸長方形を描きます。
		/// @param tl 左上の角の半径
		/// @param tr 右上の角の半径
		/// @param br 右下の角の半径
		/// @param bl 左下の角の半径
		/// @param color 色
		/// @see @ref rectf_draw_rounded "半径の調整と入力条件"
		/// @return *this
		const Rect& drawRounded(double tl, double tr, double br, double bl, const ColorF& color = Palette::White) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawRoundedFrame
		//
		////////////////////////////////////////////////////////////////

		/// @brief 四隅の半径を指定して角丸長方形の枠を描きます。
		/// @param tl 左上の角の半径
		/// @param tr 右上の角の半径
		/// @param br 右下の角の半径
		/// @param bl 左下の角の半径
		/// @param thickness 基準の輪郭から内外へ半分ずつ広がる枠の太さ。0 以下なら描きません。
		/// @param color 色
		/// @see @ref rectf_draw_rounded_frame "半径の調整と入力条件"
		/// @return *this
		const Rect& drawRoundedFrame(double tl, double tr, double br, double bl, double thickness = 1.0, const ColorF& color = Palette::White) const;

		/// @brief 四隅の半径と内外の太さを指定して角丸長方形の枠を描きます。
		/// @param tl 左上の角の半径
		/// @param tr 右上の角の半径
		/// @param br 右下の角の半径
		/// @param bl 左下の角の半径
		/// @param innerThickness 基準の輪郭から内側方向への枠の太さ
		/// @param outerThickness 基準の輪郭から外側方向への枠の太さ
		/// @param color 色
		/// @see @ref rectf_draw_rounded_frame "半径の調整と入力条件"
		/// @return *this
		const Rect& drawRoundedFrame(double tl, double tr, double br, double bl, double innerThickness, double outerThickness, const ColorF& color = Palette::White) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawFrame
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形の枠を描きます。
		/// @param thickness 枠の太さ（ピクセル）
		/// @param color 色
		/// @return *this
		const Rect& drawFrame(double thickness = 1.0, const ColorF& color = Palette::White) const;

		/// @brief 長方形の枠を描きます。
		/// @param thickness 枠の太さ（ピクセル）
		/// @param innerColor 内側の色
		/// @param outerColor 外側の色
		/// @return *this
		const Rect& drawFrame(double thickness, const ColorF& innerColor, const ColorF& outerColor) const;

		/// @brief 長方形の枠を描きます。
		/// @param thickness 枠の太さ（ピクセル）
		/// @param topColor 上側の色
		/// @param bottomColor 下側の色
		/// @return *this
		const Rect& drawFrame(double thickness, Arg::top_<ColorF> topColor, Arg::bottom_<ColorF> bottomColor) const;

		/// @brief 長方形の枠を描きます。
		/// @param thickness 枠の太さ（ピクセル）
		/// @param leftColor 左側の色
		/// @param rightColor 右側の色
		/// @return *this
		const Rect& drawFrame(double thickness, Arg::left_<ColorF> leftColor, Arg::right_<ColorF> rightColor) const;

		/// @brief 長方形の枠を描きます。
		/// @param innerThickness 基準の長方形から内側方向への枠の太さ（ピクセル）
		/// @param outerThickness 基準の長方形から外側方向への枠の太さ（ピクセル）
		/// @param color 色
		/// @return *this
		const Rect& drawFrame(double innerThickness, double outerThickness, const ColorF& color = Palette::White) const;

		/// @brief 長方形の枠を描きます。
		/// @param innerThickness 基準の長方形から内側方向への枠の太さ（ピクセル）
		/// @param outerThickness 基準の長方形から外側方向への枠の太さ（ピクセル）
		/// @param innerColor 内側の色
		/// @param outerColor 外側の色
		/// @return *this
		const Rect& drawFrame(double innerThickness, double outerThickness, const ColorF& innerColor, const ColorF& outerColor) const;

		/// @brief 長方形の枠を描きます。
		/// @param innerThickness 基準の長方形から内側方向への枠の太さ（ピクセル）
		/// @param outerThickness 基準の長方形から外側方向への枠の太さ（ピクセル）
		/// @param topColor 上側の色
		/// @param bottomColor 下側の色
		/// @return *this
		const Rect& drawFrame(double innerThickness, double outerThickness, Arg::top_<ColorF> topColor, Arg::bottom_<ColorF> bottomColor) const;

		/// @brief 長方形の枠を描きます。
		/// @param innerThickness 基準の長方形から内側方向への枠の太さ（ピクセル）
		/// @param outerThickness 基準の長方形から外側方向への枠の太さ（ピクセル）
		/// @param leftColor 左側の色
		/// @param rightColor 右側の色
		/// @return *this
		const Rect& drawFrame(double innerThickness, double outerThickness, Arg::left_<ColorF> leftColor, Arg::right_<ColorF> rightColor) const;

		/// @brief 長方形の枠を描きます。
		/// @param thickness 枠の太さ（ピクセル）
		/// @param brush 模様またはグラデーション
		/// @return *this
		const Rect& drawFrame(double thickness, const Brush2D& brush) const;

		/// @brief 長方形の枠を描きます。
		/// @param innerThickness 基準の長方形から内側方向への枠の太さ（ピクセル）
		/// @param outerThickness 基準の長方形から外側方向への枠の太さ（ピクセル）
		/// @param brush 模様またはグラデーション
		/// @return *this
		const Rect& drawFrame(double innerThickness, double outerThickness, const Brush2D& brush) const;

		/// @brief 長方形の枠を描きます。
		/// @param thickness 枠の太さ（ピクセル）
		/// @param linePattern 線のパターン
		/// @param color 色
		/// @return *this
		const Rect& drawFrame(double thickness, LinePattern linePattern, const ColorF& color = Palette::White) const;

		/// @brief 長方形の枠を描きます。
		/// @param innerThickness 基準の長方形から内側方向への枠の太さ（ピクセル）
		/// @param outerThickness 基準の長方形から外側方向への枠の太さ（ピクセル）
		/// @param linePattern 線のパターン
		/// @param color 色
		/// @return *this
		const Rect& drawFrame(double innerThickness, double outerThickness, LinePattern linePattern, const ColorF& color = Palette::White) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawDashedFrame
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形の破線を描きます。
		/// @param thickness 枠の太さ（ピクセル）
		/// @param style 破線のスタイル
		/// @param color 色
		/// @return *this
		const Rect& drawDashedFrame(double thickness, const RectangularDashStyle& style = {}, const ColorF& color = Palette::White) const;

		/// @brief 長方形の破線を描きます。
		/// @param innerThickness 基準の長方形から内側方向への枠の太さ（ピクセル）
		/// @param outerThickness 基準の長方形から外側方向への枠の太さ（ピクセル）
		/// @param style 破線のスタイル
		/// @param color 色
		/// @return *this
		const Rect& drawDashedFrame(double innerThickness, double outerThickness, const RectangularDashStyle& style = {}, const ColorF& color = Palette::White) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawShadow
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形の影だけを描きます。
		/// @param offset 本体から影をずらす量（ピクセル）
		/// @param blur 輪郭の内外を合わせたぼかしの幅（ピクセル）。0 以下ならぼかしません。
		/// @param spread 各辺を外側に広げる量（ピクセル）。負の値で縮めます。
		/// @param color 影の色
		/// @param fill 影の中央部を塗りつぶすか
		/// @return *this
		/// @see @ref shadow_skip_fill "RectF::drawShadow() の共通仕様と使用例"
		const Rect& drawShadow(const Vec2& offset, double blur, double spread = 0.0, const ColorF& color = ColorF{ 0.0, 0.5 }, bool fill = true) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawGlow
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形の光彩だけを加算描画します。
		/// @param blur 輪郭の内外を合わせたぼかしの幅（ピクセル）。0 以下ならぼかしません。
		/// @param color 光の色
		/// @param intensity 光の強度。0 以下なら描きません。
		/// @param spread 各辺を外側に広げる量（ピクセル）。負の値で縮めます。
		/// @return `*this`
		/// @see @ref shape_glow "RectF::drawGlow() の共通仕様と使用例"
		const Rect& drawGlow(double blur, const ColorF& color, double intensity = 1.0, double spread = 0.0) const;

		////////////////////////////////////////////////////////////////
		//
		//	operator ()
		//
		////////////////////////////////////////////////////////////////

		/// @brief テクスチャを長方形に貼り付けた TexturedQuad を返します。
		/// @param texture テクスチャ
		/// @return TexturedQuad
		[[nodiscard]]
		TexturedQuad operator ()(const Texture& texture) const;

		/// @brief テクスチャ領域を長方形に貼り付けた TexturedQuad を返します。
		/// @param textureRegion テクスチャ領域
		/// @return TexturedQuad
		[[nodiscard]]
		TexturedQuad operator ()(const TextureRegion& textureRegion) const;

		////////////////////////////////////////////////////////////////
		//
		//	Empty
		//
		////////////////////////////////////////////////////////////////

		/// @brief 空の長方形を返します。
		/// @return 空の長方形 (`Rect{ 0, 0, 0, 0 }`)
		[[nodiscard]]
		static constexpr Rect Empty() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	FromPoints
		//
		////////////////////////////////////////////////////////////////

		/// @brief 対角線上の 2 点の座標をもとに長方形を作成します。
		/// @param a 対角線をなす座標の 1 つ
		/// @param b 対角線をなす座標の 1 つ
		/// @return 作成した長方形
		[[nodiscard]]
		static constexpr Rect FromPoints(position_type a, position_type b) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator <<
		//
		////////////////////////////////////////////////////////////////

		/// @brief 出力ストリームに Rect の内容を出力します。
		/// @tparam CharType 出力ストリームの文字型
		/// @param output 出力ストリーム
		/// @param value Rect
		/// @return 出力ストリーム
		template <class CharType>
		friend std::basic_ostream<CharType>& operator <<(std::basic_ostream<CharType>& output, const Rect& value)
		{
			return output << CharType('(')
				<< value.x << CharType(',') << CharType(' ')
				<< value.y << CharType(',') << CharType(' ')
				<< value.w << CharType(',') << CharType(' ')
				<< value.h << CharType(')');
		}

		////////////////////////////////////////////////////////////////
		//
		//	operator >>
		//
		////////////////////////////////////////////////////////////////

		/// @brief 入力ストリームから Rect の内容を読み込みます。
		/// @tparam CharType 入力ストリームの文字型
		/// @param input 入力ストリーム
		/// @param value Rect の格納先
		/// @return 入力ストリーム
		template <class CharType>
		friend std::basic_istream<CharType>& operator >>(std::basic_istream<CharType>& input, Rect& value)
		{
			CharType unused;
			return input >> unused
				>> value.x >> unused
				>> value.y >> unused
				>> value.w >> unused
				>> value.h >> unused;
		}

		////////////////////////////////////////////////////////////////
		//
		//	Formatter
		//
		////////////////////////////////////////////////////////////////

		/// @brief Rect を文字列に変換します。
		/// @param formatData 文字列バッファ
		/// @param value Rect
		/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
		friend void Formatter(FormatData& formatData, const Rect& value);

	private:

		[[noreturn]]
		static void ThrowVertexAtIndexOutOfRange();

		[[noreturn]]
		static void ThrowSideAtIndexOutOfRange();

		[[noreturn]]
		static void ThrowTriangleAtIndexOutOfRange();
	};
}

////////////////////////////////////////////////////////////////
//
//	fmt
//
////////////////////////////////////////////////////////////////

template <>
struct fmt::formatter<s3d::Rect>
{
	std::string tag;

	constexpr auto parse(format_parse_context& ctx)
	{
		return s3d::FmtHelper::GetFormatTag(tag, ctx);
	}

	format_context::iterator format(const s3d::Rect& value, format_context& ctx) const;
};

template <>
struct fmt::formatter<s3d::Rect, s3d::char32>
{
	std::u32string tag;

	s3d::ParseContext::iterator parse(s3d::ParseContext& ctx);

	s3d::BufferContext::iterator format(const s3d::Rect& value, s3d::BufferContext& ctx) const;
};

////////////////////////////////////////////////////////////////
//
//	std::hash
//
////////////////////////////////////////////////////////////////

template <>
struct std::hash<s3d::Rect>
{
	[[nodiscard]]
	size_t operator ()(const s3d::Rect& value) const noexcept
	{
		return value.hash();
	}
};

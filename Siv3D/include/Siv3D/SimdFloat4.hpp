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
# include "SIMDMath.hpp"

namespace s3d
{
	struct FormatData;

	////////////////////////////////////////////////////////////////
	//
	//	SimdFloat4
	//
	////////////////////////////////////////////////////////////////

	/// @brief SIMD 対応の 4 要素ベクトル
	struct SimdFloat4
	{
		/// @brief ベクトルの内部表現
		aligned_float4 vec;

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デフォルトコンストラクタ
		[[nodiscard]]
		SimdFloat4() = default;

		/// @brief コピーコンストラクタ
		/// @param other コピーするベクトル
		[[nodiscard]]
		SimdFloat4(const SimdFloat4& other) = default;

		/// @brief 全ての成分が同じ値のベクトルを作成します。
		/// @param xyzw 各成分の値
		[[nodiscard]]
		explicit SimdFloat4(float xyzw) noexcept;

		/// @brief ベクトルを作成します。
		/// @param x x 成分
		/// @param y y 成分
		/// @param z z 成分
		/// @param w w 成分
		[[nodiscard]]
		SimdFloat4(float x, float y, float z, float w) noexcept;

		/// @brief ベクトルを作成します。
		/// @param _x x 成分
		/// @param _y y 成分
		/// @param _z z 成分
		/// @param _w w 成分
		[[nodiscard]]
		SimdFloat4(Concept::Arithmetic auto _x, Concept::Arithmetic auto _y, Concept::Arithmetic auto _z, Concept::Arithmetic auto _w) noexcept;

		/// @brief ベクトルを作成します。
		/// @tparam U ベクトルの要素の型
		/// @param xy x, y 成分
		/// @param _z z 成分
		/// @param _w w 成分
		template <Concept::FloatingPoint U>
		[[nodiscard]]
		SimdFloat4(const Vector2D<U>& xy, Concept::Arithmetic auto _z, Concept::Arithmetic auto _w) noexcept;

		/// @brief ベクトルを作成します。
		/// @tparam U ベクトルの要素の型
		/// @param _x x 成分
		/// @param yz y, z 成分
		/// @param _w w 成分
		template <Concept::FloatingPoint U>
		[[nodiscard]]
		SimdFloat4(Concept::Arithmetic auto _x, const Vector2D<U>& yz, Concept::Arithmetic auto _w) noexcept;

		/// @brief ベクトルを作成します。
		/// @tparam U ベクトルの要素の型
		/// @param _x x 成分
		/// @param _y y 成分
		/// @param zw z, w 成分
		template <Concept::FloatingPoint U>
		[[nodiscard]]
		SimdFloat4(Concept::Arithmetic auto _x, Concept::Arithmetic auto _y, const Vector2D<U>& zw) noexcept;

		/// @brief ベクトルを作成します。
		/// @tparam U 一方のベクトルの要素の型
		/// @tparam V もう一方のベクトルの要素の型
		/// @param xy x, y 成分
		/// @param zw z, w 成分
		template <Concept::FloatingPoint U, Concept::FloatingPoint V>
		[[nodiscard]]
		SimdFloat4(const Vector2D<U>& xy, const Vector2D<V>& zw) noexcept;

		/// @brief 3 要素ベクトルから、w 成分が 0 のベクトルを作成します。
		/// @param xyz x, y, z 成分
		[[nodiscard]]
		explicit SimdFloat4(const Float3& xyz) noexcept;

		/// @brief 3 要素ベクトルから、w 成分が 0 のベクトルを作成します。
		/// @param xyz x, y, z 成分
		[[nodiscard]]
		explicit SimdFloat4(const Vec3& xyz) noexcept;

		/// @brief 3 要素ベクトルと w 成分からベクトルを作成します。
		/// @param xyz x, y, z 成分
		/// @param _w w 成分
		[[nodiscard]]
		SimdFloat4(const Float3& xyz, Concept::Arithmetic auto _w) noexcept;

		/// @brief 3 要素ベクトルと w 成分からベクトルを作成します。
		/// @param xyz x, y, z 成分
		/// @param _w w 成分
		[[nodiscard]]
		SimdFloat4(const Vec3& xyz, Concept::Arithmetic auto _w) noexcept;

		/// @brief ベクトルを作成します。
		/// @tparam U ベクトルの要素の型
		/// @param xyz x, y, z 成分
		/// @param _w w 成分
		template <Concept::FloatingPoint U>
		[[nodiscard]]
		SimdFloat4(const Vector3D<U>& xyz, Concept::Arithmetic auto _w) noexcept;

		/// @brief ベクトルを作成します。
		/// @tparam U ベクトルの要素の型
		/// @param _x x 成分
		/// @param yzw y, z, w 成分
		template <Concept::FloatingPoint U>
		[[nodiscard]]
		SimdFloat4(Concept::Arithmetic auto _x, const Vector3D<U>& yzw) noexcept;

		/// @brief ベクトルを作成します。
		/// @param xyzw 各成分の値
		[[nodiscard]]
		SimdFloat4(Float4 xyzw) noexcept;

		/// @brief ベクトルを作成します。
		/// @param xyzw 各成分の値
		[[nodiscard]]
		SimdFloat4(Vec4 xyzw) noexcept;

		/// @brief ベクトルを作成します。
		/// @param xyzw 各成分の値
		[[nodiscard]]
		SimdFloat4(aligned_float4 xyzw) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator =
		//
		////////////////////////////////////////////////////////////////

		/// @brief ベクトルをコピー代入します。
		/// @param other コピーするベクトル
		/// @return *this
		SimdFloat4& operator =(const SimdFloat4& other) = default;

		////////////////////////////////////////////////////////////////
		//
		//	operator +
		//
		////////////////////////////////////////////////////////////////

		/// @brief ベクトルをそのまま返します。
		/// @param v ベクトル
		/// @return 引数と同じベクトル
		[[nodiscard]]
		friend SimdFloat4 SIV3D_VECTOR_CALL operator +(SimdFloat4 v) noexcept
		{
			return v;
		}

		/// @brief 2 つのベクトルの各成分同士を加算した結果を返します。
		/// @param lhs 一方のベクトル
		/// @param rhs もう一方のベクトル
		/// @return 加算した結果
		[[nodiscard]]
		friend SimdFloat4 SIV3D_VECTOR_CALL operator +(SimdFloat4 lhs, SimdFloat4 rhs) noexcept
		{
			return DirectX::XMVectorAdd(lhs.vec, rhs.vec);
		}

		////////////////////////////////////////////////////////////////
		//
		//	operator -
		//
		////////////////////////////////////////////////////////////////

		/// @brief 各成分の符号を反転したベクトルを返します。
		/// @param v ベクトル
		/// @return 各成分の符号を反転したベクトル
		[[nodiscard]]
		friend SimdFloat4 SIV3D_VECTOR_CALL operator -(SimdFloat4 v) noexcept
		{
			return DirectX::XMVectorNegate(v.vec);
		}

		/// @brief 2 つのベクトルの各成分同士を減算した結果を返します。
		/// @param lhs 一方のベクトル
		/// @param rhs もう一方のベクトル
		/// @return 減算した結果
		[[nodiscard]]
		friend SimdFloat4 SIV3D_VECTOR_CALL operator -(SimdFloat4 lhs, SimdFloat4 rhs) noexcept
		{
			return DirectX::XMVectorSubtract(lhs.vec, rhs.vec);
		}

		////////////////////////////////////////////////////////////////
		//
		//	operator *
		//
		////////////////////////////////////////////////////////////////

		/// @brief ベクトルの各成分にスカラーを乗算した結果を返します。
		/// @param v ベクトル
		/// @param s スカラー
		/// @return 乗算した結果
		[[nodiscard]]
		friend SimdFloat4 SIV3D_VECTOR_CALL operator *(SimdFloat4 v, float s) noexcept
		{
			return DirectX::XMVectorScale(v.vec, s);
		}

		/// @brief ベクトルの各成分にスカラーを乗算した結果を返します。
		/// @param s スカラー
		/// @param v ベクトル
		/// @return 乗算した結果
		[[nodiscard]]
		friend SimdFloat4 SIV3D_VECTOR_CALL operator *(float s, SimdFloat4 v) noexcept
		{
			return DirectX::XMVectorScale(v.vec, s);
		}

		/// @brief 2 つのベクトルの各成分同士を乗算した結果を返します。
		/// @param lhs 一方のベクトル
		/// @param rhs もう一方のベクトル
		/// @return 乗算した結果
		[[nodiscard]]
		friend SimdFloat4 SIV3D_VECTOR_CALL operator *(SimdFloat4 lhs, SimdFloat4 rhs) noexcept
		{
			return DirectX::XMVectorMultiply(lhs.vec, rhs.vec);
		}

		////////////////////////////////////////////////////////////////
		//
		//	operator /
		//
		////////////////////////////////////////////////////////////////

		/// @brief ベクトルの各成分をスカラーで除算した結果を返します。
		/// @param v ベクトル
		/// @param s スカラー
		/// @return 除算した結果
		[[nodiscard]]
		friend SimdFloat4 SIV3D_VECTOR_CALL operator /(SimdFloat4 v, float s) noexcept
		{
			return DirectX::XMVectorDivide(v.vec, DirectX::XMVectorReplicate(s));
		}

		/// @brief 2 つのベクトルの各成分同士を除算した結果を返します。
		/// @param lhs 一方のベクトル
		/// @param rhs もう一方のベクトル
		/// @return 除算した結果
		[[nodiscard]]
		friend SimdFloat4 SIV3D_VECTOR_CALL operator /(SimdFloat4 lhs, SimdFloat4 rhs) noexcept
		{
			return DirectX::XMVectorDivide(lhs.vec, rhs.vec);
		}

		////////////////////////////////////////////////////////////////
		//
		//	operator +=
		//
		////////////////////////////////////////////////////////////////

		/// @brief ベクトルの各成分を加算します。
		/// @param v 加算するベクトル
		/// @return *this
		SimdFloat4& SIV3D_VECTOR_CALL operator +=(SimdFloat4 v) & noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator -=
		//
		////////////////////////////////////////////////////////////////

		/// @brief ベクトルの各成分を減算します。
		/// @param v 減算するベクトル
		/// @return *this
		SimdFloat4& SIV3D_VECTOR_CALL operator -=(SimdFloat4 v) & noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator *=
		//
		////////////////////////////////////////////////////////////////

		/// @brief ベクトルの各成分にスカラーを乗算します。
		/// @param s スカラー
		/// @return *this
		SimdFloat4& SIV3D_VECTOR_CALL operator *=(float s) & noexcept;

		/// @brief ベクトルの各成分を乗算します。
		/// @param v 乗算するベクトル
		/// @return *this
		SimdFloat4& SIV3D_VECTOR_CALL operator *=(SimdFloat4 v) & noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator /=
		//
		////////////////////////////////////////////////////////////////

		/// @brief ベクトルの各成分をスカラーで除算します。
		/// @param s スカラー
		/// @return *this
		SimdFloat4& SIV3D_VECTOR_CALL operator /=(float s) & noexcept;

		/// @brief ベクトルの各成分を除算します。
		/// @param v 除算するベクトル
		/// @return *this
		SimdFloat4& SIV3D_VECTOR_CALL operator /=(SimdFloat4 v) & noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator ==
		//
		////////////////////////////////////////////////////////////////

		/// @brief 2 つのベクトルが等しいかを返します。
		/// @param lhs 一方のベクトル
		/// @param rhs もう一方のベクトル
		/// @return 2 つのベクトルが等しい場合 true, それ以外の場合は false
		[[nodiscard]]
		friend bool SIV3D_VECTOR_CALL operator ==(SimdFloat4 lhs, SimdFloat4 rhs) noexcept
		{
			return DirectX::XMVector4Equal(lhs.vec, rhs.vec);
		}

		////////////////////////////////////////////////////////////////
		//
		//	epsilonEquals
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した別のベクトルとの各成分の差の絶対値が epsilon 以下であるかを返します。
		/// @param other 別のベクトル
		/// @param epsilon 差の絶対値の許容量
		/// @return 別のベクトルとの各成分の差の絶対値が epsilon 以下である場合 true, それ以外の場合は false
		[[nodiscard]]
		bool SIV3D_VECTOR_CALL epsilonEquals(SimdFloat4 other, float epsilon) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator aligned_float4
		//
		////////////////////////////////////////////////////////////////

		/// @brief aligned_float4 に変換します。
		/// @return 変換した値
		/// @remark DirectXMath の関数にそのまま渡せるようにするための暗黙の変換です。
		[[nodiscard]]
		operator aligned_float4() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	toFloat3
		//
		////////////////////////////////////////////////////////////////

		/// @brief x, y, z 成分から Float3 を作成して返します。
		/// @return Float3{ x, y, z }
		[[nodiscard]]
		Float3 toFloat3() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	toFloat4
		//
		////////////////////////////////////////////////////////////////

		/// @brief Float4 を作成して返します。
		/// @return Float4{ x, y, z, w }
		[[nodiscard]]
		Float4 toFloat4() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	elem
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したインデックスの成分を返します。
		/// @param index インデックス
		/// @return 指定したインデックスの成分。index が範囲外の場合は 0
		/// @remark index が 0 の場合は x, 1 の場合は y, 2 の場合は z, 3 の場合は w を返します。
		[[nodiscard]]
		float elem(size_t index) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	getX
		//
		////////////////////////////////////////////////////////////////

		/// @brief x 成分を返します。
		/// @return x 成分
		[[nodiscard]]
		float getX() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	getY
		//
		////////////////////////////////////////////////////////////////

		/// @brief y 成分を返します。
		/// @return y 成分
		[[nodiscard]]
		float getY() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	getZ
		//
		////////////////////////////////////////////////////////////////

		/// @brief z 成分を返します。
		/// @return z 成分
		[[nodiscard]]
		float getZ() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	getW
		//
		////////////////////////////////////////////////////////////////

		/// @brief w 成分を返します。
		/// @return w 成分
		[[nodiscard]]
		float getW() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isZero
		//
		////////////////////////////////////////////////////////////////

		/// @brief 全ての成分が 0 であるかを返します。
		/// @return 全ての成分が 0 である場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isZero() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	hasNaN
		//
		////////////////////////////////////////////////////////////////

		/// @brief NaN である成分を持つかを返します。
		/// @return NaN である成分を持つ場合 true, それ以外の場合は false
		[[nodiscard]]
		bool hasNaN() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	hasInf
		//
		////////////////////////////////////////////////////////////////

		/// @brief 無限大である成分を持つかを返します。
		/// @return 無限大である成分を持つ場合 true, それ以外の場合は false
		[[nodiscard]]
		bool hasInf() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isFinite
		//
		////////////////////////////////////////////////////////////////

		/// @brief 全ての成分が有限値であるかを返します。
		/// @return 全ての成分が有限値である場合 true, NaN または無限大である成分を持つ場合は false
		[[nodiscard]]
		bool isFinite() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setZero
		//
		////////////////////////////////////////////////////////////////

		/// @brief 各成分を 0 にセットします。
		void setZero() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withX, withY, withZ, withW
		//
		////////////////////////////////////////////////////////////////

		/// @brief x 成分のみを変更した自身のコピーを返します。
		/// @param _x 新しい x 成分
		/// @return x 成分を変更したコピー
		[[nodiscard]]
		SimdFloat4 SIV3D_VECTOR_CALL withX(float _x) const noexcept;

		/// @brief y 成分のみを変更した自身のコピーを返します。
		/// @param _y 新しい y 成分
		/// @return y 成分を変更したコピー
		[[nodiscard]]
		SimdFloat4 SIV3D_VECTOR_CALL withY(float _y) const noexcept;

		/// @brief z 成分のみを変更した自身のコピーを返します。
		/// @param _z 新しい z 成分
		/// @return z 成分を変更したコピー
		[[nodiscard]]
		SimdFloat4 SIV3D_VECTOR_CALL withZ(float _z) const noexcept;

		/// @brief w 成分のみを変更した自身のコピーを返します。
		/// @param _w 新しい w 成分
		/// @return w 成分を変更したコピー
		[[nodiscard]]
		SimdFloat4 SIV3D_VECTOR_CALL withW(float _w) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setX
		//
		////////////////////////////////////////////////////////////////

		/// @brief x 成分を変更します。
		/// @param _x 新しい x 成分
		void setX(float _x) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setY
		//
		////////////////////////////////////////////////////////////////

		/// @brief y 成分を変更します。
		/// @param _y 新しい y 成分
		void setY(float _y) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setZ
		//
		////////////////////////////////////////////////////////////////

		/// @brief z 成分を変更します。
		/// @param _z 新しい z 成分
		void setZ(float _z) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setW
		//
		////////////////////////////////////////////////////////////////

		/// @brief w 成分を変更します。
		/// @param _w 新しい w 成分
		void setW(float _w) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	set
		//
		////////////////////////////////////////////////////////////////

		/// @brief 各成分を変更します。
		/// @param _x 新しい x 成分
		/// @param _y 新しい y 成分
		/// @param _z 新しい z 成分
		/// @param _w 新しい w 成分
		/// @return *this
		SimdFloat4& set(float _x, float _y, float _z, float _w) noexcept;

		/// @brief 各成分を変更します。
		/// @param xyzw 新しい値
		/// @return *this
		SimdFloat4& set(Float4 xyzw) noexcept;

		/// @brief 各成分を変更します。
		/// @param xyzw 新しい値
		/// @return *this
		SimdFloat4& SIV3D_VECTOR_CALL set(SimdFloat4 xyzw) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	movedBy
		//
		////////////////////////////////////////////////////////////////

		/// @brief 各成分に値を加算した自身のコピーを返します。
		/// @param _x x 成分の加算量
		/// @param _y y 成分の加算量
		/// @param _z z 成分の加算量
		/// @param _w w 成分の加算量
		/// @return 移動後のコピー
		[[nodiscard]]
		SimdFloat4 SIV3D_VECTOR_CALL movedBy(float _x, float _y, float _z, float _w) const noexcept;

		/// @brief 各成分に値を加算した自身のコピーを返します。
		/// @param v 加算量
		/// @return 移動後のコピー
		[[nodiscard]]
		SimdFloat4 SIV3D_VECTOR_CALL movedBy(SimdFloat4 v) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	moveBy
		//
		////////////////////////////////////////////////////////////////

		/// @brief 各成分に値を加算します。
		/// @param _x x 成分の加算量
		/// @param _y y 成分の加算量
		/// @param _z z 成分の加算量
		/// @param _w w 成分の加算量
		/// @return *this
		SimdFloat4& SIV3D_VECTOR_CALL moveBy(float _x, float _y, float _z, float _w) noexcept;

		/// @brief 各成分に値を加算します。
		/// @param v 加算量
		/// @return *this
		SimdFloat4& SIV3D_VECTOR_CALL moveBy(SimdFloat4 v) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withOffset
		//
		////////////////////////////////////////////////////////////////

		/// @brief 各成分に値を加算した自身のコピーを返します。
		/// @param _x x 成分の加算量
		/// @param _y y 成分の加算量
		/// @param _z z 成分の加算量
		/// @param _w w 成分の加算量
		/// @return 加算後のコピー
		[[nodiscard]]
		SimdFloat4 SIV3D_VECTOR_CALL withOffset(float _x, float _y, float _z, float _w) const noexcept;

		/// @brief 各成分に値を加算した自身のコピーを返します。
		/// @param v 加算量
		/// @return 加算後のコピー
		[[nodiscard]]
		SimdFloat4 SIV3D_VECTOR_CALL withOffset(SimdFloat4 v) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withOffsetX, withOffsetY, withOffsetZ, withOffsetW
		//
		////////////////////////////////////////////////////////////////

		/// @brief x 成分に値を加算した自身のコピーを返します。
		/// @param _x x 成分の加算量
		/// @return 加算後のコピー
		[[nodiscard]]
		SimdFloat4 SIV3D_VECTOR_CALL withOffsetX(float _x) const noexcept;

		/// @brief y 成分に値を加算した自身のコピーを返します。
		/// @param _y y 成分の加算量
		/// @return 加算後のコピー
		[[nodiscard]]
		SimdFloat4 SIV3D_VECTOR_CALL withOffsetY(float _y) const noexcept;

		/// @brief z 成分に値を加算した自身のコピーを返します。
		/// @param _z z 成分の加算量
		/// @return 加算後のコピー
		[[nodiscard]]
		SimdFloat4 SIV3D_VECTOR_CALL withOffsetZ(float _z) const noexcept;

		/// @brief w 成分に値を加算した自身のコピーを返します。
		/// @param _w w 成分の加算量
		/// @return 加算後のコピー
		[[nodiscard]]
		SimdFloat4 SIV3D_VECTOR_CALL withOffsetW(float _w) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	dot
		//
		////////////////////////////////////////////////////////////////

		/// @brief ベクトル同士の内積を返します。
		/// @param other もう一方のベクトル
		/// @return 内積
		[[nodiscard]]
		float SIV3D_VECTOR_CALL dot(SimdFloat4 other) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	length
		//
		////////////////////////////////////////////////////////////////

		/// @brief ベクトルの大きさ（長さ）を返します。
		/// @return ベクトルの大きさ（長さ）
		[[nodiscard]]
		float length() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	lengthSq
		//
		////////////////////////////////////////////////////////////////

		/// @brief ベクトルの大きさ（長さ）の二乗を返します。
		/// @return ベクトルの大きさ（長さ）の二乗
		/// @remark 平方根を計算しないため `length()` より高速です。
		[[nodiscard]]
		float lengthSq() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	invLength
		//
		////////////////////////////////////////////////////////////////

		/// @brief ベクトルの長さの逆数を返します。
		/// @return ベクトルの長さの逆数
		[[nodiscard]]
		float invLength() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	reciprocal
		//
		////////////////////////////////////////////////////////////////

		/// @brief 各成分の逆数からなるベクトルを返します。
		/// @return 各成分の逆数からなるベクトル
		[[nodiscard]]
		SimdFloat4 SIV3D_VECTOR_CALL reciprocal() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	fastReciprocal
		//
		////////////////////////////////////////////////////////////////

		/// @brief 各成分の逆数の近似値からなるベクトルを返します。
		/// @return 各成分の逆数の近似値からなるベクトル
		/// @remark `reciprocal()` より高速ですが、精度が低下します。
		[[nodiscard]]
		SimdFloat4 SIV3D_VECTOR_CALL fastReciprocal() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	sqrt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 各成分の平方根からなるベクトルを返します。
		/// @return 各成分の平方根からなるベクトル
		[[nodiscard]]
		SimdFloat4 SIV3D_VECTOR_CALL sqrt() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	fastSqrt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 各成分の平方根の近似値からなるベクトルを返します。
		/// @return 各成分の平方根の近似値からなるベクトル
		/// @remark `sqrt()` より高速ですが、精度が低下します。
		[[nodiscard]]
		SimdFloat4 SIV3D_VECTOR_CALL fastSqrt() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	rsqrt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 各成分の平方根の逆数からなるベクトルを返します。
		/// @return 各成分の平方根の逆数からなるベクトル
		[[nodiscard]]
		SimdFloat4 SIV3D_VECTOR_CALL rsqrt() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	fastRsqrt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 各成分の平方根の逆数の近似値からなるベクトルを返します。
		/// @return 各成分の平方根の逆数の近似値からなるベクトル
		/// @remark `rsqrt()` より高速ですが、精度が低下します。
		[[nodiscard]]
		SimdFloat4 SIV3D_VECTOR_CALL fastRsqrt() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	normalize
		//
		////////////////////////////////////////////////////////////////

		/// @brief ベクトルの長さを 1 にします。ゼロベクトルはそのままです。
		/// @return *this
		SimdFloat4& SIV3D_VECTOR_CALL normalize() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	normalized
		//
		////////////////////////////////////////////////////////////////

		/// @brief 正規化した（大きさを 1 にした）ベクトルを返します。
		/// @return 長さ 1 のベクトル。元がゼロベクトルの場合はゼロベクトル
		[[nodiscard]]
		SimdFloat4 SIV3D_VECTOR_CALL normalized() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	lerp
		//
		////////////////////////////////////////////////////////////////

		/// @brief 別のベクトルとの線形補間を返します。
		/// @param other 別のベクトル
		/// @param f 補間係数
		/// @return 線形補間した結果
		[[nodiscard]]
		SimdFloat4 SIV3D_VECTOR_CALL lerp(SimdFloat4 other, float f) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	xy, yz, zw
		//
		////////////////////////////////////////////////////////////////

		/// @brief Float2{ x, y } を返します。
		/// @return Float2{ x, y }
		[[nodiscard]]
		Float2 xy() const noexcept;

		/// @brief Float2{ y, z } を返します。
		/// @return Float2{ y, z }
		[[nodiscard]]
		Float2 yz() const noexcept;

		/// @brief Float2{ z, w } を返します。
		/// @return Float2{ z, w }
		[[nodiscard]]
		Float2 zw() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	xyz, yzw
		//
		////////////////////////////////////////////////////////////////

		/// @brief Float3{ x, y, z } を返します。
		/// @return Float3{ x, y, z }
		[[nodiscard]]
		Float3 xyz() const noexcept;

		/// @brief Float3{ y, z, w } を返します。
		/// @return Float3{ y, z, w }
		[[nodiscard]]
		Float3 yzw() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	xyz0, xyz1
		//
		////////////////////////////////////////////////////////////////

		/// @brief w 成分を 0 にしたベクトル SimdFloat4{ x, y, z, 0 } を返します。
		/// @return SimdFloat4{ x, y, z, 0 }
		[[nodiscard]]
		SimdFloat4 SIV3D_VECTOR_CALL xyz0() const noexcept;

		/// @brief w 成分を 1 にしたベクトル SimdFloat4{ x, y, z, 1 } を返します。
		/// @return SimdFloat4{ x, y, z, 1 }
		[[nodiscard]]
		SimdFloat4 SIV3D_VECTOR_CALL xyz1() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	xyzw, xxxx, yyyy, zzzz, wwww, wzyx
		//
		////////////////////////////////////////////////////////////////

		/// @brief SimdFloat4{ x, y, z, w } を返します。
		/// @return SimdFloat4{ x, y, z, w }
		[[nodiscard]]
		SimdFloat4 SIV3D_VECTOR_CALL xyzw() const noexcept;

		/// @brief SimdFloat4{ x, x, x, x } を返します。
		/// @return SimdFloat4{ x, x, x, x }
		[[nodiscard]]
		SimdFloat4 SIV3D_VECTOR_CALL xxxx() const noexcept;

		/// @brief SimdFloat4{ y, y, y, y } を返します。
		/// @return SimdFloat4{ y, y, y, y }
		[[nodiscard]]
		SimdFloat4 SIV3D_VECTOR_CALL yyyy() const noexcept;

		/// @brief SimdFloat4{ z, z, z, z } を返します。
		/// @return SimdFloat4{ z, z, z, z }
		[[nodiscard]]
		SimdFloat4 SIV3D_VECTOR_CALL zzzz() const noexcept;

		/// @brief SimdFloat4{ w, w, w, w } を返します。
		/// @return SimdFloat4{ w, w, w, w }
		[[nodiscard]]
		SimdFloat4 SIV3D_VECTOR_CALL wwww() const noexcept;

		/// @brief SimdFloat4{ w, z, y, x } を返します。
		/// @return SimdFloat4{ w, z, y, x }
		[[nodiscard]]
		SimdFloat4 SIV3D_VECTOR_CALL wzyx() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Zero
		//
		////////////////////////////////////////////////////////////////

		/// @brief ゼロベクトル SimdFloat4{ 0, 0, 0, 0 } を返します。
		/// @return SimdFloat4{ 0, 0, 0, 0 }
		[[nodiscard]]
		static SimdFloat4 SIV3D_VECTOR_CALL Zero() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	One
		//
		////////////////////////////////////////////////////////////////

		/// @brief 全ての成分が 1 のベクトル SimdFloat4{ 1, 1, 1, 1 } を返します。
		/// @return SimdFloat4{ 1, 1, 1, 1 }
		[[nodiscard]]
		static SimdFloat4 SIV3D_VECTOR_CALL One() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	NaN
		//
		////////////////////////////////////////////////////////////////

		/// @brief 全ての成分が NaN のベクトル SimdFloat4{ NaN, NaN, NaN, NaN } を返します。
		/// @return SimdFloat4{ NaN, NaN, NaN, NaN }
		[[nodiscard]]
		static SimdFloat4 SIV3D_VECTOR_CALL NaN() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	All
		//
		////////////////////////////////////////////////////////////////

		/// @brief 全ての成分が value のベクトル SimdFloat4{ value, value, value, value } を返します。
		/// @param value 成分の値
		/// @return SimdFloat4{ value, value, value, value }
		[[nodiscard]]
		static SimdFloat4 SIV3D_VECTOR_CALL All(float value = 1.0f) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	UnitX, UnitY, UnitZ, UnitW
		//
		////////////////////////////////////////////////////////////////

		/// @brief x 成分が 1 でそれ以外が 0 のベクトル SimdFloat4{ 1, 0, 0, 0 } を返します。
		/// @return SimdFloat4{ 1, 0, 0, 0 }
		[[nodiscard]]
		static SimdFloat4 SIV3D_VECTOR_CALL UnitX() noexcept;

		/// @brief y 成分が 1 でそれ以外が 0 のベクトル SimdFloat4{ 0, 1, 0, 0 } を返します。
		/// @return SimdFloat4{ 0, 1, 0, 0 }
		[[nodiscard]]
		static SimdFloat4 SIV3D_VECTOR_CALL UnitY() noexcept;

		/// @brief z 成分が 1 でそれ以外が 0 のベクトル SimdFloat4{ 0, 0, 1, 0 } を返します。
		/// @return SimdFloat4{ 0, 0, 1, 0 }
		[[nodiscard]]
		static SimdFloat4 SIV3D_VECTOR_CALL UnitZ() noexcept;

		/// @brief w 成分が 1 でそれ以外が 0 のベクトル SimdFloat4{ 0, 0, 0, 1 } を返します。
		/// @return SimdFloat4{ 0, 0, 0, 1 }
		[[nodiscard]]
		static SimdFloat4 SIV3D_VECTOR_CALL UnitW() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator <<
		//
		////////////////////////////////////////////////////////////////

		/// @brief ベクトルを出力します。
		/// @tparam CharType 出力ストリームの文字型
		/// @param output 出力ストリーム
		/// @param value ベクトル
		/// @return 出力ストリーム
		template <class CharType>
		friend std::basic_ostream<CharType>& operator <<(std::basic_ostream<CharType>& output, const SimdFloat4& value)
		{
			return (output << value.toFloat4());
		}

		////////////////////////////////////////////////////////////////
		//
		//	operator >>
		//
		////////////////////////////////////////////////////////////////

		/// @brief ベクトルを入力します。
		/// @tparam CharType 入力ストリームの文字型
		/// @param input 入力ストリーム
		/// @param value 入力した値を格納するベクトル
		/// @return 入力ストリーム
		template <class CharType>
		friend std::basic_istream<CharType>& operator >>(std::basic_istream<CharType>& input, SimdFloat4& value)
		{
			Float4 t;

			input >> t;

			value.set(t);

			return input;
		}

		////////////////////////////////////////////////////////////////
		//
		//	Formatter
		//
		////////////////////////////////////////////////////////////////

		/// @brief ベクトルを文字列に変換します。
		/// @param formatData 文字列バッファ
		/// @param value ベクトル
		/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
		friend void Formatter(FormatData& formatData, const SimdFloat4& value);
	};
}


////////////////////////////////////////////////////////////////
//
//	fmt
//
////////////////////////////////////////////////////////////////

template <>
struct fmt::formatter<s3d::SimdFloat4>
{
	std::string tag;

	constexpr auto parse(format_parse_context& ctx)
	{
		return s3d::FmtHelper::GetFormatTag(tag, ctx);
	}

	format_context::iterator format(const s3d::SimdFloat4& value, format_context& ctx) const;
};

template <>
struct fmt::formatter<s3d::SimdFloat4, s3d::char32>
{
	std::u32string tag;

	s3d::ParseContext::iterator parse(s3d::ParseContext& ctx);

	s3d::BufferContext::iterator format(const s3d::SimdFloat4& value, s3d::BufferContext& ctx) const;
};

# include "detail/SimdFloat4.ipp"

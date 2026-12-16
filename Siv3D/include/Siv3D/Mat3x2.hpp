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
	////////////////////////////////////////////////////////////////
	//
	//	Mat3x2
	//
	////////////////////////////////////////////////////////////////

	/// @brief 2D のアフィン変換（平行移動、拡大縮小、回転、せん断）を表す 3×2 行列です。
	/// @remark 点の座標を求めるには `transformPoint()`、スコープ内の描画全体に変換を適用するには `Transformer2D` を使います。
	/// `TransformCursor::Yes` でカーソル座標も補正するときは、逆変換できる行列を使ってください。片方の軸でも 0 倍にすると逆変換できません。
	///
	/// @anchor mat3x2_order
	/// @par 変換の順序
	/// 点を行ベクトルとして扱うため、`A * B` は点に `A` を適用してから `B` を適用します。
	/// `translated()`、`scaled()`、`rotated()`、`shearedX()`、`shearedY()` は元の行列を変更せず、変換を追加した新しい行列を返します。
	/// 例えば、平行移動の後で原点を中心に 2 倍にすると、移動量も 2 倍になります。
	/// @code
	/// constexpr Point p{ 2, 1 };
	/// constexpr auto move = Mat3x2::Translate(10, 0);
	/// constexpr auto zoom = Mat3x2::Scale(2);
	/// static_assert((move * zoom).transformPoint(p) == Float2{ 24, 2 });
	/// static_assert((zoom * move).transformPoint(p) == Float2{ 14, 2 });
	/// static_assert(move.scaled(2) == move * zoom);
	/// @endcode
	/// @remark `scaled()` と `rotated()` の中心は、それまでの変換を適用した後の座標で指定します。
	/// 変換前の点 `p` を中心にするには、`m.rotated(angle, m.transformPoint(p))` のように書きます。
	struct Mat3x2
	{
		/// @brief 行列の各成分の型
		using value_type = float;

		/// @brief 変換前の X 座標に掛ける係数（変換後の X、Y 成分の順）
		value_type _11, _12;

		/// @brief 変換前の Y 座標に掛ける係数（変換後の X、Y 成分の順）
		value_type _21, _22;

		/// @brief X、Y 方向の平行移動量
		value_type _31, _32;

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デフォルトコンストラクタ
		/// @remark 自動変数 `Mat3x2 m;` の各成分は未初期化です。`Mat3x2{}` は全成分が 0 になります。
		/// 変換を加えない状態から始めるには `Mat3x2::Identity()` を使います。
		[[nodiscard]]
		Mat3x2() = default;

		/// @brief 原点を中心に縦横を同じ倍率で拡大縮小する行列を作成します。
		/// @param s 倍率。`Mat3x2{ 1 }` は単位行列になります。
		[[nodiscard]]
		explicit constexpr Mat3x2(Concept::Arithmetic auto s) noexcept;

		/// @brief 6 つの成分を行ごとに指定して行列を作成します。
		/// @param _11 X 座標から X 座標への係数
		/// @param _12 X 座標から Y 座標への係数
		/// @param _21 Y 座標から X 座標への係数
		/// @param _22 Y 座標から Y 座標への係数
		/// @param _31 X 方向の平行移動量
		/// @param _32 Y 方向の平行移動量
		/// @remark 点 `(x, y)` は `(x * _11 + y * _21 + _31, x * _12 + y * _22 + _32)` に移ります。
		[[nodiscard]]
		constexpr Mat3x2(float _11, float _12, float _21, float _22, float _31, float _32) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	translated
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在の変換の後に平行移動を追加します。
		/// @param v 移動量
		/// @return `*this * Translate(v)` に相当する行列
		/// @see @ref mat3x2_order "変換の順序"
		[[nodiscard]]
		Mat3x2 constexpr translated(Float2 v) const noexcept;

		/// @brief 現在の変換の後に平行移動を追加します。
		/// @param x X 方向の移動量
		/// @param y Y 方向の移動量
		/// @return `*this * Translate(x, y)` に相当する行列
		/// @see @ref mat3x2_order "変換の順序"
		[[nodiscard]]
		Mat3x2 constexpr translated(Concept::Arithmetic auto x, Concept::Arithmetic auto y) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	scaled
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在の変換の後に、縦横を同じ倍率で拡大縮小します。
		/// @param s 倍率
		/// @param center 拡大縮小の中心。省略時は原点
		/// @return `*this * Scale(s, center)` に相当する行列
		/// @see @ref mat3x2_order "変換の順序と中心"
		[[nodiscard]]
		Mat3x2 constexpr scaled(Concept::Arithmetic auto s, Float2 center = Float2{ 0, 0 }) const noexcept;

		/// @brief 現在の変換の後に、軸ごとに拡大縮小します。
		/// @param scale X、Y 方向の倍率
		/// @param center 拡大縮小の中心。省略時は原点
		/// @return `*this * Scale(scale, center)` に相当する行列
		/// @see @ref mat3x2_order "変換の順序と中心"
		[[nodiscard]]
		Mat3x2 constexpr scaled(Float2 scale, Float2 center = Float2{ 0, 0 }) const noexcept;

		/// @brief 現在の変換の後に、軸ごとに拡大縮小します。
		/// @param sx X 方向の倍率
		/// @param sy Y 方向の倍率
		/// @param center 拡大縮小の中心。省略時は原点
		/// @return `*this * Scale(sx, sy, center)` に相当する行列
		/// @see @ref mat3x2_order "変換の順序と中心"
		[[nodiscard]]
		Mat3x2 constexpr scaled(Concept::Arithmetic auto sx, Concept::Arithmetic auto sy, Float2 center = Float2{ 0, 0 }) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	rotated
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在の変換の後に回転を追加します。
		/// @param angle 回転角（ラジアン）。Y 軸が下向きの画面では正の値で時計回り
		/// @param center 回転の中心。省略時は原点
		/// @return `*this * Rotate(angle, center)` に相当する行列
		/// @see @ref mat3x2_order "変換の順序と中心"
		[[nodiscard]]
		Mat3x2 rotated(Concept::Arithmetic auto angle, Float2 center = Float2{ 0, 0 }) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	shearedX, shearedY
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在の変換の後に X 方向のせん断を追加します。
		/// @param sx せん断係数。変換後の点 `(x, y)` の X 座標を `x - sx * y` にします。
		/// @return `*this * ShearX(sx)` に相当する行列
		[[nodiscard]]
		constexpr Mat3x2 shearedX(Concept::Arithmetic auto sx) const noexcept;

		/// @brief 現在の変換の後に Y 方向のせん断を追加します。
		/// @param sy せん断係数。変換後の点 `(x, y)` の Y 座標を `y + sy * x` にします。
		/// @return `*this * ShearY(sy)` に相当する行列
		[[nodiscard]]
		constexpr Mat3x2 shearedY(Concept::Arithmetic auto sy) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	rmsScaling
		//
		////////////////////////////////////////////////////////////////

		/// @brief 平行移動を除いた座標変換の RMS 拡大率を返します。
		/// @return 単位ベクトルを全方向に一様に向けたときの、変換後の長さの二乗平均平方根。線形部分がゼロの場合は 0
		/// @remark 等方スケール `s` では `abs(s)`、X 方向 4 倍・Y 方向 1 倍では `sqrt(8.5)` になります。
		[[nodiscard]]
		float rmsScaling() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	determinant
		//
		////////////////////////////////////////////////////////////////

		/// @brief 平行移動を除く線形部分の行列式を返します。
		/// @return `_11 * _22 - _12 * _21`
		/// @remark 絶対値は面積の倍率です。負なら図形の向きが反転し、0 なら逆行列が存在しません。
		[[nodiscard]]
		constexpr float determinant() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	inverse
		//
		////////////////////////////////////////////////////////////////

		/// @brief 変換後の座標を元の座標に戻す行列を返します。
		/// @pre `determinant() != 0.0f` であること。例えば、片方の軸を 0 倍にした行列には使えません。
		/// @return 逆行列
		/// @remark 同じ変換で複数の点を元に戻すときは、逆行列を一度だけ求めて各点に `transformPoint()` を使えます。
		[[nodiscard]]
		constexpr Mat3x2 inverse() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setProduct
		//
		////////////////////////////////////////////////////////////////

		/// @brief 行列積 `a * b` をこの行列に代入します。
		/// @param a 先に適用する変換
		/// @param b 後に適用する変換
		/// @remark `m.setProduct(m, b)` のように、どちらの引数にも自身を指定できます。
		constexpr void setProduct(const Mat3x2& a, const Mat3x2& b) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator *
		//
		////////////////////////////////////////////////////////////////

		/// @brief 2 つの変換を左から右の順に合成します。
		/// @param other この変換の後に適用する変換
		/// @return 2 つの変換を合成した行列
		/// @see @ref mat3x2_order "変換の順序"
		[[nodiscard]]
		constexpr Mat3x2 operator *(const Mat3x2& other) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	transformPoint
		//
		////////////////////////////////////////////////////////////////

		/// @brief 整数座標の点に、平行移動を含む変換を適用します。
		/// @param pos 変換前の点
		/// @return 変換後の座標を表す `Float2`
		/// @remark `m.transformPoint(Point{ 10, 20 })` のように点の型を明示すると、呼び出すオーバーロードを選べます。
		[[nodiscard]]
		constexpr Float2 transformPoint(Point pos) const noexcept;

		/// @brief 単精度の点に、平行移動を含む変換を適用します。
		/// @param pos 変換前の点
		/// @return 変換後の座標を表す `Float2`
		[[nodiscard]]
		constexpr Float2 transformPoint(Float2 pos) const noexcept;

		/// @brief 倍精度の点に、平行移動を含む変換を適用します。
		/// @param pos 変換前の点
		/// @return 変換後の座標を表す `Vec2`
		/// @remark 行列の各成分は `float` ですが、点の変換は `double` で計算します。
		[[nodiscard]]
		constexpr Vec2 transformPoint(Vec2 pos) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	hash
		//
		////////////////////////////////////////////////////////////////

		/// @brief 行列のハッシュ値を計算します。
		/// @return 6 成分から求めたハッシュ値
		[[nodiscard]]
		uint64 hash() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator ==
		//
		////////////////////////////////////////////////////////////////

		/// @brief 2 つの行列の各成分を許容誤差なしで比較します。
		/// @param lhs 左辺の行列
		/// @param rhs 右辺の行列
		/// @return 対応する 6 成分がすべて等しい場合は `true`、それ以外の場合は `false`
		[[nodiscard]]
		friend constexpr bool operator ==(const Mat3x2& lhs, const Mat3x2& rhs) noexcept
		{
			return ((lhs._11 == rhs._11) && (lhs._12 == rhs._12)
				 && (lhs._21 == rhs._21) && (lhs._22 == rhs._22)
				 && (lhs._31 == rhs._31) && (lhs._32 == rhs._32));
		}

		////////////////////////////////////////////////////////////////
		//
		//	Identity
		//
		////////////////////////////////////////////////////////////////

		/// @brief 点の座標を変えない単位行列を返します。
		/// @return `Mat3x2{ 1, 0, 0, 1, 0, 0 }`
		[[nodiscard]]
		static constexpr Mat3x2 Identity() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Translate
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したベクトルだけ平行移動する行列を返します。
		/// @param v 移動量
		/// @return 平行移動行列
		[[nodiscard]]
		static constexpr Mat3x2 Translate(Float2 v) noexcept;

		/// @brief X、Y 方向の移動量を指定して平行移動する行列を返します。
		/// @param x X 方向の移動量
		/// @param y Y 方向の移動量
		/// @return 平行移動行列
		[[nodiscard]]
		static constexpr Mat3x2 Translate(Concept::Arithmetic auto x, Concept::Arithmetic auto y) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Scale
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した点を中心に、軸ごとに拡大縮小する行列を返します。
		/// @param scale X、Y 方向の倍率
		/// @param center 拡大縮小の中心。省略時は原点
		/// @return 拡大縮小行列
		[[nodiscard]]
		static constexpr Mat3x2 Scale(Float2 scale, Float2 center = Float2{ 0, 0 }) noexcept;

		/// @brief 指定した点を中心に、縦横を同じ倍率で拡大縮小する行列を返します。
		/// @param s 倍率
		/// @param center 拡大縮小の中心。省略時は原点
		/// @return 拡大縮小行列
		/// @remark `Mat3x2::Scale(2, { 10, 20 })` で点 (13, 24) は (16, 28) に移ります。
		[[nodiscard]]
		static constexpr Mat3x2 Scale(Concept::Arithmetic auto s, Float2 center = Float2{ 0, 0 }) noexcept;

		/// @brief 指定した点を中心に、軸ごとに拡大縮小する行列を返します。
		/// @param sx X 方向の倍率
		/// @param sy Y 方向の倍率
		/// @param center 拡大縮小の中心。省略時は原点
		/// @return 拡大縮小行列
		/// @remark `Mat3x2::Scale(-1, 1, center)` で `center` を通る縦線を軸に左右を反転できます。
		[[nodiscard]]
		static constexpr Mat3x2 Scale(Concept::Arithmetic auto sx, Concept::Arithmetic auto sy, Float2 center = Float2{ 0, 0 }) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Rotate
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した点を中心に回転する行列を返します。
		/// @param angle 回転角（ラジアン）。Y 軸が下向きの画面では正の値で時計回り
		/// @param center 回転の中心。省略時は原点
		/// @return 回転行列
		/// @remark `Mat3x2::Rotate(90_deg, { 10, 20 })` で点 (13, 20) を回転すると、座標は約 (10, 23) になります。
		[[nodiscard]]
		static Mat3x2 Rotate(Concept::Arithmetic auto angle, Float2 center = Float2{ 0, 0 }) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	ShearX, ShearY
		//
		////////////////////////////////////////////////////////////////

		/// @brief Y 座標に応じて X 方向にずらすせん断行列を返します。
		/// @param sx せん断係数。正のとき、Y 座標が 1 増えるごとに左へ `sx` ずらします。
		/// @return `(x, y)` を `(x - sx * y, y)` に変換する行列
		[[nodiscard]]
		static constexpr Mat3x2 ShearX(Concept::Arithmetic auto sx) noexcept;

		/// @brief X 座標に応じて Y 方向にずらすせん断行列を返します。
		/// @param sy せん断係数。正のとき、X 座標が 1 増えるごとに下へ `sy` ずらします。
		/// @return `(x, y)` を `(x, y + sy * x)` に変換する行列
		[[nodiscard]]
		static constexpr Mat3x2 ShearY(Concept::Arithmetic auto sy) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Screen
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画面座標を正規化デバイス座標に変換する行列を返します。
		/// @param width 画面の幅（正の数値）
		/// @param height 画面の高さ（正の数値）
		/// @return 左上 `(0, 0)` を `(-1, 1)`、右下の境界 `(width, height)` を `(1, -1)` に対応させる行列
		[[nodiscard]]
		static constexpr Mat3x2 Screen(Concept::Number auto width, Concept::Number auto height) noexcept;

		/// @brief 画面座標を正規化デバイス座標に変換する行列を返します。
		/// @param size 画面のサイズ（幅と高さは正の値）
		/// @return `Screen(size.x, size.y)` と同じ行列
		[[nodiscard]]
		static constexpr Mat3x2 Screen(Float2 size) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator <<
		//
		////////////////////////////////////////////////////////////////

		/// @brief 行列を `((1, 2),(3, 4),(5, 6))` のように行ごとにまとめて出力します。
		/// @tparam CharType 出力ストリームの文字型
		/// @param output 出力ストリーム
		/// @param value 出力する行列
		/// @return 出力ストリーム
		template <class CharType>
		friend std::basic_ostream<CharType>& operator <<(std::basic_ostream<CharType>& output, const Mat3x2& value)
		{
			return output << CharType('(')
				<< Float2{ value._11, value._12 } << CharType(',')
				<< Float2{ value._21, value._22 } << CharType(',')
				<< Float2{ value._31, value._32 } << CharType(')');
		}

		////////////////////////////////////////////////////////////////
		//
		//	operator >>
		//
		////////////////////////////////////////////////////////////////

		/// @brief `operator <<` の出力形式で行列を読み込みます。
		/// @tparam CharType 入力ストリームの文字型
		/// @param input 入力ストリーム
		/// @param value 読み込んだ行列の格納先。読み込みに失敗した場合は変更されません。
		/// @return 入力ストリーム
		/// @remark 括弧やコンマの位置では区切りを 1 文字ずつ読み飛ばします。区切り文字の種類は検証しません。
		template <class CharType>
		friend std::basic_istream<CharType>& operator >>(std::basic_istream<CharType>& input, Mat3x2& value)
		{
			CharType unused;
			Float2 r1, r2, r3;

			if (input >> unused >> r1 >> unused >> r2 >> unused >> r3 >> unused)
			{
				value = { r1.x, r1.y, r2.x, r2.y, r3.x, r3.y };
			}

			return input;
		}

		////////////////////////////////////////////////////////////////
		//
		//	Formatter
		//
		////////////////////////////////////////////////////////////////

		/// @brief `Format()` 用に行列を文字列に変換します。
		/// @param formatData 文字列の追加先
		/// @param value 変換する行列
		friend void Formatter(FormatData& formatData, const Mat3x2& value);
	};
}

////////////////////////////////////////////////////////////////
//
//	fmt
//
////////////////////////////////////////////////////////////////

template <>
struct fmt::formatter<s3d::Mat3x2, s3d::char32>
{
	std::u32string tag;

	s3d::ParseContext::iterator parse(s3d::ParseContext& ctx);

	s3d::BufferContext::iterator format(const s3d::Mat3x2& value, s3d::BufferContext& ctx) const;
};

////////////////////////////////////////////////////////////////
//
//	std::hash
//
////////////////////////////////////////////////////////////////

template <>
struct std::hash<s3d::Mat3x2>
{
	[[nodiscard]]
	size_t operator ()(const s3d::Mat3x2& value) const noexcept
	{
		return value.hash();
	}
};

# include "detail/Mat3x2.ipp"

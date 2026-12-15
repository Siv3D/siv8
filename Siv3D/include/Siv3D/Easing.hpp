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
# include "MathConstants.hpp"
# include "Interpolation.hpp"

namespace s3d
{
	/// @brief 時間の進捗を補間係数に変換する基本のイージング関数です。
	/// @anchor easing_usage
	/// @remark `t` は開始時に 0、終了時に 1 となる進捗です。入力は自動で 0～1 に制限されません。
	/// 経過時間から求めるには `Timing::Progress(elapsed, duration)` を使います。
	/// @remark `Back` と `Elastic` では係数が 0～1 の範囲を外れ、`Bounce` では途中で何度も進む向きが変わります。
	/// 端点では丸め誤差も生じるため、終了判定には変換前の進捗を使ってください。
	///
	/// @par 曲線と向きの選び方
	/// 基本の曲線をそのまま使うのが `EaseIn`、始点と終点での動きを入れ替えるのが `EaseOut`、
	/// 前半に In、後半に Out を適用するのが `EaseInOut` です。
	/// 例えば `EaseOut(Easing::Quad, t)` と `EaseOutQuad(t)` は同じ係数を返します。
	/// `Transition::easeOut()` には基本の `Easing::Quad`、`KeyframeTrack` の到着側のキーには向きを含む `EaseOutQuad` を渡します。
	///
	/// @par 同じ 2 秒間の動きを比較する
	/// 縦線が到着位置です。右端に補間係数を表示し、到着位置を通り越したときはオレンジ色にします。
	/// @code
	/// # include <Siv3D.hpp>
	/// # include <cmath>
	///
	/// void Main()
	/// {
	/// 	const Font font{ 22, Typeface::Medium };
	///
	/// 	while (System::Update())
	/// 	{
	/// 		const double t = Timing::Progress(std::fmod(Scene::Time(), 2.5), 2s);
	/// 		Line{ 560, 32, 560, 568 }.draw(1, ColorF{ 0.4 });
	///
	/// 		const auto draw = [&](StringView name, double y, double u)
	/// 		{
	/// 			const double x = Math::Lerp(224.0, 560.0, u);
	/// 			const ColorF color = (1.0 < u) ? Palette::Orange : Palette::Skyblue;
	/// 			font(name).draw(Anchor::MiddleLeft, 32, y);
	/// 			Line{ 224, y, 560, y }.draw(3, ColorF{ 0.25 });
	/// 			Line{ 224, y, x, y }.draw(3, color);
	/// 			Circle{ x, y, 10 }.draw(color);
	/// 			font(U"{:.2f}"_fmt(u)).draw(Anchor::MiddleRight, 768, y, color);
	/// 		};
	///
	/// 		draw(U"Linear",          60, t);
	/// 		draw(U"EaseInQuad",     140, EaseInQuad(t));
	/// 		draw(U"EaseOutQuad",    220, EaseOutQuad(t));
	/// 		draw(U"EaseInOutQuad",  300, EaseInOutQuad(t));
	/// 		draw(U"EaseOutBack",    380, EaseOutBack(t));
	/// 		draw(U"EaseOutElastic", 460, EaseOutElastic(t));
	/// 		draw(U"EaseOutBounce",  540, EaseOutBounce(t));
	/// 	}
	/// }
	/// @endcode
	namespace Easing
	{		
		////////////////////////////////////////////////////////////////
		//
		//	Linear
		//
		////////////////////////////////////////////////////////////////

		/// @brief 一定の速さで進む直線です。
		/// @param t 0～1 の進捗
		/// @return `t`
		[[nodiscard]]
		constexpr double Linear(double t) noexcept;
		
		////////////////////////////////////////////////////////////////
		//
		//	Sine
		//
		////////////////////////////////////////////////////////////////

		/// @brief 正弦波の 1/4 周期を使い、静止した状態から滑らかに加速します。
		/// @param t 0～1 の進捗
		/// @return 0～1 の補間係数
		[[nodiscard]]
		double Sine(double t) noexcept;
		
		////////////////////////////////////////////////////////////////
		//
		//	Quad
		//
		////////////////////////////////////////////////////////////////

		/// @brief 2 次曲線で加速します。
		/// @param t 0～1 の進捗
		/// @return `t * t`。例えば `Quad(0.5)` は 0.25
		/// @see @ref easing_usage "曲線の向きと使い方"
		[[nodiscard]]
		constexpr double Quad(double t) noexcept;
		
		////////////////////////////////////////////////////////////////
		//
		//	Cubic
		//
		////////////////////////////////////////////////////////////////

		/// @brief 3 次曲線で加速します。
		/// @param t 0～1 の進捗
		/// @return `t` の 3 乗
		[[nodiscard]]
		constexpr double Cubic(double t) noexcept;
		
		////////////////////////////////////////////////////////////////
		//
		//	Quart
		//
		////////////////////////////////////////////////////////////////

		/// @brief 4 次曲線で加速します。
		/// @param t 0～1 の進捗
		/// @return `t` の 4 乗
		[[nodiscard]]
		constexpr double Quart(double t) noexcept;
		
		////////////////////////////////////////////////////////////////
		//
		//	Quint
		//
		////////////////////////////////////////////////////////////////

		/// @brief 5 次曲線で加速します。
		/// @param t 0～1 の進捗
		/// @return `t` の 5 乗
		[[nodiscard]]
		constexpr double Quint(double t) noexcept;
		
		////////////////////////////////////////////////////////////////
		//
		//	Expo
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指数関数を使い、終盤に大きく加速します。
		/// @param t 0～1 の進捗
		/// @return `t` が 0 なら 0、それ以外では `2` の `10 * (t - 1)` 乗
		[[nodiscard]]
		double Expo(double t) noexcept;
		
		////////////////////////////////////////////////////////////////
		//
		//	Circ
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円弧に沿って終点に近づくほど急に加速します。
		/// @param t 0～1 の進捗
		/// @return 0～1 の補間係数
		/// @remark 例えば `Circ(1.1)` は平方根の定義域を外れます。
		[[nodiscard]]
		double Circ(double t) noexcept;
		
		////////////////////////////////////////////////////////////////
		//
		//	Back
		//
		////////////////////////////////////////////////////////////////

		/// @brief 始点から一度逆方向に動いてから終点へ進みます。
		/// @param t 0～1 の進捗
		/// @return 始点を越えている間は負になる補間係数
		[[nodiscard]]
		constexpr double Back(double t) noexcept;
		
		////////////////////////////////////////////////////////////////
		//
		//	Elastic
		//
		////////////////////////////////////////////////////////////////

		/// @brief 始点の前後で振れ幅を大きくしながら振動し、終点へ進みます。
		/// @param t 0～1 の進捗
		/// @return 振動により負になることがある補間係数
		[[nodiscard]]
		double Elastic(double t) noexcept;
		
		////////////////////////////////////////////////////////////////
		//
		//	Bounce
		//
		////////////////////////////////////////////////////////////////

		/// @brief 始点で弾むたびに大きく跳ね、最後に終点へ進みます。
		/// @param t 0～1 の進捗
		/// @return 0～1 の間で増減する補間係数
		[[nodiscard]]
		constexpr double Bounce(double t) noexcept;
		
		////////////////////////////////////////////////////////////////
		//
		//	Zero
		//
		////////////////////////////////////////////////////////////////

		/// @brief 入力によらず常に 0 を返します。
		/// @param t 入力値
		/// @return 0
		/// @remark `KeyframeTrack` の到着側のキーに指定すると、その時刻まで直前の値を保ち、到着時に切り替わります。
		[[nodiscard]]
		constexpr double Zero(double t) noexcept;
		
		////////////////////////////////////////////////////////////////
		//
		//	One
		//
		////////////////////////////////////////////////////////////////

		/// @brief 入力によらず常に 1 を返します。
		/// @param t 入力値
		/// @return 1
		/// @remark `KeyframeTrack` の到着側のキーに指定すると、直前のキーの時刻を過ぎた直後から到着側の値を使います。
		[[nodiscard]]
		constexpr double One(double t) noexcept;
	}

	////////////////////////////////////////////////////////////////
	//
	//	EaseIn
	//
	////////////////////////////////////////////////////////////////

	/// @brief 指定した曲線をそのまま使って補間係数を求めます。
	/// @param f `Easing::Quad` などの基本の曲線。例外を送出しない有効な関数を指定します。
	/// @param t 0～1 の進捗
	/// @return `f(t)`
	/// @see @ref easing_usage "進捗の求め方と曲線の選び方"
	[[nodiscard]]
	constexpr double EaseIn(double f(double), double t) noexcept;

	/// @brief `EaseIn(f, t)` を補間係数にして開始値から終了値へ補間します。
	/// @tparam Type `HasLerp` を満たす型（`Vec2`、`ColorF` など）
	/// @param f `Easing::Quad` などの基本の曲線。例外を送出しない有効な関数を指定します。
	/// @param start 開始値
	/// @param end 終了値
	/// @param t 0～1 の進捗
	/// @return `Math::Lerp(start, end, EaseIn(f, t))` の結果
	/// @see @ref easing_values "補間できる型と数値の補間"
	template <HasLerp Type>
	[[nodiscard]]
	constexpr auto EaseIn(double f(double), const Type& start, const Type& end, double t);

	////////////////////////////////////////////////////////////////
	//
	//	EaseOut
	//
	////////////////////////////////////////////////////////////////

	/// @brief 指定した曲線を時間と値の両方向に反転して補間係数を求めます。
	/// @param f `Easing::Quad` などの基本の曲線。例外を送出しない有効な関数を指定します。
	/// @param t 0～1 の進捗
	/// @return `1 - f(1 - t)`
	/// @remark 例えば `EaseOut(Easing::Quad, 0.5)` は 0.75、`EaseOut(Easing::Zero, t)` は常に 1 です。
	[[nodiscard]]
	constexpr double EaseOut(double f(double), double t) noexcept;

	/// @brief `EaseOut(f, t)` を補間係数にして開始値から終了値へ補間します。
	/// @tparam Type `HasLerp` を満たす型（`Vec2`、`ColorF` など）
	/// @param f `Easing::Quad` などの基本の曲線。例外を送出しない有効な関数を指定します。
	/// @param start 開始値
	/// @param end 終了値
	/// @param t 0～1 の進捗
	/// @return `Math::Lerp(start, end, EaseOut(f, t))` の結果
	/// @anchor easing_values
	/// @remark `Vec2` や `ColorF` は 0～1 を外れた係数で始点や終点を越えます。`Color` は係数を 0～1 に制限します。
	/// `double` や `Point` は 4 引数版に渡せません。数値は `Math::Lerp()` で補間し、整数座標は `Vec2` に変換して補間できます。
	/// @code
	/// constexpr double t = 0.5;
	/// constexpr double x = Math::Lerp(20.0, 100.0, EaseOutQuad(t)); // 80.0
	/// constexpr Vec2 pos = EaseOut(Easing::Quad, Vec2{ 20, 40 }, Vec2{ 100, 80 }, t); // (80, 70)
	/// @endcode
	template <HasLerp Type>
	[[nodiscard]]
	constexpr auto EaseOut(double f(double), const Type& start, const Type& end, double t);

	////////////////////////////////////////////////////////////////
	//
	//	EaseInOut
	//
	////////////////////////////////////////////////////////////////

	/// @brief 前半に `EaseIn`、後半に `EaseOut` を使い、それぞれの変化量を半分にします。
	/// @param f `Easing::Quad` などの基本の曲線。例外を送出しない有効な関数を指定します。
	/// @param t 0～1 の進捗
	/// @return `t < 0.5` なら `0.5 * f(2 * t)`、それ以外は `1 - 0.5 * f(2 - 2 * t)`
	/// @remark `EaseInOut(Easing::Zero, t)` は `t` が 0.5 未満なら 0、0.5 以上なら 1 を返します。
	/// `EaseInOut(Easing::One, t)` は常に 0.5 を返します。
	[[nodiscard]]
	constexpr double EaseInOut(double f(double), double t) noexcept;

	/// @brief `EaseInOut(f, t)` を補間係数にして開始値から終了値へ補間します。
	/// @tparam Type `HasLerp` を満たす型（`Vec2`、`ColorF` など）
	/// @param f `Easing::Quad` などの基本の曲線。例外を送出しない有効な関数を指定します。
	/// @param start 開始値
	/// @param end 終了値
	/// @param t 0～1 の進捗
	/// @return `Math::Lerp(start, end, EaseInOut(f, t))` の結果
	/// @see @ref easing_values "補間できる型と数値の補間"
	template <HasLerp Type>
	[[nodiscard]]
	constexpr auto EaseInOut(double f(double), const Type& start, const Type& end, double t);

	////////////////////////////////////////////////////////////////
	//
	//	EaseInLinear, EaseOutLinear, EaseInOutLinear
	//
	////////////////////////////////////////////////////////////////

	/// @brief 一定の速さで進みます。
	/// @param t 0～1 の進捗
	/// @return 進捗に比例する補間係数
	[[nodiscard]]
	constexpr double EaseInLinear(double t) noexcept;

	/// @brief 一定の速さで進みます。
	/// @param t 0～1 の進捗
	/// @return 進捗に比例する補間係数
	[[nodiscard]]
	constexpr double EaseOutLinear(double t) noexcept;

	/// @brief 一定の速さで進みます。
	/// @param t 0～1 の進捗
	/// @return 進捗に比例する補間係数
	[[nodiscard]]
	constexpr double EaseInOutLinear(double t) noexcept;

	////////////////////////////////////////////////////////////////
	//
	//	EaseInSine, EaseOutSine, EaseInOutSine
	//
	////////////////////////////////////////////////////////////////

	/// @brief 正弦波を使い、滑らかに加速します。
	/// @param t 0～1 の進捗
	/// @return 0～1 の補間係数
	[[nodiscard]]
	double EaseInSine(double t) noexcept;

	/// @brief 正弦波を使い、滑らかに減速します。
	/// @param t 0～1 の進捗
	/// @return 0～1 の補間係数
	[[nodiscard]]
	double EaseOutSine(double t) noexcept;

	/// @brief 正弦波を使い、滑らかに加速してから減速します。
	/// @param t 0～1 の進捗
	/// @return 0～1 の補間係数
	[[nodiscard]]
	double EaseInOutSine(double t) noexcept;

	////////////////////////////////////////////////////////////////
	//
	//	EaseInQuad, EaseOutQuad, EaseInOutQuad
	//
	////////////////////////////////////////////////////////////////

	/// @brief 2 次曲線で加速します。
	/// @param t 0～1 の進捗
	/// @return 0～1 の補間係数。例えば `EaseInQuad(0.5)` は 0.25
	[[nodiscard]]
	constexpr double EaseInQuad(double t) noexcept;

	/// @brief 2 次曲線で減速します。
	/// @param t 0～1 の進捗
	/// @return 0～1 の補間係数。例えば `EaseOutQuad(0.5)` は 0.75
	[[nodiscard]]
	constexpr double EaseOutQuad(double t) noexcept;

	/// @brief 2 次曲線で前半に加速し、後半に減速します。
	/// @param t 0～1 の進捗
	/// @return 0～1 の補間係数。例えば `EaseInOutQuad(0.5)` は 0.5
	[[nodiscard]]
	constexpr double EaseInOutQuad(double t) noexcept;

	////////////////////////////////////////////////////////////////
	//
	//	EaseInCubic, EaseOutCubic, EaseInOutCubic
	//
	////////////////////////////////////////////////////////////////

	/// @brief 3 次曲線で加速します。
	/// @param t 0～1 の進捗
	/// @return 0～1 の補間係数
	[[nodiscard]]
	constexpr double EaseInCubic(double t) noexcept;

	/// @brief 3 次曲線で減速します。
	/// @param t 0～1 の進捗
	/// @return 0～1 の補間係数
	[[nodiscard]]
	constexpr double EaseOutCubic(double t) noexcept;

	/// @brief 3 次曲線で前半に加速し、後半に減速します。
	/// @param t 0～1 の進捗
	/// @return 0～1 の補間係数
	[[nodiscard]]
	constexpr double EaseInOutCubic(double t) noexcept;

	////////////////////////////////////////////////////////////////
	//
	//	EaseInQuart, EaseOutQuart, EaseInOutQuart
	//
	////////////////////////////////////////////////////////////////

	/// @brief 4 次曲線で加速します。
	/// @param t 0～1 の進捗
	/// @return 0～1 の補間係数
	[[nodiscard]]
	constexpr double EaseInQuart(double t) noexcept;

	/// @brief 4 次曲線で減速します。
	/// @param t 0～1 の進捗
	/// @return 0～1 の補間係数
	[[nodiscard]]
	constexpr double EaseOutQuart(double t) noexcept;

	/// @brief 4 次曲線で前半に加速し、後半に減速します。
	/// @param t 0～1 の進捗
	/// @return 0～1 の補間係数
	[[nodiscard]]
	constexpr double EaseInOutQuart(double t) noexcept;

	////////////////////////////////////////////////////////////////
	//
	//	EaseInQuint, EaseOutQuint, EaseInOutQuint
	//
	////////////////////////////////////////////////////////////////

	/// @brief 5 次曲線で加速します。
	/// @param t 0～1 の進捗
	/// @return 0～1 の補間係数
	[[nodiscard]]
	constexpr double EaseInQuint(double t) noexcept;

	/// @brief 5 次曲線で減速します。
	/// @param t 0～1 の進捗
	/// @return 0～1 の補間係数
	[[nodiscard]]
	constexpr double EaseOutQuint(double t) noexcept;

	/// @brief 5 次曲線で前半に加速し、後半に減速します。
	/// @param t 0～1 の進捗
	/// @return 0～1 の補間係数
	[[nodiscard]]
	constexpr double EaseInOutQuint(double t) noexcept;

	////////////////////////////////////////////////////////////////
	//
	//	EaseInExpo, EaseOutExpo, EaseInOutExpo
	//
	////////////////////////////////////////////////////////////////

	/// @brief 指数関数を使い、終盤に大きく加速します。
	/// @param t 0～1 の進捗
	/// @return 0～1 の補間係数
	[[nodiscard]]
	double EaseInExpo(double t) noexcept;

	/// @brief 指数関数を使い、序盤に大きく進んでから減速します。
	/// @param t 0～1 の進捗
	/// @return 0～1 の補間係数
	[[nodiscard]]
	double EaseOutExpo(double t) noexcept;

	/// @brief 指数関数を使い、中間点の前後で急激に加速・減速します。
	/// @param t 0～1 の進捗
	/// @return 0～1 の補間係数
	[[nodiscard]]
	double EaseInOutExpo(double t) noexcept;

	////////////////////////////////////////////////////////////////
	//
	//	EaseInCirc, EaseOutCirc, EaseInOutCirc
	//
	////////////////////////////////////////////////////////////////

	/// @brief 円弧を使い、終点付近で急に加速します。
	/// @param t 0～1 の進捗
	/// @return 0～1 の補間係数
	[[nodiscard]]
	double EaseInCirc(double t) noexcept;

	/// @brief 円弧を使い、始点付近で急に減速します。
	/// @param t 0～1 の進捗
	/// @return 0～1 の補間係数
	[[nodiscard]]
	double EaseOutCirc(double t) noexcept;

	/// @brief 円弧を使い、中間点に向けて加速し、その後は減速します。
	/// @param t 0～1 の進捗
	/// @return 0～1 の補間係数
	[[nodiscard]]
	double EaseInOutCirc(double t) noexcept;

	////////////////////////////////////////////////////////////////
	//
	//	EaseInBack, EaseOutBack, EaseInOutBack
	//
	////////////////////////////////////////////////////////////////

	/// @brief 一度逆方向に動いてから終点へ進みます。
	/// @param t 0～1 の進捗
	/// @return 0 を下回ることがある補間係数
	[[nodiscard]]
	constexpr double EaseInBack(double t) noexcept;

	/// @brief 終点を一度通り越してから戻ります。
	/// @param t 0～1 の進捗
	/// @return 1 を上回ることがある補間係数
	[[nodiscard]]
	constexpr double EaseOutBack(double t) noexcept;

	/// @brief 始点で逆方向に動き、終点を一度通り越してから戻ります。
	/// @param t 0～1 の進捗
	/// @return 0 を下回ることも 1 を上回ることもある補間係数
	[[nodiscard]]
	constexpr double EaseInOutBack(double t) noexcept;

	////////////////////////////////////////////////////////////////
	//
	//	EaseInElastic, EaseOutElastic, EaseInOutElastic
	//
	////////////////////////////////////////////////////////////////

	/// @brief 始点の前後で振れ幅を増しながら振動し、終点へ進みます。
	/// @param t 0～1 の進捗
	/// @return 0 を下回ることがある補間係数
	[[nodiscard]]
	double EaseInElastic(double t) noexcept;

	/// @brief 終点の前後で振れ幅を減らしながら静止します。
	/// @param t 0～1 の進捗
	/// @return 1 を上回ることがある補間係数
	[[nodiscard]]
	double EaseOutElastic(double t) noexcept;

	/// @brief 始点の前後で振れ幅を増し、終点の前後で振れ幅を減らします。
	/// @param t 0～1 の進捗
	/// @return 0 を下回ることも 1 を上回ることもある補間係数
	[[nodiscard]]
	double EaseInOutElastic(double t) noexcept;

	////////////////////////////////////////////////////////////////
	//
	//	EaseInBounce, EaseOutBounce, EaseInOutBounce
	//
	////////////////////////////////////////////////////////////////

	/// @brief 始点で次第に大きく跳ね、最後に終点へ進みます。
	/// @param t 0～1 の進捗
	/// @return 0～1 の間で増減する補間係数
	[[nodiscard]]
	constexpr double EaseInBounce(double t) noexcept;

	/// @brief 終点で次第に小さく跳ね返り、静止します。
	/// @param t 0～1 の進捗
	/// @return 0～1 の間で増減する補間係数
	[[nodiscard]]
	constexpr double EaseOutBounce(double t) noexcept;

	/// @brief 始点で大きくなり、終点で小さくなる跳ね返りを表します。
	/// @param t 0～1 の進捗
	/// @return 0～1 の間で増減する補間係数
	[[nodiscard]]
	constexpr double EaseInOutBounce(double t) noexcept;
}

# include "detail/Easing.ipp"

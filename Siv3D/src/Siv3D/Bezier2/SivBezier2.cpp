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

# include <Siv3D/BezierCurves.hpp>
# include <Siv3D/ImagePaintTarget.hpp>
# include "../ImageDraw/ShapeExtensions.hpp"
# include <Siv3D/ListUtility.hpp>
# include <Siv3D/LineCap.hpp>
# include <Siv3D/Renderer2D/IRenderer2D.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/Geometry2D/BezierGeometry.hpp>
# include <Siv3D/Geometry2D/BezierTessellation.hpp>
# include <Siv3D/FloatFormatter.hpp>

namespace s3d
{
	namespace
	{
		constexpr double GL5_X[5] =
		{
			0.0,
			-0.5384693101056831,  0.5384693101056831,
			-0.9061798459386640,  0.9061798459386640
		};

		constexpr double GL5_W[5] =
		{
			0.5688888888888889,
			0.4786286704993665,  0.4786286704993665,
			0.2369268850561891,  0.2369268850561891
		};
	}

	////////////////////////////////////////////////////////////////
	//
	//	tangentAt
	//
	////////////////////////////////////////////////////////////////

	Vec2 Bezier2::tangentAt(double t) const noexcept
	{
		const Vec2 v0 = (p1 - p0);
		const Vec2 v1 = (p2 - p1);
		const Vec2 d = (v0 * (1.0 - t) + v1 * t);
		return d.normalized();
	}

	////////////////////////////////////////////////////////////////
	//
	//	normalAt
	//
	////////////////////////////////////////////////////////////////

	Vec2 Bezier2::normalAt(double t) const noexcept
	{
		const Vec2 d = derivativeAt(t);
		return Vec2{ d.y, -d.x }.normalized();
	}

	////////////////////////////////////////////////////////////////
	//
	//	headingAt
	//
	////////////////////////////////////////////////////////////////

	double Bezier2::headingAt(const double t) const noexcept
	{
		return derivativeAt(t).getAngle();
	}

	////////////////////////////////////////////////////////////////
	//
	//	curvatureAt
	//
	////////////////////////////////////////////////////////////////

	double Bezier2::curvatureAt(const double t) const noexcept
	{
		const Vec2 d1 = derivativeAt(t);      // B'(t)
		const Vec2 d2 = secondDerivative();   // B''(t)（定数）

		const double speed2 = d1.lengthSq();

		if (speed2 == 0.0)
		{
			return 0.0;
		}

		const double cross = d1.cross(d2);
		const double denom = (speed2 * std::sqrt(speed2));
		return (cross / denom);
	}

	////////////////////////////////////////////////////////////////
	//
	//	radiusOfCurvatureAt
	//
	////////////////////////////////////////////////////////////////

	double Bezier2::radiusOfCurvatureAt(const double t) const noexcept
	{
		const double curvature = curvatureAt(t);
		
		if (curvature == 0.0)
		{
			return Math::Inf;
		}
		
		return (1.0 / Abs(curvature));
	}

	////////////////////////////////////////////////////////////////
	//
	//	computeLength
	//
	////////////////////////////////////////////////////////////////

	double Bezier2::computeLength() const noexcept
	{
		constexpr int32 N = 32;
		double sum = 0.0;

		for (int32 i = 0; i < N; ++i)
		{
			const double a = (static_cast<double>(i) / N);
			const double b = (static_cast<double>(i + 1) / N);
			sum += integrateSpeed(a, b);
		}

		return sum;
	}

	////////////////////////////////////////////////////////////////
	//
	//	computeTAtDistance
	//
	////////////////////////////////////////////////////////////////

	double Bezier2::computeTAtDistance(const double distanceFromStart) const noexcept
	{
		constexpr int32 N = 32;
		constexpr double invN = (1.0 / static_cast<double>(N));

		// 端の扱い
		if (distanceFromStart <= 0.0)
		{
			return 0.0;
		}

		// 累積弧長テーブル
		double cum[N + 1]{};

		for (int32 i = 0; i < N; ++i)
		{
			const double a = (static_cast<double>(i) * invN);
			const double b = (static_cast<double>(i + 1) * invN);
			cum[i + 1] = (cum[i] + integrateSpeed(a, b));
		}

		const double total = cum[N];
		if (!(total > 0.0))
		{
			return 0.0; // 退化（ほぼ長さ 0）
		}

		if (distanceFromStart >= total)
		{
			return 1.0;
		}

		// distanceFromStart が入る区間を探す（cum[i] <= distanceFromStart < cum[i+1]）
		int32 seg = 0;
		{
			int32 lo = 0, hi = N;
			while (lo < hi)
			{
				const int32 mid = (lo + hi) >> 1;
				if (cum[mid] < distanceFromStart) lo = mid + 1;
				else              hi = mid;
			}
			seg = (lo > 0) ? (lo - 1) : 0;
			if (seg >= N) seg = N - 1;
		}

		const double a = (static_cast<double>(seg) * invN);
		const double b = (static_cast<double>(seg + 1) * invN);
		const double segLen = (cum[seg + 1] - cum[seg]);

		// 初期推定（区間内線形補間）
		double t = (0.5 * (a + b));
		if (0.0 < segLen)
		{
			const double u = ((distanceFromStart - cum[seg]) / segLen); // 0..1
			t = (a + (b - a) * Clamp(u, 0.0, 1.0));
		}

		// 収束条件（相対＋絶対）
		const double tol = (1e-6 * total + 1e-9);

		// bracket
		double loT = a;
		double hiT = b;

		// 保証付き Newton（区間外に出たら二分へフォールバック）
		constexpr int32 maxIter = 12;
		constexpr double fpEps = 1e-12;

		for (int32 it = 0; it < maxIter; ++it)
		{
			t = Clamp(t, loT, hiT);

			// L(t) = cum[seg] + ∫[a,t] |B'(u)| du
			const double Lt = (cum[seg] + integrateSpeed(a, t));
			const double f = (Lt - distanceFromStart);

			if (Abs(f) <= tol)
			{
				return t;
			}

			// bracket update
			if (f < 0.0) loT = t;
			else         hiT = t;

			const double fp = speed(t);

			double tNew = (0.5 * (loT + hiT)); // fallback
			if (fpEps < fp)
			{
				tNew = t - (f / fp);
				if (!(tNew > loT && tNew < hiT))
				{
					tNew = (0.5 * (loT + hiT));
				}
			}

			t = tNew;
		}

		return Clamp(t, a, b);
	}

	////////////////////////////////////////////////////////////////
	//
	//	computePointAtDistance
	//
	////////////////////////////////////////////////////////////////

	Bezier2::position_type Bezier2::computePointAtDistance(const double distanceFromStart) const noexcept
	{
		return pointAt(computeTAtDistance(distanceFromStart));
	}

	////////////////////////////////////////////////////////////////
	//
	//  computeClosestT
	//
	////////////////////////////////////////////////////////////////

	double Bezier2::computeClosestT(const position_type& targetPoint) const
	{
		return detail::ClosestPointOnBezier(*this, targetPoint).parameter;
	}

	////////////////////////////////////////////////////////////////
	//
	//  computeClosestPoint
	//
	////////////////////////////////////////////////////////////////

	Bezier2::position_type Bezier2::computeClosestPoint(const position_type& targetPoint) const
	{
		return detail::ClosestPointOnBezier(*this, targetPoint).point;
	}

	////////////////////////////////////////////////////////////////
	//
	//	toLineString
	//
	////////////////////////////////////////////////////////////////

	LineString Bezier2::toLineString(int32 segments) const
	{
		segments = Max(1, segments);

		LineString pts(segments + 1);
		Vec2* pDst = pts.data();
		{
			// 始点
			*pDst++ = p0;

			for (int32 i = 1; i < segments; ++i)
			{
				const double t = (static_cast<double>(i) / segments);
				*pDst++ = pointAt(t);
			}

			// 終点
			*pDst = p2;
		}

		return pts;
	}

	////////////////////////////////////////////////////////////////
	//
	//	toLineStringAdaptive
	//
	////////////////////////////////////////////////////////////////

	LineString Bezier2::toLineStringAdaptive(const double targetError, const int32 maxSegments) const
	{
		LineString result;
		toLineStringAdaptive(result, targetError, maxSegments);
		return result;
	}

	void Bezier2::toLineStringAdaptive(LineString& destination, const double targetError, const int32 maxSegments) const
	{
		SIV3D_ASSERT(0 < targetError);
		SIV3D_ASSERT(1 <= maxSegments && maxSegments <= 4096);
		detail::BezierTessellation::Workspace workspace;
		const detail::BezierTessellation::Curve curve{ *this };
		detail::BezierTessellation::Flatten(destination, workspace, curve, curve, targetError, static_cast<uint32>(maxSegments));
	}

	////////////////////////////////////////////////////////////////
	//
	//	subcurve
	//
	////////////////////////////////////////////////////////////////

	Bezier2 Bezier2::subcurve(double t0, double t1) const noexcept
	{
		t0 = Clamp(t0, 0.0, 1.0);
		t1 = Clamp(t1, 0.0, 1.0);
		
		if ((t0 == 0.0) && (t1 == 1.0))
		{
			return *this;
		}

		if (t0 == t1)
		{
			const Vec2 p = pointAt(t0);
			return{ p, p, p };
		}

		if (t1 < t0)
		{
			return subcurve(t1, t0).reversed();
		}

		// まず t1 で split して左側 [0, t1] を取る
		const auto [left, _unused1] = split(t1);

		// 次に left を (t0/t1) で split して右側 [t0, t1] を取る
		return left.split(t0 / t1).second;
	}

	////////////////////////////////////////////////////////////////
	//
	//	computeBoundingRect
	//
	////////////////////////////////////////////////////////////////

	RectF Bezier2::computeBoundingRect() const noexcept
	{
		// 許容誤差の設定
		constexpr double Eps = (64.0 * std::numeric_limits<double>::epsilon());
		constexpr double tTol = (16.0 * Eps);

		auto Update1D = [](double p0, double p1, double p2, double& mn, double& mx) noexcept
		{
			// 多項式 P(t) = A t^2 + B t + C
			const double A = (p0 - 2.0 * p1 + p2);
			const double B = (2.0 * (p1 - p0));
			const double C = p0;

			// まず端点で初期化
			mn = Min(p0, p2);
			mx = Max(p0, p2);

			// 評価関数: P(t) の計算 (Horner's method with FMA)
			auto Eval = [&](double t) noexcept
			{
				return std::fma(std::fma(A, t, B), t, C);
			};

			// 候補 t の採用判定
			auto ConsiderT = [&](double t) noexcept
			{
				// 境界判定を少し緩め、採用する場合は [0,1] に clamp
				if (InRange(t, -tTol, (1.0 + tTol)))
				{
					t = Clamp(t, 0.0, 1.0);
					const double v = Eval(t);
					mn = Min(mn, v);
					mx = Max(mx, v);
				}
			};

			// 係数のスケール（微小値判定用）
			const double scale = Max({ Abs(p0), Abs(p1), Abs(p2), 1.0 });

			// 導関数 P'(t) = 2A t + B = 0 を解く
			// A が極小の場合は線形とみなす（極値なし、端点のみ）
			if (Abs(A) <= (Eps * scale))
			{
				return;
			}

			// t = -B / 2A
			ConsiderT(-B / (2.0 * A));
		};

		double minX, maxX, minY, maxY;
		Update1D(p0.x, p1.x, p2.x, minX, maxX);
		Update1D(p0.y, p1.y, p2.y, minY, maxY);
		return{ minX, minY, (maxX - minX), (maxY - minY) };
	}

	////////////////////////////////////////////////////////////////
	//
	//	paint
	//
	////////////////////////////////////////////////////////////////

	const Bezier2& Bezier2::paint(const ImagePaintTarget dst, const Color& color, const EnableAntialiasing enableAntialiasing, const double targetError, const int32 maxSegments) const
	{
		return paint(dst, LineCap::Round, 1.0, color, enableAntialiasing, targetError, maxSegments);
	}

	const Bezier2& Bezier2::paint(const ImagePaintTarget dst, double thickness, const Color& color, const EnableAntialiasing enableAntialiasing, const double targetError, const int32 maxSegments) const
	{
		return paint(dst, LineCap::Round, thickness, color, enableAntialiasing, targetError, maxSegments);
	}

	const Bezier2& Bezier2::paint(const ImagePaintTarget dst, const LineCap lineCap, double thickness, const Color& color, const EnableAntialiasing enableAntialiasing, const double targetError, const int32 maxSegments) const
	{
		return paint(dst, lineCap, lineCap, thickness, color, enableAntialiasing, targetError, maxSegments);
	}

	const Bezier2& Bezier2::paint(const ImagePaintTarget dst, const LineCap startCap, const LineCap endCap, double thickness, const Color& color, const EnableAntialiasing enableAntialiasing, const double targetError, const int32 maxSegments) const
	{
		toLineStringAdaptive(targetError, maxSegments).paint(dst, startCap, endCap, thickness, color, enableAntialiasing);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	overwrite
	//
	////////////////////////////////////////////////////////////////

	const Bezier2& Bezier2::overwrite(const MutableImageView dst, const Color& color, const EnableAntialiasing enableAntialiasing, const double targetError, const int32 maxSegments) const
	{
		return overwrite(dst, LineCap::Round, 1.0, color, enableAntialiasing, targetError, maxSegments);
	}

	const Bezier2& Bezier2::overwrite(const MutableImageView dst, double thickness, const Color& color, const EnableAntialiasing enableAntialiasing, const double targetError, const int32 maxSegments) const
	{
		return overwrite(dst, LineCap::Round, thickness, color, enableAntialiasing, targetError, maxSegments);
	}

	const Bezier2& Bezier2::overwrite(const MutableImageView dst, const LineCap lineCap, double thickness, const Color& color, const EnableAntialiasing enableAntialiasing, const double targetError, const int32 maxSegments) const
	{
		return overwrite(dst, lineCap, lineCap, thickness, color, enableAntialiasing, targetError, maxSegments);
	}

	const Bezier2& Bezier2::overwrite(const MutableImageView dst, const LineCap startCap, const LineCap endCap, double thickness, const Color& color, const EnableAntialiasing enableAntialiasing, const double targetError, const int32 maxSegments) const
	{
		toLineStringAdaptive(targetError, maxSegments).overwrite(dst, startCap, endCap, thickness, color, enableAntialiasing);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	paintArrow
	//
	////////////////////////////////////////////////////////////////

	const Bezier2& Bezier2::paintArrow(const ImagePaintTarget dst, const double thickness, const SizeF& headSize, const Color& color, const EnableAntialiasing enableAntialiasing, const double targetError, const int32 maxSegments) const
	{
		return paintArrow(dst, LineCap::Flat, thickness, headSize, color, enableAntialiasing, targetError, maxSegments);
	}

	const Bezier2& Bezier2::paintArrow(const ImagePaintTarget dst, const LineCap startCap, const double thickness, const SizeF& headSize, const Color& color, const EnableAntialiasing enableAntialiasing, const double targetError, const int32 maxSegments) const
	{
		detail::ImageShape::BezierArrow(dst.view(), *this, startCap, thickness, headSize, color, dst.blendMode(), enableAntialiasing, targetError, maxSegments);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	overwriteArrow
	//
	////////////////////////////////////////////////////////////////

	const Bezier2& Bezier2::overwriteArrow(const MutableImageView dst, const double thickness, const SizeF& headSize, const Color& color, const EnableAntialiasing enableAntialiasing, const double targetError, const int32 maxSegments) const
	{
		return overwriteArrow(dst, LineCap::Flat, thickness, headSize, color, enableAntialiasing, targetError, maxSegments);
	}

	const Bezier2& Bezier2::overwriteArrow(const MutableImageView dst, const LineCap startCap, const double thickness, const SizeF& headSize, const Color& color, const EnableAntialiasing enableAntialiasing, const double targetError, const int32 maxSegments) const
	{
		detail::ImageShape::BezierArrow(dst, *this, startCap, thickness, headSize, color, ImagePixel::BlendMode::Overwrite, enableAntialiasing, targetError, maxSegments);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	paintDoubleHeadedArrow
	//
	////////////////////////////////////////////////////////////////

	const Bezier2& Bezier2::paintDoubleHeadedArrow(const ImagePaintTarget dst, const double thickness, const SizeF& headSize, const Color& color, const EnableAntialiasing enableAntialiasing, const double targetError, const int32 maxSegments) const
	{
		detail::ImageShape::BezierDoubleArrow(dst.view(), *this, thickness, headSize, color, dst.blendMode(), enableAntialiasing, targetError, maxSegments);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	overwriteDoubleHeadedArrow
	//
	////////////////////////////////////////////////////////////////

	const Bezier2& Bezier2::overwriteDoubleHeadedArrow(const MutableImageView dst, const double thickness, const SizeF& headSize, const Color& color, const EnableAntialiasing enableAntialiasing, const double targetError, const int32 maxSegments) const
	{
		detail::ImageShape::BezierDoubleArrow(dst, *this, thickness, headSize, color, ImagePixel::BlendMode::Overwrite, enableAntialiasing, targetError, maxSegments);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	draw
	//
	////////////////////////////////////////////////////////////////

	const Bezier2& Bezier2::draw(const ColorF& color, const double targetError, const int32 maxSegments) const
	{
		return draw(LineCap::Square, LineCap::Square, 1.0, color, targetError, maxSegments);
	}

	const Bezier2& Bezier2::draw(const double thickness, const ColorF& color, const double targetError, const int32 maxSegments) const
	{
		return draw(LineCap::Square, LineCap::Square, thickness, color, targetError, maxSegments);
	}

	const Bezier2& Bezier2::draw(const LineCap lineCap, const double thickness, const ColorF& color, const double targetError, const int32 maxSegments) const
	{
		return draw(lineCap, lineCap, thickness, color, targetError, maxSegments);
	}

	const Bezier2& Bezier2::draw(const LineCap startCap, const LineCap endCap, const double thickness, const ColorF& color, const double targetError, const int32 maxSegments) const
	{
		SIV3D_ENGINE(Renderer2D)->addBezier(*this, startCap, endCap, static_cast<float>(thickness), color.toFloat4(), targetError, maxSegments);
		return *this;
	}

	const Bezier2& Bezier2::draw(const Arg::start_<ColorF> startColor, const Arg::end_<ColorF> endColor, const double targetError, const int32 maxSegments) const
	{
		return draw(LineCap::Square, LineCap::Square, 1.0, startColor, endColor, targetError, maxSegments);
	}

	const Bezier2& Bezier2::draw(const double thickness, const Arg::start_<ColorF> startColor, const Arg::end_<ColorF> endColor, const double targetError, const int32 maxSegments) const
	{
		return draw(LineCap::Square, LineCap::Square, thickness, startColor, endColor, targetError, maxSegments);
	}

	const Bezier2& Bezier2::draw(const LineCap lineCap, const double thickness, const Arg::start_<ColorF> startColor, const Arg::end_<ColorF> endColor, const double targetError, const int32 maxSegments) const
	{
		return draw(lineCap, lineCap, thickness, startColor, endColor, targetError, maxSegments);
	}

	const Bezier2& Bezier2::draw(const LineCap startCap, const LineCap endCap, const double thickness, const Arg::start_<ColorF> startColor, const Arg::end_<ColorF> endColor, const double targetError, const int32 maxSegments) const
	{
		SIV3D_ENGINE(Renderer2D)->addBezier(*this, startCap, endCap, static_cast<float>(thickness), startColor->toFloat4(), endColor->toFloat4(), targetError, maxSegments);
		return *this;
	}

	const Bezier2& Bezier2::draw(const LineStyle& style, const double thickness, const ColorF& color, const double targetError, const int32 maxSegments) const
	{
		if (thickness == 0.0) return *this;
		SIV3D_ENGINE(Renderer2D)->addBezierStyled(*this, static_cast<float>(thickness), style, color.toFloat4(), targetError, maxSegments);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawArrow
	//
	////////////////////////////////////////////////////////////////

	const Bezier2& Bezier2::drawArrow(const double thickness, const SizeF& headSize, const ColorF& color, const double targetError, const int32 maxSegments) const
	{
		return drawArrow(LineCap::Flat, thickness, headSize, color, targetError, maxSegments);
	}

	const Bezier2& Bezier2::drawArrow(const LineCap startCap, const double thickness, const SizeF& headSize, const ColorF& color, const double targetError, const int32 maxSegments) const
	{
		if ((thickness <= 0.0) || (headSize.x <= 0.0) || (headSize.y <= 0.0)) return *this;
		SIV3D_ENGINE(Renderer2D)->addBezierArrow(*this, startCap, static_cast<float>(thickness), headSize, color.toFloat4(), targetError, maxSegments);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawDoubleHeadedArrow
	//
	////////////////////////////////////////////////////////////////

	const Bezier2& Bezier2::drawDoubleHeadedArrow(const double thickness, const SizeF& headSize, const ColorF& color, const double targetError, const int32 maxSegments) const
	{
		if ((thickness <= 0.0) || (headSize.x <= 0.0) || (headSize.y <= 0.0)) return *this;
		SIV3D_ENGINE(Renderer2D)->addBezierDoubleHeadedArrow(*this, static_cast<float>(thickness), headSize, color.toFloat4(), targetError, maxSegments);
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	Formatter
	//
	////////////////////////////////////////////////////////////////

	void Formatter(FormatData& formatData, const Bezier2& value)
	{
		formatData.string.append(U"(("_sv);
		detail::AppendFloat(formatData.string, value.p0.x);
		formatData.string.append(U", "_sv);
		detail::AppendFloat(formatData.string, value.p0.y);
		formatData.string.append(U"), ("_sv);
		detail::AppendFloat(formatData.string, value.p1.x);
		formatData.string.append(U", "_sv);
		detail::AppendFloat(formatData.string, value.p1.y);
		formatData.string.append(U"), ("_sv);
		detail::AppendFloat(formatData.string, value.p2.x);
		formatData.string.append(U", "_sv);
		detail::AppendFloat(formatData.string, value.p2.y);
		formatData.string.append(U"))"_sv);
	}

	////////////////////////////////////////////////////////////////
	//
	//	(private function)
	//
	////////////////////////////////////////////////////////////////

	double Bezier2::speed(double t) const noexcept
	{
		t = Clamp(t, 0.0, 1.0);
		return derivativeAt(t).length();
	}

	double Bezier2::integrateSpeed(double a, double b) const noexcept
	{
		a = Clamp(a, 0.0, 1.0);
		b = Clamp(b, 0.0, 1.0);
		if (b <= a)
		{
			return 0.0;
		}

		const double m = (0.5 * (a + b));
		const double h = (0.5 * (b - a));

		double local = 0.0;
		for (int32 k = 0; k < 5; ++k)
		{
			local += GL5_W[k] * speed(m + h * GL5_X[k]);
		}

		return (h * local);
	}

	void Bezier2::ThrowControlPointAtIndexOutOfRange()
	{
		throw std::out_of_range{ "Bezier2::controlPointAtIndex() index out of range" };
	}
}

////////////////////////////////////////////////////////////////
//
//	fmt
//
////////////////////////////////////////////////////////////////

fmt::format_context::iterator fmt::formatter<s3d::Bezier2>::format(const s3d::Bezier2& value, fmt::format_context& ctx) const
{
	if (tag.empty())
	{
		return fmt::format_to(ctx.out(), "(({}, {}), ({}, {}), ({}, {}))", value.p0.x, value.p0.y, value.p1.x, value.p1.y, value.p2.x, value.p2.y);
	}
	else
	{
		const std::string format
			= ("(({:" + tag + "}, {:" + tag + "}), ({:" + tag + "}, {:" + tag + "}), ({:" + tag + "}, {:" + tag + "}))");
		return fmt::vformat_to(ctx.out(), format, fmt::make_format_args(value.p0.x, value.p0.y, value.p1.x, value.p1.y, value.p2.x, value.p2.y));
	}
}

s3d::ParseContext::iterator fmt::formatter<s3d::Bezier2, s3d::char32>::parse(s3d::ParseContext& ctx)
{
	return s3d::FmtHelper::GetFormatTag(tag, ctx);
}

s3d::BufferContext::iterator fmt::formatter<s3d::Bezier2, s3d::char32>::format(const s3d::Bezier2& value, s3d::BufferContext& ctx) const
{
	if (tag.empty())
	{
		return format_to(ctx.out(), U"(({}, {}), ({}, {}), ({}, {}))", value.p0.x, value.p0.y, value.p1.x, value.p1.y, value.p2.x, value.p2.y);
	}
	else
	{
		const std::u32string format
			= (U"(({:" + tag + U"}, {:" + tag + U"}), ({:" + tag + U"}, {:" + tag + U"}), ({:" + tag + U"}, {:" + tag + U"}))");
		return format_to(ctx.out(), format, value.p0.x, value.p0.y, value.p1.x, value.p1.y, value.p2.x, value.p2.y);
	}
}

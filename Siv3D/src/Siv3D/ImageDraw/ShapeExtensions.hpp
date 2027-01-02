// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Licensed under the MIT License.

# pragma once
# include <Siv3D/ImageDraw.hpp>
# include <array>

namespace s3d::detail::ImageShape
{
	void Rounded(MutableImageView, const RectF&, std::array<double, 4> radii, Color, ImagePixel::BlendMode, EnableAntialiasing);
	void RoundedFrame(MutableImageView, const RectF&, std::array<double, 4> radii, double inner, double outer, Color, ImagePixel::BlendMode, EnableAntialiasing);
	void Balloon(MutableImageView, const RoundRect&, const Vec2& target, double tailWidth, Color, ImagePixel::BlendMode, EnableAntialiasing);
	void BalloonFrame(MutableImageView, const RoundRect&, const Vec2& target, double tailWidth, double thickness, Color, ImagePixel::BlendMode, EnableAntialiasing);
	void Crescent(MutableImageView, const Circle&, double openingAngle, double width, Color, ImagePixel::BlendMode, EnableAntialiasing);
	void Teardrop(MutableImageView, const Circle&, const Vec2& tip, Color, ImagePixel::BlendMode, EnableAntialiasing);
	void CircleArc(MutableImageView, const Circle&, LineCap startCap, LineCap endCap, double startAngle, double angle, double inner, double outer, Color, ImagePixel::BlendMode, EnableAntialiasing, ImageDraw::DstAlpha = ImageDraw::DstAlpha::UseStored);
	void CircleTrimmedArc(MutableImageView, const Circle&, double startAngle, double angle, double innerThickness, double outerThickness, double trim, Color, ImagePixel::BlendMode, EnableAntialiasing);
	void EllipseRotated(MutableImageView, const Ellipse&, double rotation, Color, ImagePixel::BlendMode, EnableAntialiasing);
	void EllipseFrameRotated(MutableImageView, const Ellipse&, double rotation, double innerThickness, double outerThickness, Color, ImagePixel::BlendMode, EnableAntialiasing);
	void EllipseArc(MutableImageView, const Ellipse&, LineCap startCap, LineCap endCap, double startAngle, double angle, double inner, double outer, Color, ImagePixel::BlendMode, EnableAntialiasing);
	void BezierArrow(MutableImageView, const Bezier2&, LineCap startCap, double thickness, const SizeF& headSize, Color, ImagePixel::BlendMode, EnableAntialiasing, double targetError, int32 maxSegments);
	void BezierDoubleArrow(MutableImageView, const Bezier2&, double thickness, const SizeF& headSize, Color, ImagePixel::BlendMode, EnableAntialiasing, double targetError, int32 maxSegments);
	void BezierArrow(MutableImageView, const Bezier3&, LineCap startCap, double thickness, const SizeF& headSize, Color, ImagePixel::BlendMode, EnableAntialiasing, double targetError, int32 maxSegments);
	void BezierDoubleArrow(MutableImageView, const Bezier3&, double thickness, const SizeF& headSize, Color, ImagePixel::BlendMode, EnableAntialiasing, double targetError, int32 maxSegments);
	void PolylineArrow(MutableImageView, std::span<const Vec2>, LineCap startCap, double thickness, const SizeF& headSize, Color, ImagePixel::BlendMode, EnableAntialiasing);
	void PolylineDoubleArrow(MutableImageView, std::span<const Vec2>, double thickness, const SizeF& headSize, Color, ImagePixel::BlendMode, EnableAntialiasing);
	void SplineArrow(MutableImageView, std::span<const Bezier3>, LineCap startCap, double thickness, const SizeF& headSize, Color, ImagePixel::BlendMode, EnableAntialiasing, double targetError, int32 maxSegmentsPerCurve);
	void SplineDoubleArrow(MutableImageView, std::span<const Bezier3>, double thickness, const SizeF& headSize, Color, ImagePixel::BlendMode, EnableAntialiasing, double targetError, int32 maxSegmentsPerCurve);
	void CircleArcArrow(MutableImageView, const Circle&, LineCap startCap, double startAngle, double angle, double thickness, const SizeF& headSize, Color, ImagePixel::BlendMode, EnableAntialiasing);
	void CircleArcDoubleArrow(MutableImageView, const Circle&, double startAngle, double angle, double thickness, const SizeF& headSize, Color, ImagePixel::BlendMode, EnableAntialiasing);
}

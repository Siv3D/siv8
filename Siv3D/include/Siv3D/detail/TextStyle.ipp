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

namespace s3d
{
	constexpr Float4 TextStyle::getShaderParams(const int32 fontBaseSize) const noexcept
	{
		if (type == Type::Glow)
		{
			constexpr float GlowReferenceSize = 64.0f;
			const float scale = (fontBaseSize / GlowReferenceSize);
			return{ (1.0f / (glow * scale)), 0.0f, 0.0f, 0.0f };
		}

		const float texelsPerPercent = (fontBaseSize * 0.01f);
		const Float2 offset = (shadowOffset * texelsPerPercent);
		if ((type == Type::SoftShadow) || (type == Type::OuterGlow))
		{
			// 影の減衰は字形の内外、外光は外側だけの距離を使う。
			const float r = Clamp((radius * texelsPerPercent), 0.0f, ((type == Type::SoftShadow) ? 8.0f : 16.0f));
			return{ r, ((r > 0.0f) ? (1.0f / r) : 0.0f), offset };
		}

		// RGB の閾値は正規化距離。丸い外縁には A の距離と比較するテクセル幅を渡す。
		constexpr float MSDFPixelRange = 16.0f;
		const float distancePerPercent = (texelsPerPercent / MSDFPixelRange);
		const float inner = (0.5f + innerThickness * distancePerPercent);
		if ((type == Type::RoundOutline) || (type == Type::RoundOutlineShadow))
		{
			return{ inner, Clamp((outerThickness * texelsPerPercent), 0.0f, 16.0f), offset };
		}

		return{ inner, (0.5f - outerThickness * distancePerPercent), offset };
	}

	constexpr TextStyle TextStyle::Default() noexcept
	{
		return{};
	}

	constexpr TextStyle TextStyle::CustomTextFontShader() noexcept
	{
		TextStyle style;
		style.type = Type::CustomTextFontShader;
		return style;
	}

	constexpr TextStyle TextStyle::CustomColorFontShader() noexcept
	{
		TextStyle style;
		style.type = Type::CustomColorFontShader;
		return style;
	}

	constexpr TextStyle TextStyle::Outline(const double thickness, const ColorF& color) noexcept
	{
		return Outline((thickness * 0.5), (thickness * 0.5), color);
	}

	constexpr TextStyle TextStyle::Outline(const double inner, const double outer, const ColorF& color) noexcept
	{
		TextStyle style;
		style.type = Type::Outline;
		style.innerThickness = static_cast<float>(inner);
		style.outerThickness = static_cast<float>(outer);
		style.outlineColor = color.premultiplied().toFloat4();
		return style;
	}

	constexpr TextStyle TextStyle::RoundOutline(const double thickness, const ColorF& color) noexcept
	{
		return RoundOutline((thickness * 0.5), (thickness * 0.5), color);
	}

	constexpr TextStyle TextStyle::RoundOutline(const double inner, const double outer, const ColorF& color) noexcept
	{
		TextStyle style = Outline(inner, outer, color);
		style.type = Type::RoundOutline;
		return style;
	}

	constexpr TextStyle TextStyle::Shadow(const Vec2& offset, const ColorF& color) noexcept
	{
		TextStyle style;
		style.type = Type::Shadow;
		style.shadowOffset = offset;
		style.shadowColor = color.premultiplied().toFloat4();
		return style;
	}

	constexpr TextStyle TextStyle::SoftShadow(const Vec2& offset, const double radius, const ColorF& color) noexcept
	{
		TextStyle style = Shadow(offset, color);
		style.type = Type::SoftShadow;
		style.radius = static_cast<float>(radius);
		return style;
	}

	constexpr TextStyle TextStyle::OutlineShadow(const double thickness, const ColorF& outlineColor, const Vec2& offset, const ColorF& shadowColor) noexcept
	{
		return OutlineShadow((thickness * 0.5), (thickness * 0.5), outlineColor, offset, shadowColor);
	}

	constexpr TextStyle TextStyle::OutlineShadow(const double inner, const double outer, const ColorF& outlineColor, const Vec2& offset, const ColorF& shadowColor) noexcept
	{
		TextStyle style = Outline(inner, outer, outlineColor);
		style.type = Type::OutlineShadow;
		style.shadowOffset = offset;
		style.shadowColor = shadowColor.premultiplied().toFloat4();
		return style;
	}

	constexpr TextStyle TextStyle::OutlineShadow(const double thickness, const Vec2& offset, const ColorF& outlineColor, const ColorF& shadowColor) noexcept
	{
		return OutlineShadow(thickness, outlineColor, offset, shadowColor);
	}

	constexpr TextStyle TextStyle::OutlineShadow(const double inner, const double outer, const Vec2& offset, const ColorF& outlineColor, const ColorF& shadowColor) noexcept
	{
		return OutlineShadow(inner, outer, outlineColor, offset, shadowColor);
	}

	constexpr TextStyle TextStyle::RoundOutlineShadow(const double thickness, const ColorF& outlineColor, const Vec2& offset, const ColorF& shadowColor) noexcept
	{
		return RoundOutlineShadow((thickness * 0.5), (thickness * 0.5), outlineColor, offset, shadowColor);
	}

	constexpr TextStyle TextStyle::RoundOutlineShadow(const double inner, const double outer, const ColorF& outlineColor, const Vec2& offset, const ColorF& shadowColor) noexcept
	{
		TextStyle style = OutlineShadow(inner, outer, outlineColor, offset, shadowColor);
		style.type = Type::RoundOutlineShadow;
		return style;
	}

	constexpr TextStyle TextStyle::RoundOutlineShadow(const double thickness, const Vec2& offset, const ColorF& outlineColor, const ColorF& shadowColor) noexcept
	{
		return RoundOutlineShadow(thickness, outlineColor, offset, shadowColor);
	}

	constexpr TextStyle TextStyle::RoundOutlineShadow(const double inner, const double outer, const Vec2& offset, const ColorF& outlineColor, const ColorF& shadowColor) noexcept
	{
		return RoundOutlineShadow(inner, outer, outlineColor, offset, shadowColor);
	}

	constexpr TextStyle TextStyle::Glow(const double p) noexcept
	{
		if (p == 0.0)
		{
			return Default();
		}

		TextStyle style;
		style.type = Type::Glow;
		style.glow = static_cast<float>(p);
		return style;
	}

	constexpr TextStyle TextStyle::OuterGlow(const double radius, const ColorF& color) noexcept
	{
		TextStyle style;
		style.type = Type::OuterGlow;
		style.radius = static_cast<float>(radius);
		style.outlineColor = color.premultiplied().toFloat4();
		return style;
	}
}

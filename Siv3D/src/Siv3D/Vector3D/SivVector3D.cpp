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

# include <Siv3D/PointsAndVectors.hpp>
# include <Siv3D/Box.hpp>
# include <Siv3D/Sphere.hpp>
# include <Siv3D/FormatData.hpp>
# include <Siv3D/FloatFormatter.hpp>

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	clamped
	//
	////////////////////////////////////////////////////////////////

	template <>
	Vector3D<float> Vector3D<float>::clamped(const Box& box) const noexcept
	{
		const Vec3 halfSize = (box.size * 0.5);
		return{
			Clamp(x, static_cast<value_type>(box.center.x - halfSize.x), static_cast<value_type>(box.center.x + halfSize.x)),
			Clamp(y, static_cast<value_type>(box.center.y - halfSize.y), static_cast<value_type>(box.center.y + halfSize.y)),
			Clamp(z, static_cast<value_type>(box.center.z - halfSize.z), static_cast<value_type>(box.center.z + halfSize.z)) };
	}

	template <>
	Vector3D<double> Vector3D<double>::clamped(const Box& box) const noexcept
	{
		const Vec3 halfSize = (box.size * 0.5);
		return{
			Clamp(x, (box.center.x - halfSize.x), (box.center.x + halfSize.x)),
			Clamp(y, (box.center.y - halfSize.y), (box.center.y + halfSize.y)),
			Clamp(z, (box.center.z - halfSize.z), (box.center.z + halfSize.z)) };
	}

	////////////////////////////////////////////////////////////////
	//
	//	asSphere
	//
	////////////////////////////////////////////////////////////////

	template <>
	Sphere Vector3D<float>::asSphere(const double r) const noexcept
	{
		return{ *this, r };
	}

	template <>
	Sphere Vector3D<double>::asSphere(const double r) const noexcept
	{
		return{ *this, r };
	}

	template <>
	void Vector3D<double>::_Formatter(FormatData& formatData, const Vector3D<double>& value)
	{
		formatData.string.push_back(U'(');
		detail::AppendFloat(formatData.string, value.x);
		formatData.string.append(U", "_sv);
		detail::AppendFloat(formatData.string, value.y);
		formatData.string.append(U", "_sv);
		detail::AppendFloat(formatData.string, value.z);
		formatData.string.push_back(U')');
	}

	template <>
	void Vector3D<float>::_Formatter(FormatData& formatData, const Vector3D<float>& value)
	{
		formatData.string.push_back(U'(');
		detail::AppendFloat(formatData.string, value.x);
		formatData.string.append(U", "_sv);
		detail::AppendFloat(formatData.string, value.y);
		formatData.string.append(U", "_sv);
		detail::AppendFloat(formatData.string, value.z);
		formatData.string.push_back(U')');
	}

	template struct Vector3D<float>;
	template struct Vector3D<double>;
}

////////////////////////////////////////////////////////////////
//
//	fmt
//
////////////////////////////////////////////////////////////////

fmt::format_context::iterator fmt::formatter<s3d::Float3>::format(const s3d::Float3& value, fmt::format_context& ctx) const
{
	if (tag.empty())
	{
		return fmt::format_to(ctx.out(), "({}, {}, {})", value.x, value.y, value.z);
	}
	else
	{
		const std::string format
			= ("({:" + tag + "}, {:" + tag + "}, {:" + tag + "})");
		return fmt::vformat_to(ctx.out(), format, fmt::make_format_args(value.x, value.y, value.z));
	}
}

fmt::format_context::iterator fmt::formatter<s3d::Vec3>::format(const s3d::Vec3& value, fmt::format_context& ctx) const
{
	if (tag.empty())
	{
		return fmt::format_to(ctx.out(), "({}, {}, {})", value.x, value.y, value.z);
	}
	else
	{
		const std::string format
			= ("({:" + tag + "}, {:" + tag + "}, {:" + tag + "})");
		return fmt::vformat_to(ctx.out(), format, fmt::make_format_args(value.x, value.y, value.z));
	}
}

s3d::ParseContext::iterator fmt::formatter<s3d::Float3, s3d::char32>::parse(s3d::ParseContext& ctx)
{
	return s3d::FmtHelper::GetFormatTag(tag, ctx);
}

s3d::BufferContext::iterator fmt::formatter<s3d::Float3, s3d::char32>::format(const s3d::Float3& value, s3d::BufferContext& ctx) const
{
	if (tag.empty())
	{
		return format_to(ctx.out(), U"({}, {}, {})", value.x, value.y, value.z);
	}
	else
	{
		const std::u32string format
			= (U"({:" + tag + U"}, {:" + tag + U"}, {:" + tag + U"})");
		return format_to(ctx.out(), format, value.x, value.y, value.z);
	}
}

s3d::ParseContext::iterator fmt::formatter<s3d::Vec3, s3d::char32>::parse(s3d::ParseContext& ctx)
{
	return s3d::FmtHelper::GetFormatTag(tag, ctx);
}

s3d::BufferContext::iterator fmt::formatter<s3d::Vec3, s3d::char32>::format(const s3d::Vec3& value, s3d::BufferContext& ctx) const
{
	if (tag.empty())
	{
		return format_to(ctx.out(), U"({}, {}, {})", value.x, value.y, value.z);
	}
	else
	{
		const std::u32string format
			= (U"({:" + tag + U"}, {:" + tag + U"}, {:" + tag + U"})");
		return format_to(ctx.out(), format, value.x, value.y, value.z);
	}
}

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
	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	constexpr StereoSampleFloat32::StereoSampleFloat32(const value_type mono) noexcept
		: left{ mono }
		, right{ mono } {}

	constexpr StereoSampleFloat32::StereoSampleFloat32(const value_type _left, const value_type _right) noexcept
		: left{ _left }
		, right{ _right } {}

	constexpr StereoSampleFloat32::StereoSampleFloat32(const StereoSampleInt16 sample) noexcept
		: left{ Int16ToFloat32(sample.left) }
		, right{ Int16ToFloat32(sample.right) } {}

	////////////////////////////////////////////////////////////////
	//
	//	operator =
	//
	////////////////////////////////////////////////////////////////

	constexpr StereoSampleFloat32& StereoSampleFloat32::operator =(const value_type mono) noexcept
	{
		return set(mono);
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator +, -, *, /
	//
	////////////////////////////////////////////////////////////////

	constexpr StereoSampleFloat32 StereoSampleFloat32::operator +(const StereoSampleFloat32 sample) const noexcept
	{
		return{ (left + sample.left), (right + sample.right) };
	}

	constexpr StereoSampleFloat32 StereoSampleFloat32::operator -() const noexcept
	{
		return{ -left, -right };
	}

	constexpr StereoSampleFloat32 StereoSampleFloat32::operator -(const StereoSampleFloat32 sample) const noexcept
	{
		return{ (left - sample.left), (right - sample.right) };
	}

	constexpr StereoSampleFloat32 StereoSampleFloat32::operator *(const value_type gain) const noexcept
	{
		return{ (left * gain), (right * gain) };
	}

	constexpr StereoSampleFloat32 StereoSampleFloat32::operator *(const StereoSampleFloat32 gains) const noexcept
	{
		return{ (left * gains.left), (right * gains.right) };
	}

	constexpr StereoSampleFloat32 StereoSampleFloat32::operator /(const value_type divisor) const noexcept
	{
		return{ (left / divisor), (right / divisor) };
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator +=, -=, *=, /=
	//
	////////////////////////////////////////////////////////////////

	constexpr StereoSampleFloat32& StereoSampleFloat32::operator +=(const StereoSampleFloat32 sample) & noexcept
	{
		return (*this = (*this + sample));
	}

	constexpr StereoSampleFloat32& StereoSampleFloat32::operator -=(const StereoSampleFloat32 sample) & noexcept
	{
		return (*this = (*this - sample));
	}

	constexpr StereoSampleFloat32& StereoSampleFloat32::operator *=(const value_type gain) & noexcept
	{
		return (*this = (*this * gain));
	}

	constexpr StereoSampleFloat32& StereoSampleFloat32::operator *=(const StereoSampleFloat32 gains) & noexcept
	{
		return (*this = (*this * gains));
	}

	constexpr StereoSampleFloat32& StereoSampleFloat32::operator /=(const value_type divisor) & noexcept
	{
		return (*this = (*this / divisor));
	}

	////////////////////////////////////////////////////////////////
	//
	//	set
	//
	////////////////////////////////////////////////////////////////

	constexpr StereoSampleFloat32& StereoSampleFloat32::set(const value_type mono) noexcept
	{
		left = mono;
		right = mono;
		return *this;
	}

	constexpr StereoSampleFloat32& StereoSampleFloat32::set(const value_type _left, const value_type _right) noexcept
	{
		left = _left;
		right = _right;
		return *this;
	}

	constexpr StereoSampleFloat32& StereoSampleFloat32::set(const StereoSampleFloat32 sample) noexcept
	{
		return (*this = sample);
	}

	////////////////////////////////////////////////////////////////
	//
	//	setZero
	//
	////////////////////////////////////////////////////////////////

	constexpr StereoSampleFloat32& StereoSampleFloat32::setZero() noexcept
	{
		return set(0.0f);
	}

	////////////////////////////////////////////////////////////////
	//
	//	swapChannels
	//
	////////////////////////////////////////////////////////////////

	constexpr StereoSampleFloat32& StereoSampleFloat32::swapChannels() noexcept
	{
		const value_type temp = left;
		left = right;
		right = temp;
		return *this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	toMono, peak, lerp
	//
	////////////////////////////////////////////////////////////////

	constexpr StereoSampleFloat32::value_type StereoSampleFloat32::toMono() const noexcept
	{
		return ((left + right) * 0.5f);
	}

	constexpr StereoSampleFloat32::value_type StereoSampleFloat32::peak() const noexcept
	{
		return s3d::Max(Abs(left), Abs(right));
	}

	constexpr StereoSampleFloat32 StereoSampleFloat32::lerp(const StereoSampleFloat32 other, const value_type f) const noexcept
	{
		return (*this + (other - *this) * f);
	}

	////////////////////////////////////////////////////////////////
	//
	//	toInt16
	//
	////////////////////////////////////////////////////////////////

	constexpr StereoSampleInt16 StereoSampleFloat32::toInt16() const noexcept
	{
		return StereoSampleInt16::FromFloat32(left, right);
	}

	////////////////////////////////////////////////////////////////
	//
	//	FromInt16
	//
	////////////////////////////////////////////////////////////////

	constexpr StereoSampleFloat32 StereoSampleFloat32::FromInt16(const int16 mono) noexcept
	{
		const value_type f32 = Int16ToFloat32(mono);
		return{ f32, f32 };
	}

	constexpr StereoSampleFloat32 StereoSampleFloat32::FromInt16(const int16 left, const int16 right) noexcept
	{
		return{ Int16ToFloat32(left), Int16ToFloat32(right) };
	}

	constexpr StereoSampleFloat32 StereoSampleFloat32::FromInt16(const StereoSampleInt16 sample) noexcept
	{
		return FromInt16(sample.left, sample.right);
	}

	////////////////////////////////////////////////////////////////
	//
	//	Zero, Min, Max
	//
	////////////////////////////////////////////////////////////////

	constexpr StereoSampleFloat32 StereoSampleFloat32::Zero() noexcept
	{
		return{ 0.0f, 0.0f };
	}

	constexpr StereoSampleFloat32 StereoSampleFloat32::Min() noexcept
	{
		return{ -1.0f, -1.0f };
	}

	constexpr StereoSampleFloat32 StereoSampleFloat32::Max() noexcept
	{
		return{ 1.0f, 1.0f };
	}

	////////////////////////////////////////////////////////////////
	//
	//	Float32ToInt16, Int16ToFloat32
	//
	////////////////////////////////////////////////////////////////

	constexpr int16 StereoSampleFloat32::Float32ToInt16(const value_type x) noexcept
	{
		return StereoSampleInt16::Float32ToInt16(x);
	}

	constexpr StereoSampleFloat32::value_type StereoSampleFloat32::Int16ToFloat32(const int16 x) noexcept
	{
		return StereoSampleInt16::Int16ToFloat32(x);
	}
}

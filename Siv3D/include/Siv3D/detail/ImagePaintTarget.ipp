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
	inline ImagePaintTarget::ImagePaintTarget(Image& image, const IsAlphaPremultiplied premultiplied) noexcept
		: ImagePaintTarget{ MutableImageView{ image }, premultiplied } {}

	constexpr ImagePaintTarget::ImagePaintTarget(const MutableImageView view, const IsAlphaPremultiplied premultiplied) noexcept
		: m_view{ view }
		, m_premultiplied{ premultiplied } {}

	constexpr MutableImageView ImagePaintTarget::view() const noexcept
	{
		return m_view;
	}

	constexpr IsAlphaPremultiplied ImagePaintTarget::isAlphaPremultiplied() const noexcept
	{
		return m_premultiplied;
	}

	constexpr ImagePixel::BlendMode ImagePaintTarget::blendMode() const noexcept
	{
		return (m_premultiplied ? ImagePixel::BlendMode::SourceOverPremultipliedDst : ImagePixel::BlendMode::SourceOverStraightDst);
	}
}

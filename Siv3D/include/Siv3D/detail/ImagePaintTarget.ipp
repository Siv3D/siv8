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
	constexpr ImagePaintTarget::ImagePaintTarget(Image& image, const IsAlphaPremultiplied premultiplied) noexcept
		: m_image{ &image }
		, m_premultiplied{ premultiplied } {}

	constexpr Image& ImagePaintTarget::image() const noexcept
	{
		return *m_image;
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

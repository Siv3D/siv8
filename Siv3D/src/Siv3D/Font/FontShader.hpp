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
# include <Siv3D/PixelShader.hpp>
# include <Siv3D/FontMethod.hpp>
# include <Siv3D/TextStyle.hpp>

namespace s3d
{
	struct FontShader
	{
		PixelShader bitmapFont;

		PixelShader msdfFont;

		PixelShader msdfFontOutline;

		PixelShader msdfFontShadow;

		PixelShader msdfFontOutlineShadow;

		PixelShader msdfGlow;

		PixelShader msdfRoundOutline;

		PixelShader msdfRoundOutlineShadow;

		PixelShader msdfSoftShadow;

		PixelShader msdfOuterGlow;

		[[nodiscard]]
		const PixelShader& getFontShader(const FontMethod method, const TextStyle::Type type) const noexcept
		{
			if (method == FontMethod::Bitmap)
			{
				return bitmapFont;
			}

			switch (type)
			{
			case TextStyle::Type::Outline:
				return msdfFontOutline;
			case TextStyle::Type::Shadow:
				return msdfFontShadow;
			case TextStyle::Type::OutlineShadow:
				return msdfFontOutlineShadow;
			case TextStyle::Type::Glow:
				return msdfGlow;
			case TextStyle::Type::RoundOutline:
				return msdfRoundOutline;
			case TextStyle::Type::RoundOutlineShadow:
				return msdfRoundOutlineShadow;
			case TextStyle::Type::SoftShadow:
				return msdfSoftShadow;
			case TextStyle::Type::OuterGlow:
				return msdfOuterGlow;
			default:
				return msdfFont;
			}
		}
	};
}

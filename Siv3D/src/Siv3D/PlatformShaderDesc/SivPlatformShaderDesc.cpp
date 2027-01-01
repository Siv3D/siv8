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

# include <Siv3D/PlatformShaderDesc.hpp>
# include <Siv3D/VertexShader.hpp>
# include <Siv3D/PixelShader.hpp>

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	PlatformShaderDesc::PlatformShaderDesc(const Optional<HLSL>& hlsl, const Optional<MSL>& msl)
		: m_hlsl{ hlsl }
		, m_msl{ msl } {}

	////////////////////////////////////////////////////////////////
	//
	//	operator VertexShader
	//
	////////////////////////////////////////////////////////////////

	PlatformShaderDesc::operator VertexShader() const
	{
	# if SIV3D_PLATFORM(WINDOWS)
		SIV3D_ASSERT(m_hlsl);
		return *m_hlsl;
	# elif SIV3D_PLATFORM(MACOS)
		SIV3D_ASSERT(m_msl);
		return *m_msl;
	# else
		return{};
	# endif
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator PixelShader
	//
	////////////////////////////////////////////////////////////////

	PlatformShaderDesc::operator PixelShader() const
	{
	# if SIV3D_PLATFORM(WINDOWS)
		SIV3D_ASSERT(m_hlsl);
		return *m_hlsl;
	# elif SIV3D_PLATFORM(MACOS)
		SIV3D_ASSERT(m_msl);
		return *m_msl;
	# else
		return{};
	# endif
	}
}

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

# include "CEngineShader_D3D11.hpp"
# include <Siv3D/EngineShader/HLSLEngineShaders.hpp>
# include <Siv3D/HLSL.hpp>
# include <Siv3D/Error/InternalEngineError.hpp>
# include <Siv3D/EngineLog.hpp>

namespace s3d
{
	namespace
	{
		constexpr FilePathView ShaderDirectory = U"engine/shader/d3d11/";

		// 開発中は起動時に組み込みシェーダを再コンパイルし、配布用のバイトコードを更新する。
		constexpr bool RecompileEngineShaders = true;

		static void CompileShaders(const auto& entries, const ShaderStage stage)
		{
			for (const auto& entry : entries)
			{
				const auto result = Platform::Windows::CompileHLSLFromFile((ShaderDirectory + entry.source), stage, entry.entryPoint);
				if (not result)
				{
					throw InternalEngineError{ U"Failed to compile {} ({}): {}"_fmt(entry.source, entry.entryPoint, result.error()) };
				}

				if (not result->save(ShaderDirectory + entry.output))
				{
					throw InternalEngineError{ U"Failed to save engine shader {}{}"_fmt(ShaderDirectory, entry.output) };
				}
			}
		}

		static void LoadShaders(const auto& entries, auto& shaders)
		{
			shaders.reserve(std::size(entries));
			for (const auto& entry : entries)
			{
				shaders << HLSL{ ShaderDirectory + entry.output };
				if (not shaders.back())
				{
					throw InternalEngineError{ U"Failed to load engine shader {}{}"_fmt(ShaderDirectory, entry.output) };
				}
			}
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	CEngineShader_D3D11::~CEngineShader_D3D11()
	{
		LOG_SCOPED_DEBUG("CEngineShader_D3D11::~CEngineShader_D3D11()");
	}

	////////////////////////////////////////////////////////////////
	//
	//	init
	//
	////////////////////////////////////////////////////////////////

	void CEngineShader_D3D11::init()
	{
		LOG_SCOPED_DEBUG("CEngineShader_D3D11::init()");

		if constexpr (RecompileEngineShaders)
		{
			CompileShaders(HLSLEngineShaders::VertexShaders, ShaderStage::Vertex);
			CompileShaders(HLSLEngineShaders::PixelShaders, ShaderStage::Pixel);
		}

		LoadShaders(HLSLEngineShaders::VertexShaders, m_vertexShaders);
		LoadShaders(HLSLEngineShaders::PixelShaders, m_pixelShaders);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getVS
	//
	////////////////////////////////////////////////////////////////

	const VertexShader& CEngineShader_D3D11::getVS(const EngineVS vs) const
	{
		return m_vertexShaders[FromEnum(vs)];
	}

	////////////////////////////////////////////////////////////////
	//
	//	getPS
	//
	////////////////////////////////////////////////////////////////

	const PixelShader& CEngineShader_D3D11::getPS(const EnginePS ps) const
	{
		return m_pixelShaders[FromEnum(ps)];
	}
}

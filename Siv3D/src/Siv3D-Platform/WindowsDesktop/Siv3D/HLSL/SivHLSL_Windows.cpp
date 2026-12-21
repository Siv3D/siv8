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

# include "HLSLCompiler.hpp"

namespace s3d
{
	namespace Platform::Windows
	{
		////////////////////////////////////////////////////////////////
		//
		//	CompileHLSLFromSource
		//
		////////////////////////////////////////////////////////////////

		Result<Blob, String> CompileHLSLFromSource(const std::string_view source, const ShaderStage shaderStage, const StringView entryPoint, const HLSL::CompileOption option)
		{
			return HLSLCompiler::Compile(source, shaderStage, entryPoint, option);
		}

		Result<Blob, String> CompileHLSLFromSource(const StringView source, const ShaderStage shaderStage, const StringView entryPoint, const HLSL::CompileOption option)
		{
			return CompileHLSLFromSource(Unicode::ToUTF8(source), shaderStage, entryPoint, option);
		}

		bool CompileHLSLFromSource(const std::string_view source, const FilePathView outputPath, const ShaderStage shaderStage, const StringView entryPoint, const HLSL::CompileOption option)
		{
			const auto result = CompileHLSLFromSource(source, shaderStage, entryPoint, option);
			return (result && result->save(outputPath));
		}

		bool CompileHLSLFromSource(const StringView source, const FilePathView outputPath, const ShaderStage shaderStage, const StringView entryPoint, const HLSL::CompileOption option)
		{
			return CompileHLSLFromSource(Unicode::ToUTF8(source), outputPath, shaderStage, entryPoint, option);
		}

		////////////////////////////////////////////////////////////////
		//
		//	CompileHLSLFromFile
		//
		////////////////////////////////////////////////////////////////

		Result<Blob, String> CompileHLSLFromFile(const FilePathView hlslFilePath, const ShaderStage shaderStage, const StringView entryPoint, const HLSL::CompileOption option)
		{
			return HLSLCompiler::CompileFile(hlslFilePath, shaderStage, entryPoint, option);
		}

		bool CompileHLSLFromFile(const FilePathView hlslFilePath, const FilePathView outputPath, const ShaderStage shaderStage, const StringView entryPoint, const HLSL::CompileOption option)
		{
			const auto result = CompileHLSLFromFile(hlslFilePath, shaderStage, entryPoint, option);
			return (result && result->save(outputPath));
		}
	}
}

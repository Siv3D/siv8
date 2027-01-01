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
# include <Siv3D/HLSL.hpp>

namespace s3d::HLSLCompiler
{
	[[nodiscard]]
	Result<Blob, String> Compile(std::string_view source, ShaderStage stage, StringView entryPoint, HLSL::CompileOption option, StringView sourceName = {});

	[[nodiscard]]
	Result<Blob, String> CompileFile(FilePathView path, ShaderStage stage, StringView entryPoint, HLSL::CompileOption option);

	// シェーダ作成時のみ、コンパイル済みの DXBC も受け付ける。
	[[nodiscard]]
	Blob Load(std::unique_ptr<IReader> reader, FilePathView pathHint, ShaderStage stage, StringView entryPoint);
}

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

# include "Siv3DTest.hpp"

# if SIV3D_PLATFORM(WINDOWS)

namespace
{
	using Platform::Windows::CompileHLSLFromFile;
	using Platform::Windows::CompileHLSLFromSource;

	constexpr FilePathView ShaderPath = U"example/shader/hlsl/constant_buffer.hlsl";
}

TEST_CASE("HLSL.source_file_and_bytecode_drawing")
{
	TextFileReader reader{ ShaderPath };
	std::string source;
	REQUIRE(reader.readAll(source));
	const auto vsCode = CompileHLSLFromSource(source, ShaderStage::Vertex, U"VS_Offset");
	const auto psCode = CompileHLSLFromFile(ShaderPath, ShaderStage::Pixel, U"PS_TintShape");
	REQUIRE(vsCode.has_value());
	REQUIRE(psCode.has_value());

	const FilePath vsPath = Test::OutputPath(U"hlsl/offset.vs");
	const FilePath psPath = Test::OutputPath(U"hlsl/tint.ps");
	REQUIRE(CompileHLSLFromFile(ShaderPath, vsPath, ShaderStage::Vertex, U"VS_Offset"));
	REQUIRE(CompileHLSLFromSource(source, psPath, ShaderStage::Pixel, U"PS_TintShape"));

	REQUIRE(System::Update());
	const Transformer2D local{ Mat3x2::Identity(), Transformer2D::Target::SetLocal };
	const Transformer2D camera{ Mat3x2::Identity(), Transformer2D::Target::SetCamera };
	const ScopedRenderStates2D states{ BlendState::Opaque };
	const ScopedVSConstantBuffer2D offset{ 2, ConstantBuffer<Float4>{ Float4{ 2, 0, 0, 0 } } };
	const ScopedPSConstantBuffer2D tint{ 2, ConstantBuffer<Float4>{ Float4{ 1, 0, 0, 1 } } };
	Image expected{ 8, 8, Palette::Black };
	expected(2, 0, 4, 8).fill(Palette::Red);
	const auto check = [&](const char* route, const VertexShader& vs, const PixelShader& ps)
	{
		CAPTURE(route);
		REQUIRE(vs);
		REQUIRE(ps);
		const RenderTexture output{ expected.size(), Palette::Black };
		REQUIRE(output);
		{
			const ScopedRenderTarget2D target{ output };
			const ScopedCustomShader2D shader{ vs, ps };
			Rect{ 0, 0, 4, 8 }.draw();
		}
		Image actual;
		REQUIRE(output.readAsImage(actual));
		CHECK(actual == expected);
	};
	check("source", HLSL::FromSource(source, U"VS_Offset"), HLSL::FromSource(source, U"PS_TintShape"));
	check("file", HLSL{ FilePath{ ShaderPath }, U"VS_Offset" }, HLSL{ FilePath{ ShaderPath }, U"PS_TintShape" });
	check("bytecode", HLSL::FromBytecode(*vsCode), HLSL::FromBytecode(*psCode));
	// A precompiled file must bypass source compilation and entry point lookup.
	check("precompiled file", HLSL{ vsPath, U"MissingEntryPoint" }, HLSL{ psPath, U"MissingEntryPoint" });
	check("readers",
		VertexShader::HLSL(MemoryViewReader{ source.data(), source.size() }, U"VS_Offset"),
		PixelShader::HLSL(MemoryViewReader{ psCode->data(), psCode->size() }, U"MissingEntryPoint"));
}

TEST_CASE("HLSL.file_diagnostics")
{
	const FilePath missingPath = Test::OutputPath(U"hlsl/missing.hlsl");
	const FilePath emptyPath = Test::OutputPath(U"hlsl/blank.hlsl");
	REQUIRE(Blob{}.save(emptyPath));
	const auto missing = CompileHLSLFromFile(missingPath, ShaderStage::Pixel, U"PS");
	const auto empty = CompileHLSLFromFile(emptyPath, ShaderStage::Pixel, U"PS");
	REQUIRE_FALSE(missing.has_value());
	REQUIRE_FALSE(empty.has_value());
	CHECK(missing.error().contains(missingPath));
	CHECK(missing.error().contains(U"open"));
	CHECK(empty.error().contains(emptyPath));
	CHECK(empty.error().contains(U"empty"));

	const FilePath outputPath = Test::OutputPath(U"hlsl/saved.vs");
	const Blob previous{ "DXBC", 4 };
	REQUIRE(previous.save(outputPath));
	CHECK_FALSE(CompileHLSLFromFile(ShaderPath, outputPath, ShaderStage::Vertex, U"MissingEntryPoint"));
	CHECK(Blob{ outputPath } == previous);
}

TEST_CASE("HLSL.entry_point_diagnostics_and_compile_options")
{
	constexpr StringView valid = U"float4 PS() : SV_TARGET { return float4(1, 0, 0, 1); }";
	const auto source = CompileHLSLFromSource(valid, ShaderStage::Pixel, U"MissingEntryPoint");
	const auto file = CompileHLSLFromFile(ShaderPath, ShaderStage::Vertex, U"MissingEntryPoint");
	REQUIRE_FALSE(source.has_value());
	REQUIRE_FALSE(file.has_value());
	CHECK(source.error().contains(U"MissingEntryPoint"));
	CHECK(file.error().contains(U"MissingEntryPoint"));

	// Implicit vector truncation is a warning, promoted to an error by Default.
	constexpr StringView warning = U"float4 PS(float4 c : COLOR0) : SV_TARGET { float3 rgb = c; return float4(rgb, 1); }";
	const auto strict = CompileHLSLFromSource(warning, ShaderStage::Pixel, U"PS");
	REQUIRE_FALSE(strict.has_value());
	CHECK(not strict.error().isEmpty());
	CHECK(CompileHLSLFromSource(warning, ShaderStage::Pixel, U"PS", HLSL::CompileOption::OptimizationLevel3).has_value());
}

# endif

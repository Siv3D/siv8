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
# include <Siv3D/DLL.hpp>
# include <Siv3D/EngineLog.hpp>
# include <Siv3D/TextFileReader.hpp>
# include <Siv3D/Windows/ComPtr.hpp>
# include <d3dcompiler.h>

namespace s3d::HLSLCompiler
{
	namespace
	{
		struct CompilerLibrary
		{
			LibraryHandle handle = DLL::LoadSystemLibrary(L"d3dcompiler_47.dll");

			CompilerLibrary() = default;
			CompilerLibrary(const CompilerLibrary&) = delete;
			CompilerLibrary& operator =(const CompilerLibrary&) = delete;

			~CompilerLibrary()
			{
				DLL::Unload(handle);
			}
		};

		[[nodiscard]]
		static constexpr const char* ToTargetName(const ShaderStage stage) noexcept
		{
			switch (stage)
			{
			case ShaderStage::Vertex:
				return "vs_4_0";
			case ShaderStage::Pixel:
				return "ps_4_0";
			default:
				return "";
			}
		}

		[[nodiscard]]
		static Result<std::string, String> ReadSource(TextFileReader& reader, const FilePathView path)
		{
			if (not reader)
			{
				return Err{ U"Failed to open file `{}`"_fmt(path) };
			}

			std::string source;
			if (not reader.readAll(source))
			{
				if (reader.hasError())
				{
					return Err{ U"Failed to read file `{}`"_fmt(path) };
				}

				return Err{ U"Shader source file `{}` is empty"_fmt(path) };
			}

			return source;
		}
	}

	Result<Blob, String> Compile(const std::string_view source, const ShaderStage stage, const StringView entryPoint, const HLSL::CompileOption option, const StringView sourceName)
	{
		// ソースをコンパイルする場合にだけ DLL をロードする。
		static const CompilerLibrary library;
		static decltype(D3DCompile)* const compile = DLL::GetFunction(library.handle, "D3DCompile");

		const char* const target = ToTargetName(stage);
		const std::string name = sourceName.toUTF8();
		const std::string entry = entryPoint.toUTF8();
		LOG_DEBUG(fmt::format("HLSLCompiler::Compile(source = {}, target = {}, entryPoint = {}, flags = {:#X})", name, target, entry, FromEnum(option)));

		ComPtr<ID3DBlob> binary, error;
		const HRESULT hr = compile(source.data(), source.size(), name.c_str(), nullptr, nullptr,
			entry.c_str(), target, FromEnum(option), 0, &binary, &error);

		if (FAILED(hr))
		{
			const std::string message = (error ? static_cast<const char*>(error->GetBufferPointer())
				: fmt::format("D3DCompile failed (HRESULT = {:#X})", static_cast<uint32>(hr)));
			LOG_FAIL("HLSLCompiler::Compile(): D3DCompile():\n" + message);
			return Err{ Unicode::FromUTF8(message) };
		}

		if (error)
		{
			LOG_WARN(fmt::format("HLSLCompiler::Compile(): D3DCompile():\n{}", static_cast<const char*>(error->GetBufferPointer())));
		}

		return Blob{ binary->GetBufferPointer(), binary->GetBufferSize() };
	}

	Result<Blob, String> CompileFile(const FilePathView path, const ShaderStage stage, const StringView entryPoint, const HLSL::CompileOption option)
	{
		TextFileReader reader{ path };
		auto source = ReadSource(reader, path);
		if (not source)
		{
			return Err{ std::move(source.error()) };
		}

		return Compile(*source, stage, entryPoint, option, path);
	}

	Blob Load(std::unique_ptr<IReader> reader, const FilePathView pathHint, const ShaderStage stage, const StringView entryPoint)
	{
		if (not reader)
		{
			return{};
		}

		char fourCC[4]{};
		if (reader->isOpen() && reader->supportsLookahead()
			&& reader->lookahead(fourCC) && (std::string_view{ fourCC, sizeof(fourCC) } == "DXBC"))
		{
			return Blob{ std::move(reader) };
		}

		const StringView name = (pathHint ? pathHint : U"shader");
		TextFileReader textReader{ std::move(reader) };
		const auto source = ReadSource(textReader, name);
		if (not source)
		{
			LOG_FAIL(source.error());
			return{};
		}

		return Compile(*source, stage, entryPoint, HLSL::CompileOption::Default, name).value_or(Blob{});
	}
}

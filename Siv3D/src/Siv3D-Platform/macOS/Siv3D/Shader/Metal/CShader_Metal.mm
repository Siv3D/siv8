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

# include "CShader_Metal.hpp"
# include <Siv3D/ShaderStage.hpp>
# include <Siv3D/TextFileReader.hpp>
# include <Siv3D/Renderer/Metal/CRenderer_Metal.hpp>
# include <Siv3D/Error/InternalEngineError.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/EngineLog.hpp>

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		static bool ReadMetalSource(std::unique_ptr<IReader> reader, const FilePathView pathHint, std::string& source)
		{
			TextFileReader textReader{ std::move(reader) };
			if (not textReader)
			{
				return false;
			}

			if (textReader.readAll(source))
			{
				return true;
			}

			if (pathHint)
			{
				LOG_FAIL(fmt::format("ReadMetalSource(): failed to read `{}`", pathHint.toUTF8()));
			}
			else
			{
				LOG_FAIL("ReadMetalSource(): failed to read the shader source");
			}

			return false;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	CShader_Metal::CShader_Metal() {}

	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	CShader_Metal::~CShader_Metal()
	{
		LOG_SCOPED_DEBUG("CShader_Metal::~CShader_Metal()");

		// PS の管理を破棄
		m_pixelShaders.destroy();

		// VS の管理を破棄
		m_vertexShaders.destroy();
	}

	////////////////////////////////////////////////////////////////
	//
	//	init
	//
	////////////////////////////////////////////////////////////////

	void CShader_Metal::init()
	{
		LOG_SCOPED_DEBUG("CShader_Metal::init()");

		CRenderer_Metal* pRenderer = static_cast<CRenderer_Metal*>(SIV3D_ENGINE(Renderer));
		m_device = pRenderer->getDevice();
		
		m_defaultLibrary = NS::TransferPtr(m_device->newDefaultLibrary());

		if (not m_defaultLibrary)
		{
			throw InternalEngineError{ "Metal::newDefaultLibrary() failed" };
		}

		NS::Array* functionNames = m_defaultLibrary->functionNames();
		
		LOG_TRACE(fmt::format("{} functions in the default library", functionNames->count()));

		for (uint32 i = 0; i < functionNames->count(); ++i)
		{
			LOG_TRACE(fmt::format("- {}", static_cast<NS::String*>(functionNames->object(i))->utf8String()));
		}
		
		// null VS を管理に登録
		{
			auto nullVertexShader = std::make_unique<MetalVertexShader>(MetalVertexShader::Null{});

			if (not nullVertexShader->isInitialized()) // もし作成に失敗していたら
			{
				throw InternalEngineError{ "Failed to create a null vertex shader" };
			}

			m_vertexShaders.setNullData(std::move(nullVertexShader));
		}

		// null PS を管理に登録
		{
			auto nullPixelShader = std::make_unique<MetalPixelShader>(MetalPixelShader::Null{});

			if (not nullPixelShader->isInitialized()) // もし作成に失敗していたら
			{
				throw InternalEngineError{ "Failed to create a null pixel shader" };
			}

			m_pixelShaders.setNullData(std::move(nullPixelShader));
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	createVSFromReader
	//
	////////////////////////////////////////////////////////////////

	VertexShader::IDType CShader_Metal::createVSFromReader(std::unique_ptr<IReader> reader, const FilePathView pathHint, StringView entryPoint)
	{
		// Reader オブジェクトからシェーダを作成する
		if (reader)
		{
			std::string source;
			if (not ReadMetalSource(std::move(reader), pathHint, source))
			{
				return VertexShader::IDType::Null();
			}
			
			return createVSFromSource(source, entryPoint);
		}

		// デフォルトライブラリからシェーダを作成する
		auto vertexShader = std::make_unique<MetalVertexShader>(m_defaultLibrary.get(), Unicode::ToUTF8(entryPoint));

		if (not vertexShader->isInitialized())
		{
			return VertexShader::IDType::Null();
		}

		return m_vertexShaders.add(std::move(vertexShader));
	}

	////////////////////////////////////////////////////////////////
	//
	//	createVSFromSource
	//
	////////////////////////////////////////////////////////////////

	VertexShader::IDType CShader_Metal::createVSFromSource(const std::string& source, StringView entryPoint)
	{
		auto vertexShader = std::make_unique<MetalVertexShader>(m_device, source, Unicode::ToUTF8(entryPoint));

		if (not vertexShader->isInitialized())
		{
			return VertexShader::IDType::Null();
		}

		return m_vertexShaders.add(std::move(vertexShader));
	}

	////////////////////////////////////////////////////////////////
	//
	//	createVSFromBytecode
	//
	////////////////////////////////////////////////////////////////

	VertexShader::IDType CShader_Metal::createVSFromBytecode(const Blob&)
	{
		return(VertexShader::IDType::Null());
	}

	////////////////////////////////////////////////////////////////
	//
	//	createPSFromReader
	//
	////////////////////////////////////////////////////////////////

	PixelShader::IDType CShader_Metal::createPSFromReader(std::unique_ptr<IReader> reader, const FilePathView pathHint, StringView entryPoint)
	{
		// Reader オブジェクトからシェーダを作成する
		if (reader)
		{
			std::string source;
			if (not ReadMetalSource(std::move(reader), pathHint, source))
			{
				return PixelShader::IDType::Null();
			}
			
			return createPSFromSource(source, entryPoint);
		}

		auto pixelShader = std::make_unique<MetalPixelShader>(m_defaultLibrary.get(), Unicode::ToUTF8(entryPoint));

		if (not pixelShader->isInitialized())
		{
			return PixelShader::IDType::Null();
		}

		return m_pixelShaders.add(std::move(pixelShader));
	}

	////////////////////////////////////////////////////////////////
	//
	//	createPSFromSource
	//
	////////////////////////////////////////////////////////////////

	PixelShader::IDType CShader_Metal::createPSFromSource(const std::string& source, StringView entryPoint)
	{
		auto pixelShader = std::make_unique<MetalPixelShader>(m_device, source, Unicode::ToUTF8(entryPoint));

		if (not pixelShader->isInitialized())
		{
			return PixelShader::IDType::Null();
		}
			
		return m_pixelShaders.add(std::move(pixelShader));
	}

	////////////////////////////////////////////////////////////////
	//
	//	createPSFromBytecode
	//
	////////////////////////////////////////////////////////////////

	PixelShader::IDType CShader_Metal::createPSFromBytecode(const Blob&)
	{
		return(PixelShader::IDType::Null());
	}

	////////////////////////////////////////////////////////////////
	//
	//	releaseVS
	//
	////////////////////////////////////////////////////////////////

	void CShader_Metal::releaseVS(const VertexShader::IDType handleID)
	{
		m_vertexShaders.erase(handleID);
	}

	////////////////////////////////////////////////////////////////
	//
	//	releasePS
	//
	////////////////////////////////////////////////////////////////

	void CShader_Metal::releasePS(const PixelShader::IDType handleID)
	{
		m_pixelShaders.erase(handleID);
	}

	////////////////////////////////////////////////////////////////
	//
	//	setVS
	//
	////////////////////////////////////////////////////////////////

	void CShader_Metal::setVS(const VertexShader::IDType handleID)
	{
		//m_context->VSSetShader(m_vertexShaders[handleID]->getShader(), nullptr, 0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	setVSNull
	//
	////////////////////////////////////////////////////////////////

	void CShader_Metal::setVSNull()
	{
		//m_context->VSSetShader(m_vertexShaders[handleID]->getShader(), nullptr, 0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	setPS
	//
	////////////////////////////////////////////////////////////////

	void CShader_Metal::setPS(const PixelShader::IDType handleID)
	{
		//m_context->PSSetShader(m_pixelShaders[handleID]->getShader(), nullptr, 0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	setPSNull
	//
	////////////////////////////////////////////////////////////////

	void CShader_Metal::setPSNull()
	{
		//m_context->VSSetShader(m_vertexShaders[handleID]->getShader(), nullptr, 0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getBytecodeVS
	//
	////////////////////////////////////////////////////////////////

	const Blob& CShader_Metal::getBytecodeVS(const VertexShader::IDType handleID)
	{
		static const Blob blob;
		return blob;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getBytecodePS
	//
	////////////////////////////////////////////////////////////////

	const Blob& CShader_Metal::getBytecodePS(const PixelShader::IDType handleID)
	{
		static const Blob blob;
		return blob;
	}

	////////////////////////////////////////////////////////////////
	//
	//	setConstantBufferVS
	//
	////////////////////////////////////////////////////////////////

	void CShader_Metal::setConstantBufferVS(const uint32 slot, IConstantBuffer* cb)
	{

	}

	////////////////////////////////////////////////////////////////
	//
	//	setConstantBufferPS
	//
	////////////////////////////////////////////////////////////////

	void CShader_Metal::setConstantBufferPS(const uint32 slot, IConstantBuffer* cb)
	{

	}

	////////////////////////////////////////////////////////////////
	//
	//	getShaderVS
	//
	////////////////////////////////////////////////////////////////

	MTL::Function* CShader_Metal::getShaderVS(const VertexShader::IDType handleID)
	{
		return m_vertexShaders[handleID]->getShader();
	}

	////////////////////////////////////////////////////////////////
	//
	//	getShaderPS
	//
	////////////////////////////////////////////////////////////////

	MTL::Function* CShader_Metal::getShaderPS(const PixelShader::IDType handleID)
	{
		return m_pixelShaders[handleID]->getShader();
	}
}

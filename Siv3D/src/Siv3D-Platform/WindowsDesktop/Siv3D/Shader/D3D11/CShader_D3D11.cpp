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

# include "CShader_D3D11.hpp"
# include <Siv3D/HLSL/HLSLCompiler.hpp>
# include <Siv3D/Error/InternalEngineError.hpp>
# include <Siv3D/ConstantBuffer/D3D11/ConstantBuffer_D3D11.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/EngineLog.hpp>

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	CShader_D3D11::CShader_D3D11() {}

	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	CShader_D3D11::~CShader_D3D11()
	{
		LOG_SCOPED_DEBUG("CShader_D3D11::~CShader_D3D11()");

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

	void CShader_D3D11::init()
	{
		LOG_SCOPED_DEBUG("CShader_D3D11::init()");

		pRenderer	= static_cast<CRenderer_D3D11*>(SIV3D_ENGINE(Renderer));
		m_device	= pRenderer->getDevice().getDevice();
		m_context	= pRenderer->getDevice().getContext();

		// null VS を管理に登録
		{
			auto nullVertexShader = std::make_unique<D3D11VertexShader>(D3D11VertexShader::Null{});

			if (not nullVertexShader->isInitialized()) // もし作成に失敗していたら
			{
				throw InternalEngineError{ "Failed to create a null vertex shader" };
			}

			m_vertexShaders.setNullData(std::move(nullVertexShader));
		}

		// null PS を管理に登録
		{
			auto nullPixelShader = std::make_unique<D3D11PixelShader>(D3D11PixelShader::Null{});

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

	VertexShader::IDType CShader_D3D11::createVSFromReader(std::unique_ptr<IReader> reader, const FilePathView pathHint, const StringView entryPoint)
	{
		if (Blob bytecode = HLSLCompiler::Load(std::move(reader), pathHint, ShaderStage::Vertex, entryPoint))
		{
			return createVS(std::move(bytecode));
		}

		return VertexShader::IDType::Null();
	}

	////////////////////////////////////////////////////////////////
	//
	//	createVSFromSource
	//
	////////////////////////////////////////////////////////////////

	VertexShader::IDType CShader_D3D11::createVSFromSource(const std::string& source, const StringView entryPoint)
	{
		if (auto result = Platform::Windows::CompileHLSLFromSource(source, ShaderStage::Vertex, entryPoint))
		{
			return createVS(std::move(*result));
		}
		else
		{
			return VertexShader::IDType::Null();
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	createVSFromBytecode
	//
	////////////////////////////////////////////////////////////////

	VertexShader::IDType CShader_D3D11::createVSFromBytecode(const Blob& bytecode)
	{
		return createVS(Blob{ bytecode });
	}

	////////////////////////////////////////////////////////////////
	//
	//	createPSFromReader
	//
	////////////////////////////////////////////////////////////////

	PixelShader::IDType CShader_D3D11::createPSFromReader(std::unique_ptr<IReader> reader, const FilePathView pathHint, const StringView entryPoint)
	{
		if (Blob bytecode = HLSLCompiler::Load(std::move(reader), pathHint, ShaderStage::Pixel, entryPoint))
		{
			return createPS(std::move(bytecode));
		}

		return PixelShader::IDType::Null();
	}

	////////////////////////////////////////////////////////////////
	//
	//	createPSFromSource
	//
	////////////////////////////////////////////////////////////////

	PixelShader::IDType CShader_D3D11::createPSFromSource(const std::string& source, const StringView entryPoint)
	{
		if (auto result = Platform::Windows::CompileHLSLFromSource(source, ShaderStage::Pixel, entryPoint))
		{
			return createPS(std::move(*result));
		}
		else
		{
			return PixelShader::IDType::Null();
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	createPSFromBytecode
	//
	////////////////////////////////////////////////////////////////

	PixelShader::IDType CShader_D3D11::createPSFromBytecode(const Blob& bytecode)
	{
		return createPS(Blob{ bytecode });
	}

	////////////////////////////////////////////////////////////////
	//
	//	releaseVS
	//
	////////////////////////////////////////////////////////////////

	void CShader_D3D11::releaseVS(const VertexShader::IDType handleID)
	{
		m_vertexShaders.erase(handleID);
	}

	////////////////////////////////////////////////////////////////
	//
	//	releasePS
	//
	////////////////////////////////////////////////////////////////

	void CShader_D3D11::releasePS(const PixelShader::IDType handleID)
	{
		m_pixelShaders.erase(handleID);
	}

	////////////////////////////////////////////////////////////////
	//
	//	setVS
	//
	////////////////////////////////////////////////////////////////

	void CShader_D3D11::setVS(const VertexShader::IDType handleID)
	{
		m_context->VSSetShader(m_vertexShaders[handleID]->getShader(), nullptr, 0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	setVSNull
	//
	////////////////////////////////////////////////////////////////

	void CShader_D3D11::setVSNull()
	{
		m_context->VSSetShader(nullptr, nullptr, 0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	setPS
	//
	////////////////////////////////////////////////////////////////

	void CShader_D3D11::setPS(const PixelShader::IDType handleID)
	{
		m_context->PSSetShader(m_pixelShaders[handleID]->getShader(), nullptr, 0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	setPSNull
	//
	////////////////////////////////////////////////////////////////

	void CShader_D3D11::setPSNull()
	{
		m_context->PSSetShader(nullptr, nullptr, 0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getBytecodeVS
	//
	////////////////////////////////////////////////////////////////

	const Blob& CShader_D3D11::getBytecodeVS(const VertexShader::IDType handleID)
	{
		return m_vertexShaders[handleID]->getBytecode();
	}

	////////////////////////////////////////////////////////////////
	//
	//	getBytecodePS
	//
	////////////////////////////////////////////////////////////////

	const Blob& CShader_D3D11::getBytecodePS(const PixelShader::IDType handleID)
	{
		return m_pixelShaders[handleID]->getBytecode();
	}

	////////////////////////////////////////////////////////////////
	//
	//	setConstantBufferVS
	//
	////////////////////////////////////////////////////////////////

	void CShader_D3D11::setConstantBufferVS(const uint32 slot, IConstantBuffer* cb)
	{
		SIV3D_ASSERT(slot < D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT);

		if (auto pCB = static_cast<ConstantBuffer_D3D11*>(cb))
		{
			ID3D11Buffer* buffer = pCB->getBuffer();
			m_context->VSSetConstantBuffers(slot, 1, &buffer);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	setConstantBufferPS
	//
	////////////////////////////////////////////////////////////////

	void CShader_D3D11::setConstantBufferPS(const uint32 slot, IConstantBuffer* cb)
	{
		SIV3D_ASSERT(slot < D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT);

		if (auto pCB = static_cast<ConstantBuffer_D3D11*>(cb))
		{
			ID3D11Buffer* buffer = pCB->getBuffer();
			m_context->PSSetConstantBuffers(slot, 1, &buffer);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	(private function)
	//
	////////////////////////////////////////////////////////////////

	VertexShader::IDType CShader_D3D11::createVS(Blob&& bytecode)
	{
		auto vertexShader = std::make_unique<D3D11VertexShader>(std::move(bytecode), m_device);

		if (not vertexShader->isInitialized())
		{
			return VertexShader::IDType::Null();
		}

		return m_vertexShaders.add(std::move(vertexShader));
	}

	PixelShader::IDType CShader_D3D11::createPS(Blob&& bytecode)
	{
		auto pixelShader = std::make_unique<D3D11PixelShader>(std::move(bytecode), m_device);

		if (not pixelShader->isInitialized())
		{
			return PixelShader::IDType::Null();
		}

		return m_pixelShaders.add(std::move(pixelShader));
	}
}

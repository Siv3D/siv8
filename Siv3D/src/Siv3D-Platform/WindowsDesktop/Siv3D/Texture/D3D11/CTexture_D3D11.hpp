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
# include <Siv3D/Texture.hpp>
# include <Siv3D/Texture/ITexture.hpp>
# include <Siv3D/Renderer/D3D11/D3D11.hpp>
# include <Siv3D/AssetHandleManager/AssetHandleManager.hpp>
# include <Siv3D/ConstantBuffer.hpp>
# include <Siv3D/RenderTextureOps/TextureProcessing.hpp>
# include "D3D11Texture.hpp"

namespace s3d
{
	class CRenderer_D3D11;

	class CTexture_D3D11 final : public ISiv3DTexture
	{
	public:

		static constexpr size_t RenderTextureFormatCount = 14;

		CTexture_D3D11();

		~CTexture_D3D11() override;

		void init() override;

		[[nodiscard]]
		Texture::IDType create(std::unique_ptr<IReader> reader, FilePathView pathHint, TextureDesc desc) override;

		[[nodiscard]]
		Texture::IDType create(const Image& image, std::span<const Image> mipmaps, TextureDesc desc) override;

		[[nodiscard]]
		Texture::IDType create(const Size& size, std::span<const Byte> data, const TextureFormat& format, TextureDesc desc) override;

		[[nodiscard]]
		Texture::IDType create(const BCnData& bcnData) override;

		[[nodiscard]]
		Texture::IDType createDynamic(const Size& size, std::span<const Byte> data, const TextureFormat& format, TextureDesc desc) override;

		[[nodiscard]]
		Texture::IDType createRender(const Size& size, std::span<const Byte> data, const TextureFormat& format, TextureDesc desc, const ColorF& color) override;

		[[nodiscard]]
		Texture::IDType createMSRender(const Size& size, const TextureFormat& format, TextureDesc desc, const ColorF& color, uint32 sampleCount) override;

		[[nodiscard]]
		bool canCopyWithin(bool /*overlaps*/) const noexcept override
		{
			// CopyWithOverlap is required even for disjoint regions of one subresource.
			return (m_copyWithinContext != nullptr);
		}

		void processRenderTextures(std::span<const detail::TextureProcessingPass> passes) override;

		void resolveMSRT(Texture::IDType handleID) override;

		[[nodiscard]]
		uint32 getSampleCount(Texture::IDType handleID) override;

		void clearRT(Texture::IDType handleID, const ColorF& color) override;

		bool readRT(Texture::IDType handleID, std::span<Byte> destination, uint32 mipLevel) override;

		void release(Texture::IDType handleID) override;

		[[nodiscard]]
		Size getSize(Texture::IDType handleID) override;

		[[nodiscard]]
		uint32 getMipLevels(Texture::IDType handleID) override;

		[[nodiscard]]
		TextureDesc getDesc(Texture::IDType handleID) override;

		[[nodiscard]]
		TextureFormat getFormat(Texture::IDType handleID) override;

		[[nodiscard]]
		bool hasDepth(Texture::IDType handleID) override;

		bool fill(Texture::IDType handleID, const ColorF& color, bool wait) override;

		bool fill(Texture::IDType handleID, std::span<const Byte> src, uint32 srcBytesPerRow, bool wait) override;

		bool fillRegion(Texture::IDType handleID, const ColorF& color, const Rect& rect, bool wait) override;

		bool fillRegion(Texture::IDType handleID, std::span<const Byte> src, uint32 srcBytesPerRow, const Rect& rect, bool wait) override;

		void generateMips(Texture::IDType handleID) override;

		[[nodiscard]]
		ID3D11Texture2D* getTexture(Texture::IDType handleID);

		[[nodiscard]]
		ID3D11ShaderResourceView** getSRVPtr(Texture::IDType handleID);

		[[nodiscard]]
		ID3D11RenderTargetView* getRTV(Texture::IDType handleID);

	private:

		ConstantBuffer<detail::TextureProcessingConstants> m_processingConstants;

		ConstantBuffer<std::array<Float4, detail::MaxGaussianSamples>> m_gaussianSamples;

		CRenderer_D3D11* m_pRenderer = nullptr;

		// device のコピー
		ID3D11Device* m_device = nullptr;

		// context のコピー
		ID3D11DeviceContext* m_context = nullptr;

		ID3D11DeviceContext1* m_copyWithinContext = nullptr;

		// Texture の管理
		AssetHandleManager<Texture::IDType, D3D11Texture> m_textures{ "Texture" };

		std::array<bool, RenderTextureFormatCount> m_multiSampleSupportTable{};

		std::array<bool, RenderTextureFormatCount> m_filteringSupport{};
	};
}

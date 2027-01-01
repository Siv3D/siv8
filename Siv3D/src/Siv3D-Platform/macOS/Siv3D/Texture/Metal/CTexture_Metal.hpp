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
# include <Siv3D/AssetHandleManager/AssetHandleManager.hpp>
# include <Siv3D/ConstantBuffer.hpp>
# include <Siv3D/RenderTextureOps/TextureProcessing.hpp>
# include "MetalTexture.hpp"

namespace s3d
{
	class CRenderer_Metal;

	class CTexture_Metal final : public ISiv3DTexture
	{
	public:

		static constexpr size_t RenderTextureFormatCount = 14;

		CTexture_Metal();

		~CTexture_Metal() override;

		void init() override;

		[[nodiscard]]
		Texture::IDType create(std::unique_ptr<IReader> reader, FilePathView pathHint, TextureDesc desc) override;

		[[nodiscard]]
		Texture::IDType create(const Image& image, std::span<const Image> mipmaps, TextureDesc desc) override;

		[[nodiscard]]
		Texture::IDType create(const Size& size, const std::span<const Byte> data, const TextureFormat& format, TextureDesc desc) override;

		[[nodiscard]]
		Texture::IDType create(const BCnData& bcnData) override;

		[[nodiscard]]
		Texture::IDType createDynamic(const Size& size, std::span<const Byte> data, const TextureFormat& format, TextureDesc desc) override;

		[[nodiscard]]
		Texture::IDType createRender(const Size& size, std::span<const Byte> data, const TextureFormat& format, TextureDesc desc, const ColorF& color) override;

		[[nodiscard]]
		Texture::IDType createMSRender(const Size& size, const TextureFormat& format, TextureDesc desc, const ColorF& color, uint32 sampleCount) override;

		[[nodiscard]]
		bool canCopyWithin(const bool overlaps) const noexcept override
		{
			return (not overlaps);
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
		MTL::Texture* getTexture(Texture::IDType handleID);

		[[nodiscard]]
		MTL::Texture* getRenderTargetTexture(Texture::IDType handleID);

	private:

		ConstantBuffer<detail::TextureProcessingConstants> m_processingConstants;

		ConstantBuffer<std::array<Float4, detail::MaxGaussianSamples>> m_gaussianSamples;

		[[nodiscard]]
		MTL::CommandBuffer* renderCommands(bool flushDraws);

	
		CRenderer_Metal* m_pRenderer = nullptr;

		MTL::Device* m_device = nullptr;

		MTL::CommandQueue* m_commandQueue = nullptr;

		bool m_float32Filtering = false;

		// Texture の管理
		AssetHandleManager<Texture::IDType, MetalTexture> m_textures{ "Texture" };
	};
}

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
# include <Siv3D/Common.hpp>
# include <Siv3D/Image.hpp>
# include <Siv3D/ScopeExit.hpp>
# include "../Device/D3D11Device.hpp"

namespace s3d
{
	class D3D11ScreenCapture
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	init
		//
		////////////////////////////////////////////////////////////////

		void init(const D3D11Device& device);

		////////////////////////////////////////////////////////////////
		//
		//	capture
		//
		////////////////////////////////////////////////////////////////

		bool capture(ID3D11Texture2D* texture, const Size& size);

		bool capture(ID3D11Texture2D* texture, const Size& size, Image& destination);

		////////////////////////////////////////////////////////////////
		//
		//	getImage
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		const Image& getImage() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	ReadStagingTexture
		//
		////////////////////////////////////////////////////////////////

		template <class Context>
		[[nodiscard]]
		static bool ReadStagingTexture(Context* context, ID3D11Texture2D* texture, const Size& size, Image& destination)
		{
			{
				D3D11_MAPPED_SUBRESOURCE mapped;
				if (FAILED(context->Map(texture, 0, D3D11_MAP_READ, 0, &mapped)))
				{
					return false;
				}

				const ScopeExit unmap{ [&]() noexcept { context->Unmap(texture, 0); } };
				if (not mapped.pData)
				{
					return false;
				}

				// 読み出せるまでは、前回の画像の寸法と画素を保持する。
				if (size != destination.size())
				{
					destination.resize(size);
				}

				CopyPixels(mapped, destination);
			}

			for (auto& pixel : destination)
			{
				pixel.a = 255;
			}

			return true;
		}

	private:

		ID3D11Device* m_device = nullptr;

		ID3D11DeviceContext* m_context = nullptr;

		ComPtr<ID3D11Texture2D> m_stagingTexture;

		Size m_stagingSize{ 0, 0 };

		Image m_image;

		static void CopyPixels(const D3D11_MAPPED_SUBRESOURCE& mapped, Image& image) noexcept;
	};
}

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

# include "CImageEncoder.hpp"
# include <Siv3D/IWriter.hpp>
# include <Siv3D/EngineLog.hpp>
# include <Siv3D/ImageFormat/BMPEncoder.hpp>
# include <Siv3D/ImageFormat/PNGEncoder.hpp>
# include <Siv3D/ImageFormat/JPEGEncoder.hpp>
# include <Siv3D/ImageFormat/TGAEncoder.hpp>
# include <Siv3D/ImageFormat/PPMEncoder.hpp>
# include <Siv3D/ImageFormat/TIFFEncoder.hpp>
# include <Siv3D/ImageFormat/WebPEncoder.hpp>
# include <Siv3D/ImageFormat/GIFEncoder.hpp>
# include <Siv3D/ImageFormat/BCnEncoder.hpp>

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		static Array<std::unique_ptr<IImageEncoder>>::const_iterator FindEncoderByName(const Array<std::unique_ptr<IImageEncoder>>& encoders, const StringView encoderName) noexcept
		{
			return std::find_if(encoders.begin(), encoders.end(), [encoderName](const std::unique_ptr<IImageEncoder>& encoder)
				{
					return (encoder->name() == encoderName);
				});
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	CImageEncoder::~CImageEncoder()
	{
		LOG_SCOPED_DEBUG("CImageEncoder::~CImageEncoder()");
	}

	////////////////////////////////////////////////////////////////
	//
	//	init
	//
	////////////////////////////////////////////////////////////////

	void CImageEncoder::init()
	{
		LOG_SCOPED_DEBUG("CImageEncoder::init()");

		m_encoders.push_back(std::make_unique<BMPEncoder>());
		m_encoders.push_back(std::make_unique<PNGEncoder>());
		m_encoders.push_back(std::make_unique<JPEGEncoder>());
		m_encoders.push_back(std::make_unique<TGAEncoder>());
		m_encoders.push_back(std::make_unique<PPMEncoder>());
		m_encoders.push_back(std::make_unique<TIFFEncoder>());
		m_encoders.push_back(std::make_unique<WebPEncoder>());
		m_encoders.push_back(std::make_unique<GIFEncoder>());
		m_encoders.push_back(std::make_unique<BCnEncoder>());
	}

	////////////////////////////////////////////////////////////////
	//
	//	add
	//
	////////////////////////////////////////////////////////////////

	bool CImageEncoder::add(std::unique_ptr<IImageEncoder> encoder)
	{
		const StringView name = encoder->name();

		// 同名のエンコーダがすでに登録されているか
		const bool exists = (FindEncoderByName(m_encoders, name) != m_encoders.end());

		if (exists) // すでに登録されている場合は失敗
		{
			LOG_FAIL(fmt::format("❌ ImageEncoder: {} is already registered", name.toUTF8()));

			return false;
		}
		else // 未登録の場合は登録
		{
			m_encoders.push_back(std::move(encoder));

			LOG_INFO(fmt::format("🆕 ImageEncoder: {} has been registered", name.toUTF8()));

			return true;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	remove
	//
	////////////////////////////////////////////////////////////////

	void CImageEncoder::remove(const StringView encoderName)
	{
		const auto it = FindEncoderByName(m_encoders, encoderName);

		if (it != m_encoders.end())
		{
			m_encoders.erase(it);

			LOG_INFO(fmt::format("🗑️ ImageEncoder: {} has been removed", encoderName.toUTF8()));
		}
		else
		{
			LOG_DEBUG(fmt::format("ImageEncoder: {} not found", encoderName.toUTF8()));
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	enumEncoder
	//
	////////////////////////////////////////////////////////////////

	const Array<std::unique_ptr<IImageEncoder>>& CImageEncoder::enumEncoder() const noexcept
	{
		return m_encoders;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getEncoderNameFromExtension
	//
	////////////////////////////////////////////////////////////////

	String CImageEncoder::getEncoderNameFromExtension(const StringView extension) const
	{
		if (not extension)
		{
			return{};
		}

		for (const auto& encoder : m_encoders)
		{
			if (std::ranges::contains(encoder->possibleExtensions(), extension))
			{
				return String{ encoder->name() };
			}
		}

		return{};
	}

	////////////////////////////////////////////////////////////////
	//
	//	save
	//
	////////////////////////////////////////////////////////////////

	bool CImageEncoder::save(const ImageView image, const StringView encoderName, const FilePathView path, const IsAlphaPremultiplied premultiplied) const
	{
		LOG_SCOPED_DEBUG(fmt::format("CImageEncoder::save({}, {})", encoderName.toUTF8(), path.toUTF8()));

		const auto it = FindEncoderByName(m_encoders, encoderName);

		if (it == m_encoders.end())
		{
			return false;
		}

		return (*it)->save(image, path, premultiplied);
	}

	////////////////////////////////////////////////////////////////
	//
	//	encode
	//
	////////////////////////////////////////////////////////////////

	bool CImageEncoder::encode(const ImageView image, const StringView encoderName, IWriter& writer, const IsAlphaPremultiplied premultiplied) const
	{
		LOG_SCOPED_DEBUG(fmt::format("CImageEncoder::encode({})", encoderName.toUTF8()));

		const auto it = FindEncoderByName(m_encoders, encoderName);

		if (it == m_encoders.end())
		{
			return false;
		}

		return (*it)->encode(image, writer, premultiplied);
	}

	Blob CImageEncoder::encode(const ImageView image, const StringView encoderName, const IsAlphaPremultiplied premultiplied) const
	{
		LOG_SCOPED_DEBUG(fmt::format("CImageEncoder::encode({})", encoderName.toUTF8()));

		const auto it = FindEncoderByName(m_encoders, encoderName);

		if (it == m_encoders.end())
		{
			return{};
		}

		return (*it)->encode(image, premultiplied);
	}
}


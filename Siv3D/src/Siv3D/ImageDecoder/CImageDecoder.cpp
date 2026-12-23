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

# include "CImageDecoder.hpp"
# include <Siv3D/IReader.hpp>
# include <Siv3D/FileSystem.hpp>
# include <Siv3D/EngineLog.hpp>
# include <Siv3D/ImageFormat/BMPDecoder.hpp>
# include <Siv3D/ImageFormat/GIFDecoder.hpp>
# include <Siv3D/ImageFormat/PNGDecoder.hpp>
# include <Siv3D/ImageFormat/JPEGDecoder.hpp>
# include <Siv3D/ImageFormat/BCnDecoder.hpp>
# include <Siv3D/ImageFormat/SVGDecoder.hpp>
# include <Siv3D/ImageFormat/TGADecoder.hpp>
# include <Siv3D/ImageFormat/PPMDecoder.hpp>
# include <Siv3D/ImageFormat/TIFFDecoder.hpp>
# include <Siv3D/ImageFormat/WebPDecoder.hpp>
# include <Siv3D/ImageFormat/PPM/PPMHeader.hpp>

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		static Array<std::unique_ptr<IImageDecoder>>::const_iterator FindDecoderByName(const Array<std::unique_ptr<IImageDecoder>>& decoders, const StringView decoderName) noexcept
		{
			return std::find_if(decoders.begin(), decoders.end(), [decoderName](const std::unique_ptr<IImageDecoder>& decoder)
				{
					return (decoder->name() == decoderName);
				});
		}

		[[nodiscard]]
		static Array<std::unique_ptr<IImageDecoder>>::const_iterator FindDecoderWithReader(const Array<std::unique_ptr<IImageDecoder>>& decoders, const IReader& reader, const FilePathView pathHint)
		{
			if (not reader)
			{
				return decoders.end();
			}

			uint8 header[IImageDecoder::RequiredHeaderBytes]{};

			if (not reader.lookaheadFully(header, sizeof(header)))
			{
				// 1×1 の P6 はヘッダと画素を合わせても 14 バイト。ほかのデコーダには短い入力を渡さない。
				const int64 remaining = (reader.size() - reader.getPos());

				if ((0 < remaining) && (remaining < static_cast<int64>(sizeof(header)))
					&& reader.lookaheadFully(header, remaining)
					&& detail::IsPPMHeader({ header, static_cast<size_t>(remaining) }))
				{
					return FindDecoderByName(decoders, U"PPM"_sv);
				}

				return decoders.end();
			}

			for (auto it = decoders.begin(); it != decoders.end(); ++it)
			{
				if ((*it)->isHeader(header))
				{
					return it;
				}
			}

			if (pathHint)
			{
				const String extension = FileSystem::Extension(pathHint);

				for (auto it = decoders.begin(); it != decoders.end(); ++it)
				{
					if (std::ranges::contains((*it)->possibleExtensions(), extension))
					{
						return it;
					}
				}
			}

			return decoders.end();
		}

		[[nodiscard]]
		static Array<std::unique_ptr<IImageDecoder>>::const_iterator FindDecoder(const Array<std::unique_ptr<IImageDecoder>>& decoders, const StringView decoderName, const IReader& reader, const FilePathView pathHint)
		{
			if (decoderName)
			{
				if (const auto it = FindDecoderByName(decoders, decoderName); it != decoders.end())
				{
					return it;
				}
			}

			return FindDecoderWithReader(decoders, reader, pathHint);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	CImageDecoder::~CImageDecoder()
	{
		LOG_SCOPED_DEBUG("CImageDecoder::~CImageDecoder()");
	}

	////////////////////////////////////////////////////////////////
	//
	//	init
	//
	////////////////////////////////////////////////////////////////

	void CImageDecoder::init()
	{
		LOG_SCOPED_DEBUG("CImageDecoder::init()");

		m_decoders.push_back(std::make_unique<BMPDecoder>());
		m_decoders.push_back(std::make_unique<GIFDecoder>());
		m_decoders.push_back(std::make_unique<PNGDecoder>());
		m_decoders.push_back(std::make_unique<JPEGDecoder>());
		m_decoders.push_back(std::make_unique<BCnDecoder>());
		m_decoders.push_back(std::make_unique<SVGDecoder>());
		m_decoders.push_back(std::make_unique<TGADecoder>());
		m_decoders.push_back(std::make_unique<PPMDecoder>());
		m_decoders.push_back(std::make_unique<TIFFDecoder>());
		m_decoders.push_back(std::make_unique<WebPDecoder>());
	}

	////////////////////////////////////////////////////////////////
	//
	//	add
	//
	////////////////////////////////////////////////////////////////

	bool CImageDecoder::add(std::unique_ptr<IImageDecoder> decoder)
	{
		const StringView name = decoder->name();

		// 同名のデコーダがすでに登録されているか
		const bool exists = (FindDecoderByName(m_decoders, name) != m_decoders.end());

		if (exists) // すでに登録されている場合は失敗
		{
			LOG_FAIL(fmt::format("❌ ImageDecoder: {} is already registered", name.toUTF8()));
			
			return false;
		}
		else // 未登録の場合は登録
		{
			m_decoders.push_back(std::move(decoder));

			LOG_INFO(fmt::format("🆕 ImageDecoder: {} has been registered", name.toUTF8()));

			return true;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	remove
	//
	////////////////////////////////////////////////////////////////

	void CImageDecoder::remove(const StringView decoderName)
	{
		const auto it = FindDecoderByName(m_decoders, decoderName);

		if (it != m_decoders.end())
		{
			m_decoders.erase(it);

			LOG_INFO(fmt::format("🗑️ ImageDecoder: {} has been removed", decoderName.toUTF8()));
		}
		else
		{
			LOG_DEBUG(fmt::format("ImageDecoder: {} not found", decoderName.toUTF8()));
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	enumDecoder
	//
	////////////////////////////////////////////////////////////////

	const Array<std::unique_ptr<IImageDecoder>>& CImageDecoder::enumDecoder() const noexcept
	{
		return m_decoders;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getImageInfo
	//
	////////////////////////////////////////////////////////////////

	Optional<ImageInfo> CImageDecoder::getImageInfo(const IReader& reader, const FilePathView pathHint, const StringView decoderName)
	{
		LOG_SCOPED_DEBUG("CImageDecoder::getImageInfo()");

		const auto it = FindDecoder(m_decoders, decoderName, reader, pathHint);

		if (it == m_decoders.end())
		{
			return{};
		}

		LOG_TRACE(fmt::format("Image decoder name: {}", (*it)->name().toUTF8()));

		return (*it)->getImageInfo(reader, pathHint);
	}

	////////////////////////////////////////////////////////////////
	//
	//	decode
	//
	////////////////////////////////////////////////////////////////

	Image CImageDecoder::decode(std::unique_ptr<IReader> reader, const FilePathView pathHint, const PremultiplyAlpha premultiplyAlpha, const StringView decoderName)
	{
		LOG_SCOPED_DEBUG("CImageDecoder::decode()");

		if (not reader)
		{
			return{};
		}

		const auto it = FindDecoder(m_decoders, decoderName, *reader, pathHint);

		if (it == m_decoders.end())
		{
			return{};
		}

		LOG_TRACE(fmt::format("Image decoder name: {}", (*it)->name().toUTF8()));

		return (*it)->decode(std::move(reader), pathHint, premultiplyAlpha);
	}

	////////////////////////////////////////////////////////////////
	//
	//	decodeGray16
	//
	////////////////////////////////////////////////////////////////

	Grid<uint16> CImageDecoder::decodeGray16(std::unique_ptr<IReader> reader, const FilePathView pathHint, const StringView decoderName)
	{
		LOG_SCOPED_DEBUG("CImageDecoder::decodeGray16()");

		if (not reader)
		{
			return{};
		}

		const auto it = FindDecoder(m_decoders, decoderName, *reader, pathHint);

		if (it == m_decoders.end())
		{
			return{};
		}

		LOG_TRACE(fmt::format("Image decoder name: {}", (*it)->name().toUTF8()));

		return (*it)->decodeGray16(std::move(reader), pathHint);
	}
}

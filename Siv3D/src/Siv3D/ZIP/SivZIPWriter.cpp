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

# include <Siv3D/ZIPWriter.hpp>
# include <Siv3D/Utility.hpp>
# include <set>
# include "ZIPCommon.hpp"
# include "../../ThirdParty/minizip-ng/mz_strm_mem.h"

namespace s3d
{
	class ZIPWriter::Detail
	{
	public:

		detail::AtomicFileWriter file;
		MemoryWriter* memory = nullptr;
		detail::ZIPStream stream;
		std::string password;
		std::set<std::u32string, std::less<>> names;
		void* directory = nullptr;

		~Detail()
		{
			if (memory)
			{
				memory->clear();
			}
		}

		ZIPError start(const ZIPWriterOptions& options)
		{
			if (options.password && (not detail::GetZIPPassword(*options.password, true, password)))
			{
				return { ZIPErrorCode::InvalidPassword };
			}
			stream.output = (memory ? static_cast<IWriter*>(memory) : &file);
			if ((not stream.open()) || (mz_zip_get_cd_mem_stream(stream.zip, &directory) != MZ_OK))
			{
				return { ZIPErrorCode::IOError };
			}
			// Seek back to fill in sizes, including Store entries read by streaming tools.
			mz_zip_set_data_descriptor(stream.zip, 0);
			mz_stream_mem_set_grow_size(directory, 256 * 1024);
			return {};
		}

		bool insertName(const std::u32string_view name, const bool isDirectory)
		{
			for (auto slash = name.find(U'/'); slash != name.npos; slash = name.find(U'/', slash + 1))
			{
				if (names.contains(name.substr(0, slash)))
				{
					return false;
				}
			}
			std::u32string key{ name };
			if (not isDirectory)
			{
				key.push_back(U'/');
				const auto child = names.lower_bound(key);
				if ((child != names.end()) && child->starts_with(key))
				{
					return false;
				}
				key.pop_back();
			}
			return names.emplace(std::move(key)).second;
		}

		ZIPError add(const StringView name, const ZIPCompression compression, const bool isDirectory,
			const std::span<const Byte> bytes, BinaryFileReader* source)
		{
			const size_t index = names.size();
			if ((name.size() > UINT16_MAX) || (not Unicode::ValidateUTF32(name)) || (not detail::IsValidZIPPath(name, isDirectory)))
			{
				return { ZIPErrorCode::InvalidName, index };
			}
			if ((compression != ZIPCompression::Store) && (compression != ZIPCompression::Deflate))
			{
				return { ZIPErrorCode::Unsupported, index };
			}
			const auto utf8 = Unicode::ToUTF8(name);
			// The library keeps its central directory in a signed 32-bit memory stream.
			if ((utf8.size() > UINT16_MAX) || (mz_stream_tell(directory) > (INT32_MAX - 1024 * 1024))
				|| (bytes.size() > INT64_MAX))
			{
				return { ZIPErrorCode::LimitExceeded, index };
			}
			if (not insertName(name, isDirectory))
			{
				return { ZIPErrorCode::DuplicateEntry, index };
			}

			const int64 size = (source ? source->size() : static_cast<int64>(bytes.size()));
			const bool encrypt = ((not isDirectory) && (not password.empty()));
			mz_zip_file info{};
			info.filename = utf8.c_str();
			info.filename_size = static_cast<uint16>(utf8.size());
			info.flag = MZ_ZIP_FLAG_UTF8;
			info.version_madeby = ((MZ_HOST_SYSTEM_UNIX << 8) | 63);
			info.external_fa = (isDirectory ? ((0040755u << 16) | 0x10u) : (0100644u << 16));
			info.modified_date = std::time(nullptr);
			info.uncompressed_size = size;
			info.compression_method = ((compression == ZIPCompression::Store) ? MZ_COMPRESS_METHOD_STORE : MZ_COMPRESS_METHOD_DEFLATE);
			if (encrypt)
			{
				info.aes_version = MZ_AES_VERSION;
				info.aes_strength = MZ_AES_STRENGTH_256;
			}
			if ((size == 0) && (stream.output->getPos() < UINT32_MAX))
			{
				info.zip64 = MZ_ZIP64_DISABLE;
			}
			if ((size < 0) || (mz_zip_entry_write_open(stream.zip, &info, 6, 0, (encrypt ? password.c_str() : nullptr)) != MZ_OK))
			{
				return { ZIPErrorCode::IOError, index };
			}

			std::array<Byte, detail::ZIPChunkSize> buffer;
			int64 pos = 0;
			while (pos < size)
			{
				const int32 count = static_cast<int32>(Min<int64>(detail::ZIPChunkSize, (size - pos)));
				if (source && (not source->readExact(buffer.data(), count)))
				{
					break;
				}
				const Byte* data = (source ? buffer.data() : (bytes.data() + pos));
				if (mz_zip_entry_write(stream.zip, data, count) != count)
				{
					break;
				}
				pos += count;
			}
			if ((mz_zip_entry_close(stream.zip) != MZ_OK) || stream.failed || (pos != size))
			{
				return { ZIPErrorCode::IOError, index };
			}
			return {};
		}

		ZIPError finish()
		{
			if (not stream.close())
			{
				return { ZIPErrorCode::IOError };
			}
			if ((not memory) && (not file.commit()))
			{
				return { detail::ZIPOutputError(file) };
			}
			memory = nullptr;
			return {};
		}
	};

	ZIPWriter::ZIPWriter() noexcept = default;
	ZIPWriter::ZIPWriter(ZIPWriter&&) noexcept = default;
	ZIPWriter& ZIPWriter::operator =(ZIPWriter&&) noexcept = default;
	ZIPWriter::~ZIPWriter() = default;

	ZIPWriter::ZIPWriter(const FilePathView path, const ZIPWriterOptions& options)
	{
		(void)open(path, options);
	}

	ZIPWriter::ZIPWriter(MemoryWriter& writer, const ZIPWriterOptions& options)
	{
		(void)open(writer, options);
	}

	Result<void, ZIPError> ZIPWriter::open(const FilePathView path, const ZIPWriterOptions& options)
	{
		cancel();
		pImpl = std::make_unique<Detail>();
		if (not pImpl->file.open(path, options.overwrite))
		{
			return finishOperation({ detail::ZIPOutputError(pImpl->file) });
		}
		return finishOperation(pImpl->start(options));
	}

	Result<void, ZIPError> ZIPWriter::open(MemoryWriter& writer, const ZIPWriterOptions& options)
	{
		cancel();
		if ((writer.size() != 0) || (writer.getPos() != 0))
		{
			return finishOperation({ ZIPErrorCode::DestinationExists });
		}
		pImpl = std::make_unique<Detail>();
		pImpl->memory = &writer;
		return finishOperation(pImpl->start(options));
	}

	bool ZIPWriter::isOpen() const noexcept
	{
		return !!pImpl;
	}

	ZIPWriter::operator bool() const noexcept
	{
		return isOpen();
	}

	ZIPError ZIPWriter::error() const noexcept
	{
		return m_error;
	}

	Result<void, ZIPError> ZIPWriter::finishOperation(const ZIPError error)
	{
		m_error = error;
		if (error.code != ZIPErrorCode::OK)
		{
			pImpl.reset();
			return Err{ error };
		}
		return {};
	}

	Result<void, ZIPError> ZIPWriter::add(const StringView name, const std::span<const Byte> bytes, const ZIPCompression compression)
	{
		if (not pImpl)
		{
			return finishOperation({ ZIPErrorCode::NotOpen });
		}
		return finishOperation(pImpl->add(name, compression, false, bytes, nullptr));
	}

	Result<void, ZIPError> ZIPWriter::addFile(const StringView name, const FilePathView sourcePath, const ZIPCompression compression)
	{
		if (not pImpl)
		{
			return finishOperation({ ZIPErrorCode::NotOpen });
		}
		BinaryFileReader source{ sourcePath };
		if (not source)
		{
			return finishOperation({ ZIPErrorCode::IOError, pImpl->names.size() });
		}
		return finishOperation(pImpl->add(name, compression, false, {}, &source));
	}

	Result<void, ZIPError> ZIPWriter::addDirectory(const StringView name)
	{
		if (not pImpl)
		{
			return finishOperation({ ZIPErrorCode::NotOpen });
		}
		String path{ name };
		if (not path.ends_with(U'/'))
		{
			path.push_back(U'/');
		}
		return finishOperation(pImpl->add(path, ZIPCompression::Store, true, {}, nullptr));
	}

	Result<void, ZIPError> ZIPWriter::close()
	{
		if (not pImpl)
		{
			return finishOperation({ ZIPErrorCode::NotOpen });
		}
		const ZIPError result = pImpl->finish();
		pImpl.reset();
		return finishOperation(result);
	}

	void ZIPWriter::cancel() noexcept
	{
		pImpl.reset();
		m_error = {};
	}
}

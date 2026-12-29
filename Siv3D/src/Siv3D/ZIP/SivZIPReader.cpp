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

# include <Siv3D/ZIPReader.hpp>
# include <Siv3D/ScopeExit.hpp>
# include <Siv3D/Utility.hpp>
# include <unordered_map>
# include "ZIPCommon.hpp"
# include "ZIPOutput.hpp"
# include "../../ThirdParty/minizip-ng/mz_crypt.h"
# if SIV3D_PLATFORM(WINDOWS)
# include <Siv3D/Windows/Windows.hpp>
# elif SIV3D_PLATFORM(MACOS)
# include <CoreFoundation/CoreFoundation.h>
# endif

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		static String DecodeCP932(const std::string_view bytes)
		{
		# if SIV3D_PLATFORM(WINDOWS)
			std::wstring decoded(bytes.size(), L'\0');
			const int32 length = ::MultiByteToWideChar(932, MB_ERR_INVALID_CHARS, bytes.data(),
				static_cast<int32>(bytes.size()), decoded.data(), static_cast<int32>(decoded.size()));
			decoded.resize(length);
			return Unicode::FromWstring(decoded);
		# elif SIV3D_PLATFORM(MACOS)
			const CFStringRef value = CFStringCreateWithBytes(nullptr, reinterpret_cast<const UInt8*>(bytes.data()),
				static_cast<CFIndex>(bytes.size()), kCFStringEncodingDOSJapanese, false);
			if (not value)
			{
				return {};
			}
			const ScopeExit release{ [value] { CFRelease(value); } };
			const CFIndex length = CFStringGetLength(value);
			std::u16string decoded(static_cast<size_t>(length), u'\0');
			CFStringGetCharacters(value, CFRangeMake(0, length), reinterpret_cast<UniChar*>(decoded.data()));
			return Unicode::FromUTF16(decoded);
		# else
			return {};
		# endif
		}

		[[nodiscard]]
		static String DecodeName(const mz_zip_file& info, const bool useCP932)
		{
			const std::string_view original{ info.filename, info.filename_size };
			if (original.contains('\0'))
			{
				return {};
			}
			auto name = original;
			if (not (info.flag & MZ_ZIP_FLAG_UTF8))
			{
				// Info-ZIP Unicode Path applies only to the original name identified by its CRC.
				std::span<const uint8> extra{ info.extrafield, info.extrafield_size };
				while (extra.size() >= 4)
				{
					const uint32 id = (extra[0] | (extra[1] << 8));
					const size_t size = (extra[2] | (extra[3] << 8));
					extra = extra.subspan(4);
					if (extra.size() < size)
					{
						return {};
					}
					if ((id == 0x7075) && (5 <= size) && (extra[0] == 1))
					{
						const uint32 crc = (extra[1] | (extra[2] << 8) | (extra[3] << 16) | (uint32{ extra[4] } << 24));
						if (crc == mz_crypt_crc32_update(0, reinterpret_cast<const uint8*>(original.data()), info.filename_size))
						{
							name = { reinterpret_cast<const char*>(extra.data() + 5), (size - 5) };
							break;
						}
					}
					extra = extra.subspan(size);
				}
				if (useCP932 && (name.data() == original.data()))
				{
					return DecodeCP932(original);
				}
			}
			if (name.contains('\0') || (not Unicode::ValidateUTF8(name)))
			{
				return {};
			}
			return Unicode::FromUTF8(name);
		}

		[[nodiscard]]
		static ZIPEncryption Encryption(const mz_zip_file& info)
		{
			if ((info.flag & (0x40 | MZ_ZIP_FLAG_MASK_LOCAL_INFO)) || (info.aes_version && !(info.flag & MZ_ZIP_FLAG_ENCRYPTED)))
			{
				return ZIPEncryption::Unsupported;
			}
			if (not (info.flag & MZ_ZIP_FLAG_ENCRYPTED))
			{
				return ZIPEncryption::Unencrypted;
			}
			if (not info.aes_version)
			{
				return ZIPEncryption::ZipCrypto;
			}
			switch (info.aes_strength)
			{
			case MZ_AES_STRENGTH_128: return ZIPEncryption::AES128;
			case MZ_AES_STRENGTH_192: return ZIPEncryption::AES192;
			case MZ_AES_STRENGTH_256: return ZIPEncryption::AES256;
			default: return ZIPEncryption::Unsupported;
			}
		}

		[[nodiscard]]
		static ZIPEntryType EntryType(const mz_zip_file& info, const StringView name)
		{
			// Reject Unix special files, DOS volume labels and Windows reparse points.
			const uint32 mode = ((info.external_fa >> 16) & 0170000);
			if ((mode && (mode != 0100000) && (mode != 0040000))
				|| (info.external_fa & (0x08 | 0x400)) || *info.linkname)
			{
				return ZIPEntryType::Other;
			}
			if ((mode == 0040000) || (info.external_fa & 0x10) || name.ends_with(U'/'))
			{
				return ZIPEntryType::Directory;
			}
			return ZIPEntryType::File;
		}
	}

	class ZIPReader::Detail
	{
	public:

		std::unique_ptr<IReader> input;
		detail::ZIPStream stream;
		Array<ZIPEntry> entries;
		Array<int64> positions;

		// entries is reserved once and never resized after indexing.
		std::unordered_map<StringView, size_t> names;

		[[nodiscard]]
		ZIPError start(std::unique_ptr<IReader> reader, const ZIPReaderOptions& options)
		{
			input = std::move(reader);
			if ((not input) || (not input->isOpen()))
			{
				return { ZIPErrorCode::IOError };
			}
			stream.input = input.get();
			if (not stream.open())
			{
				return { stream.failed ? ZIPErrorCode::IOError : ZIPErrorCode::CorruptData };
			}
			void* const zip = stream.zip;
			uint64 count = 0;
			uint32 disk = 0;
			mz_zip_get_number_entry(zip, &count);
			mz_zip_get_disk_number_with_cd(zip, &disk);
			if (disk)
			{
				return { ZIPErrorCode::Unsupported };
			}
			const uint64 size = static_cast<uint64>(mz_zip_get_cd_size(zip));
			if ((count > options.maxEntries) || (size > options.maxCentralDirectoryBytes))
			{
				return { ZIPErrorCode::LimitExceeded };
			}
			constexpr uint64 FixedHeader = 46;
			if (count > (size / FixedHeader))
			{
				return { ZIPErrorCode::CorruptData };
			}
			entries.reserve(count);
			positions.reserve(count);
			names.reserve(count);
			uint64 remaining = size;
			for (size_t i = 0; i < count; ++i)
			{
				mz_zip_file* info = nullptr;
				const int32 status = (i ? mz_zip_goto_next_entry(zip) : mz_zip_goto_first_entry(zip));
				if ((status != MZ_OK) || (mz_zip_entry_get_info(zip, &info) != MZ_OK) || stream.failed)
				{
					return { stream.failed ? ZIPErrorCode::IOError : ZIPErrorCode::CorruptData, i };
				}
				if (info->disk_number)
				{
					return { ZIPErrorCode::Unsupported, i };
				}
				const uint64 record = (FixedHeader + info->filename_size + info->extrafield_size + info->comment_size);
				if ((record > remaining) || (info->compressed_size > stream.length) || (info->disk_offset >= stream.length))
				{
					return { ZIPErrorCode::CorruptData, i };
				}
				remaining -= record;
				ZIPEntry entry;
				entry.name = DecodeName(*info, options.useCP932);
				if (entry.name.isEmpty())
				{
					return { ZIPErrorCode::InvalidName, i };
				}
				entry.type = EntryType(*info, entry.name);
				entry.encryption = Encryption(*info);
				entry.compressedSize = static_cast<uint64>(info->compressed_size);
				entry.uncompressedSize = static_cast<uint64>(info->uncompressed_size);
				switch (info->compression_method)
				{
				case MZ_COMPRESS_METHOD_DEFLATE: entry.compression = ZIPCompression::Deflate; break;
				case MZ_COMPRESS_METHOD_STORE: entry.compression = ZIPCompression::Store; break;
				default: entry.compression = ZIPCompression::Unsupported; break;
				}
				entries.push_back(std::move(entry));
				positions.push_back(mz_zip_get_entry(zip));
				const auto [it, inserted] = names.try_emplace(entries.back().name, i);
				if (not inserted)
				{
					it->second = SIZE_MAX;
				}
			}
			if (remaining)
			{
				// After the last file header, APPNOTE 4.3.13 permits one digital signature.
				// Check its framing only. Extraction seeks back to the indexed headers.
				constexpr uint64 SignatureHeader = 6;
				auto* const source = static_cast<mz_stream*>(&stream);
				uint32 magic = 0;
				uint16 length = 0;
				if ((count == 0) || (remaining < SignatureHeader)
					|| (mz_stream_read_uint32(source, &magic) != MZ_OK) || (magic != 0x05054B50)
					|| (mz_stream_read_uint16(source, &length) != MZ_OK) || (remaining != (SignatureHeader + length)))
				{
					return { stream.failed ? ZIPErrorCode::IOError : ZIPErrorCode::CorruptData };
				}
			}
			return {};
		}

		[[nodiscard]]
		Result<size_t, ZIPError> find(const StringView name) const
		{
			const auto it = names.find(name);
			if (it == names.end())
			{
				return Err{ ZIPError{ ZIPErrorCode::EntryNotFound } };
			}
			if (it->second == SIZE_MAX)
			{
				return Err{ ZIPError{ ZIPErrorCode::DuplicateEntry } };
			}
			return it->second;
		}

		[[nodiscard]]
		ZIPErrorCode read(const size_t index, const Optional<String>& password, Blob* dst, IWriter* output)
		{
			const auto& entry = entries[index];
			if ((entry.type == ZIPEntryType::Other) || (entry.encryption == ZIPEncryption::Unsupported)
				|| (entry.compression == ZIPCompression::Unsupported))
			{
				return ZIPErrorCode::Unsupported;
			}
			const bool encrypted = (entry.encryption != ZIPEncryption::Unencrypted);
			std::string utf8;
			if (encrypted)
			{
				if (not password)
				{
					return ZIPErrorCode::PasswordRequired;
				}
				if (not detail::GetZIPPassword(*password, (entry.encryption != ZIPEncryption::ZipCrypto), utf8))
				{
					return ZIPErrorCode::InvalidPassword;
				}
			}

			void* const zip = stream.zip;
			stream.failed = false;
			mz_zip_file* info = nullptr;
			if ((mz_zip_goto_entry(zip, positions[index]) != MZ_OK) || (mz_zip_entry_get_info(zip, &info) != MZ_OK))
			{
				return (stream.failed ? ZIPErrorCode::IOError : ZIPErrorCode::CorruptData);
			}
			const auto invalid = (encrypted ? ZIPErrorCode::InvalidPasswordOrCorruptData : ZIPErrorCode::CorruptData);
			// AES stores an 8/12/16-byte salt, a 2-byte verifier and a 10-byte authentication code.
			const uint64 overhead = (info->aes_version ? (16u + 4u * info->aes_strength) : (encrypted ? MZ_PKCRYPT_HEADER_SIZE : 0));
			if ((entry.compressedSize < overhead) || ((entry.compression == ZIPCompression::Deflate) && (entry.compressedSize == overhead))
				|| (Encryption(*info) != entry.encryption) || (static_cast<uint64>(info->compressed_size) != entry.compressedSize)
				|| (static_cast<uint64>(info->uncompressed_size) != entry.uncompressedSize))
			{
				return invalid;
			}
			if (mz_zip_entry_read_open(zip, 0, (encrypted ? utf8.c_str() : nullptr)) != MZ_OK)
			{
				return (stream.failed ? ZIPErrorCode::IOError : invalid);
			}
			ScopeExit cleanup{ [zip] { mz_zip_entry_close(zip); } };
			mz_zip_file* local = nullptr;
			if ((mz_zip_entry_get_local_info(zip, &local) != MZ_OK) || (local->compression_method != info->compression_method)
				|| (Encryption(*local) != entry.encryption) || (local->aes_version != info->aes_version))
			{
				return invalid;
			}
			// minizip otherwise allows a plain Deflate stream to read beyond this entry.
			if ((not encrypted) && (entry.compression == ZIPCompression::Deflate))
			{
				void* codec = nullptr;
				if ((mz_zip_entry_get_compress_stream(zip, &codec) != MZ_OK)
					|| (mz_stream_set_prop_int64(codec, MZ_STREAM_PROP_TOTAL_IN_MAX, info->compressed_size) != MZ_OK))
				{
					return invalid;
				}
			}
			if (dst)
			{
				dst->resize(entry.uncompressedSize);
			}

			std::array<Byte, detail::ZIPChunkSize> buffer;
			uint64 pos = 0;
			for (;;)
			{
				const uint64 left = (entry.uncompressedSize - pos);
				// Even a zero-byte file must reach end of stream and pass authentication.
				const int32 count = static_cast<int32>(left ? Min<uint64>(left, buffer.size()) : 1);
				Byte* data = ((dst && left) ? (dst->data() + pos) : buffer.data());
				const int32 n = mz_zip_entry_read(zip, data, count);
				if ((n < 0) || (static_cast<uint64>(n) > left) || stream.failed)
				{
					return (stream.failed ? ZIPErrorCode::IOError : invalid);
				}
				if (n == 0)
				{
					break;
				}
				if (output && (output->write(data, n) != n))
				{
					return ZIPErrorCode::IOError;
				}
				pos += n;
			}
			cleanup.release();
			if ((mz_zip_entry_close(zip) != MZ_OK) || (pos != entry.uncompressedSize) || stream.failed)
			{
				return (stream.failed ? ZIPErrorCode::IOError : invalid);
			}
			return ZIPErrorCode::OK;
		}

		[[nodiscard]]
		Result<void, ZIPError> extractDirectory(const Optional<std::span<const size_t>> selection,
			const FilePathView directory, const ZIPDiskOptions& options)
		{
			const size_t count = (selection ? selection->size() : entries.size());
			uint64 remaining = options.maxOutputBytes;
			for (size_t i = 0; i < count; ++i)
			{
				const size_t index = (selection ? (*selection)[i] : i);
				if (index >= entries.size())
				{
					return Err{ ZIPError{ ZIPErrorCode::EntryNotFound, index } };
				}
				const auto& entry = entries[index];
				const bool isDirectory = (entry.type == ZIPEntryType::Directory);
				if ((entry.type == ZIPEntryType::Other) || (isDirectory && entry.uncompressedSize))
				{
					return Err{ ZIPError{ ZIPErrorCode::Unsupported, index } };
				}
				if (not detail::IsValidZIPPath(StringView{ entry.name }, isDirectory))
				{
					return Err{ ZIPError{ ZIPErrorCode::InvalidName, index } };
				}
				if (remaining < entry.uncompressedSize)
				{
					return Err{ ZIPError{ ZIPErrorCode::LimitExceeded, index } };
				}
				remaining -= entry.uncompressedSize;
			}

			detail::ZIPDirectoryOutput output;
			if (not output.open(directory))
			{
				return Err{ ZIPError{ detail::ZIPOutputError(output) } };
			}
			for (size_t i = 0; i < count; ++i)
			{
				const size_t index = (selection ? (*selection)[i] : i);
				const auto& entry = entries[index];
				const bool isDirectory = (entry.type == ZIPEntryType::Directory);
				if (not (isDirectory ? output.addDirectory(entry.name) : output.openFile(entry.name)))
				{
					return Err{ ZIPError{ detail::ZIPOutputError(output), index } };
				}
				const auto code = read(index, options.password, nullptr, (isDirectory ? nullptr : &output));
				if (code != ZIPErrorCode::OK)
				{
					return Err{ ZIPError{ code, index } };
				}
				if ((not isDirectory) && (not output.closeFile()))
				{
					return Err{ ZIPError{ ZIPErrorCode::IOError, index } };
				}
			}
			if (not output.commit())
			{
				return Err{ ZIPError{ detail::ZIPOutputError(output) } };
			}
			return {};
		}
	};

	ZIPReader::ZIPReader() noexcept = default;
	ZIPReader::ZIPReader(ZIPReader&&) noexcept = default;
	ZIPReader& ZIPReader::operator =(ZIPReader&&) noexcept = default;
	ZIPReader::~ZIPReader() = default;

	ZIPReader::ZIPReader(const FilePathView path, const ZIPReaderOptions& options)
	{
		(void)open(path, options);
	}

	ZIPReader::ZIPReader(std::unique_ptr<IReader> reader, const ZIPReaderOptions& options)
	{
		(void)open(std::move(reader), options);
	}

	Result<void, ZIPError> ZIPReader::open(const FilePathView path, const ZIPReaderOptions& options)
	{
		return open(std::make_unique<BinaryFileReader>(path), options);
	}

	Result<void, ZIPError> ZIPReader::open(std::unique_ptr<IReader> reader, const ZIPReaderOptions& options)
	{
		close();
		auto impl = std::make_unique<Detail>();
		m_error = impl->start(std::move(reader), options);
		if (m_error.code != ZIPErrorCode::OK)
		{
			return Err{ m_error };
		}
		pImpl = std::move(impl);
		return {};
	}

	void ZIPReader::close() noexcept
	{
		pImpl.reset();
		m_error = {};
	}

	bool ZIPReader::isOpen() const noexcept
	{
		return !!pImpl;
	}

	ZIPReader::operator bool() const noexcept
	{
		return isOpen();
	}

	ZIPError ZIPReader::error() const noexcept
	{
		return m_error;
	}

	const Array<ZIPEntry>& ZIPReader::entries() const noexcept
	{
		static const Array<ZIPEntry> Empty;
		return (pImpl ? pImpl->entries : Empty);
	}

	Result<void, ZIPError> ZIPReader::extractToBlob(const size_t index, Blob& dst, const ZIPExtractOptions& options)
	{
		dst.clear();
		if (not pImpl)
		{
			return Err{ ZIPError{ ZIPErrorCode::NotOpen } };
		}
		if (index >= entries().size())
		{
			return Err{ ZIPError{ ZIPErrorCode::EntryNotFound, index } };
		}
		const auto& entry = entries()[index];
		if (entry.type != ZIPEntryType::File)
		{
			return Err{ ZIPError{ ZIPErrorCode::Unsupported, index } };
		}
		if ((entry.uncompressedSize > options.maxOutputBytes) || (entry.uncompressedSize > dst.asArray().max_size()))
		{
			return Err{ ZIPError{ ZIPErrorCode::LimitExceeded, index } };
		}
		const auto code = pImpl->read(index, options.password, &dst, nullptr);
		if (code != ZIPErrorCode::OK)
		{
			dst.clear();
			return Err{ ZIPError{ code, index } };
		}
		return {};
	}

	Result<void, ZIPError> ZIPReader::extractToBlob(const StringView name, Blob& dst, const ZIPExtractOptions& options)
	{
		if (not pImpl)
		{
			dst.clear();
			return Err{ ZIPError{ ZIPErrorCode::NotOpen } };
		}
		const auto index = pImpl->find(name);
		if (not index)
		{
			dst.clear();
			return Err{ index.error() };
		}
		return extractToBlob(*index, dst, options);
	}

	Result<Blob, ZIPError> ZIPReader::extractToBlob(const StringView name, const ZIPExtractOptions& options)
	{
		Blob dst;
		if (const auto result = extractToBlob(name, dst, options); not result)
		{
			return Err{ result.error() };
		}
		return dst;
	}

	Result<Blob, ZIPError> ZIPReader::extractToBlob(const size_t index, const ZIPExtractOptions& options)
	{
		Blob dst;
		if (const auto result = extractToBlob(index, dst, options); not result)
		{
			return Err{ result.error() };
		}
		return dst;
	}

	Result<MemoryReader, ZIPError> ZIPReader::extract(const StringView name, const ZIPExtractOptions& options)
	{
		auto blob = extractToBlob(name, options);
		if (not blob)
		{
			return Err{ blob.error() };
		}
		return MemoryReader{ std::move(*blob) };
	}

	Result<MemoryReader, ZIPError> ZIPReader::extract(const size_t index, const ZIPExtractOptions& options)
	{
		auto blob = extractToBlob(index, options);
		if (not blob)
		{
			return Err{ blob.error() };
		}
		return MemoryReader{ std::move(*blob) };
	}

	Result<void, ZIPError> ZIPReader::extractToFile(const StringView name, const FilePathView path, const ZIPDiskOptions& options)
	{
		if (not pImpl)
		{
			return Err{ ZIPError{ ZIPErrorCode::NotOpen } };
		}
		const auto index = pImpl->find(name);
		if (not index)
		{
			return Err{ index.error() };
		}
		return extractToFile(*index, path, options);
	}

	Result<void, ZIPError> ZIPReader::extractToFile(const size_t index, const FilePathView path, const ZIPDiskOptions& options)
	{
		if (not pImpl)
		{
			return Err{ ZIPError{ ZIPErrorCode::NotOpen } };
		}
		if (index >= entries().size())
		{
			return Err{ ZIPError{ ZIPErrorCode::EntryNotFound, index } };
		}
		const auto& entry = entries()[index];
		if (entry.type != ZIPEntryType::File)
		{
			return Err{ ZIPError{ ZIPErrorCode::Unsupported, index } };
		}
		if (entry.uncompressedSize > options.maxOutputBytes)
		{
			return Err{ ZIPError{ ZIPErrorCode::LimitExceeded, index } };
		}
		detail::AtomicFileWriter output;
		if (not output.open(path, options.overwrite, detail::ParentLinks::Reject))
		{
			return Err{ ZIPError{ detail::ZIPOutputError(output), index } };
		}
		const auto code = pImpl->read(index, options.password, nullptr, &output);
		if (code != ZIPErrorCode::OK)
		{
			return Err{ ZIPError{ code, index } };
		}
		if (not output.commit())
		{
			return Err{ ZIPError{ detail::ZIPOutputError(output), index } };
		}
		return {};
	}

	Result<void, ZIPError> ZIPReader::extractAll(const FilePathView directory, const ZIPDiskOptions& options)
	{
		if (not pImpl)
		{
			return Err{ ZIPError{ ZIPErrorCode::NotOpen } };
		}
		return pImpl->extractDirectory(none, directory, options);
	}

	Result<void, ZIPError> ZIPReader::extractFiles(const std::span<const size_t> indices, const FilePathView directory, const ZIPDiskOptions& options)
	{
		if (not pImpl)
		{
			return Err{ ZIPError{ ZIPErrorCode::NotOpen } };
		}
		return pImpl->extractDirectory(indices, directory, options);
	}
}

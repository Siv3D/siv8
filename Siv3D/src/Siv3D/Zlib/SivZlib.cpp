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

# include <Siv3D/Zlib.hpp>
# include <Siv3D/BinaryFileReader.hpp>
# include <Siv3D/ScopeExit.hpp>
# include <Siv3D/Utility.hpp>
# include <ThirdParty-prebuilt/zlib/zlib.h>
# include "../FileSystem/AtomicFileWriter.hpp"

namespace s3d
{
	namespace
	{
		constexpr uInt ChunkSize = (32 * 1024);

		[[nodiscard]]
		static bool ValidLevel(const int32 level) noexcept
		{
			return (Zlib::MinCompressionLevel <= level) && (level <= Zlib::MaxCompressionLevel);
		}

		[[nodiscard]]
		static bool ValidInput(const void* data, const size_t size, const Blob& dst) noexcept
		{
			if (size == 0)
			{
				return true;
			}

			if ((not data) || (dst.asArray().max_size() < size))
			{
				return false;
			}

			const auto first = static_cast<const Byte*>(data);
			const auto less = std::less<const Byte*>{};
			return dst.isEmpty() || (not less(first, (dst.data() + dst.size()))) || (not less(dst.data(), (first + size)));
		}

		// 圧縮レベルの指定がない場合は展開する。全体のサイズは z_stream のカウンタとは別に管理する。
		template <class Read, class Write>
		[[nodiscard]]
		static bool ProcessStream(const Optional<int32> compressionLevel, uint64 remainingInput, uint64 remainingOutput,
			Read read, Write write)
		{
			z_stream stream{};
			const bool compress = compressionLevel.has_value();
			if ((compress ? ::deflateInit(&stream, *compressionLevel) : ::inflateInit(&stream)) != Z_OK)
			{
				return false;
			}
			const ScopeExit cleanup{ [&] { compress ? ::deflateEnd(&stream) : ::inflateEnd(&stream); } };

			std::array<Bytef, ChunkSize> output;
			for (;;)
			{
				if ((stream.avail_in == 0) && remainingInput)
				{
					const uInt size = static_cast<uInt>(Min<uint64>(ChunkSize, remainingInput));
					stream.next_in = read(size);
					if (not stream.next_in)
					{
						return false;
					}

					stream.avail_in = size;
					remainingInput -= size;
				}

				// 上限ちょうどでは、終端の確認と 1 バイト超過の検出に 1 バイトの空きを渡す。
				const uInt capacity = static_cast<uInt>(std::clamp<uint64>(remainingOutput, 1, ChunkSize));
				stream.next_out = output.data();
				stream.avail_out = capacity;
				const int result = compress
					? ::deflate(&stream, (remainingInput ? Z_NO_FLUSH : Z_FINISH))
					: ::inflate(&stream, Z_NO_FLUSH);

				if ((result != Z_OK) && (result != Z_STREAM_END))
				{
					return false;
				}

				const uInt produced = (capacity - stream.avail_out);
				if ((remainingOutput < produced) || (produced && (not write(output.data(), produced))))
				{
					return false;
				}
				remainingOutput -= produced;

				if (result == Z_STREAM_END)
				{
					return ((stream.avail_in == 0) && (remainingInput == 0));
				}
			}
		}

		[[nodiscard]]
		static bool ProcessFile(const FilePathView inputPath, const FilePathView outputPath,
			const Optional<int32> compressionLevel, const uint64 maxOutputBytes)
		{
			BinaryFileReader reader{ inputPath };
			detail::AtomicFileWriter writer;
			if ((not reader) || (not writer.open(outputPath)))
			{
				return false;
			}

			const auto input = std::make_unique_for_overwrite<Bytef[]>(ChunkSize);
			const auto read = [&](const uInt size)
			{
				return reader.readExact(input.get(), size) ? input.get() : nullptr;
			};
			const auto write = [&](const Bytef* data, const uInt size)
			{
				return (writer.write(data, size) == size);
			};
			return ProcessStream(compressionLevel, static_cast<uint64>(reader.size()), maxOutputBytes, read, write)
				&& writer.commit();
		}
	}

	namespace Zlib
	{
		////////////////////////////////////////////////////////////////
		//
		//	Compress
		//
		////////////////////////////////////////////////////////////////

		Blob Compress(const std::span<const Byte> input, const int32 compressionLevel)
		{
			return Compress(input.data(), input.size(), compressionLevel);
		}

		bool Compress(const std::span<const Byte> input, Blob& dst, const int32 compressionLevel)
		{
			return Compress(input.data(), input.size(), dst, compressionLevel);
		}

		Blob Compress(const void* data, const size_t size, const int32 compressionLevel)
		{
			Blob dst;
			if (not Compress(data, size, dst, compressionLevel))
			{
				return{};
			}
			return dst;
		}

		bool Compress(const void* data, const size_t size, Blob& dst, const int32 compressionLevel)
		{
			if ((not ValidLevel(compressionLevel)) || (not ValidInput(data, size, dst)))
			{
				dst.clear();
				return false;
			}

			z_size_t capacity = ::compressBound_z(size);
			if ((capacity < size) || (dst.asArray().max_size() < capacity))
			{
				dst.clear();
				return false;
			}

			dst.resize(capacity);
			if (::compress2_z(reinterpret_cast<Bytef*>(dst.data()), &capacity,
				static_cast<const Bytef*>(data), size, compressionLevel) != Z_OK)
			{
				dst.clear();
				return false;
			}

			dst.resize(capacity);
			return true;
		}

		////////////////////////////////////////////////////////////////
		//
		//	Decompress
		//
		////////////////////////////////////////////////////////////////

		Blob Decompress(const std::span<const Byte> input, const DecompressOptions options)
		{
			return Decompress(input.data(), input.size(), options);
		}

		bool Decompress(const std::span<const Byte> input, Blob& dst, const DecompressOptions options)
		{
			return Decompress(input.data(), input.size(), dst, options);
		}

		Blob Decompress(const void* data, const size_t size, const DecompressOptions options)
		{
			Blob dst;
			if (not Decompress(data, size, dst, options))
			{
				return{};
			}
			return dst;
		}

		bool Decompress(const void* data, const size_t size, Blob& dst, const DecompressOptions options)
		{
			const bool valid = ValidInput(data, size, dst);
			dst.clear();
			if ((not valid) || (size == 0))
			{
				return false;
			}

			const auto* input = static_cast<const Bytef*>(data);
			const auto read = [&](const uInt count)
			{
				// zlib は next_in の参照先を書き換えない。
				auto* chunk = const_cast<Bytef*>(input);
				input += count;
				return chunk;
			};
			const auto write = [&](const Bytef* buffer, const uInt count)
			{
				dst.append(buffer, count);
				return true;
			};
			const uint64 limit = Min<uint64>(options.maxOutputBytes, dst.asArray().max_size());
			if (not ProcessStream(none, size, limit, read, write))
			{
				dst.clear();
				return false;
			}

			return true;
		}

		////////////////////////////////////////////////////////////////
		//
		//	CompressFileToFile
		//
		////////////////////////////////////////////////////////////////

		bool CompressFileToFile(const FilePathView inputPath, const FilePathView outputPath, const int32 compressionLevel)
		{
			return ValidLevel(compressionLevel)
				&& ProcessFile(inputPath, outputPath, compressionLevel, std::numeric_limits<int64>::max());
		}

		////////////////////////////////////////////////////////////////
		//
		//	DecompressFileToFile
		//
		////////////////////////////////////////////////////////////////

		bool DecompressFileToFile(const FilePathView inputPath, const FilePathView outputPath, const DecompressFileOptions options)
		{
			return ProcessFile(inputPath, outputPath, none, options.maxOutputBytes);
		}
	}
}

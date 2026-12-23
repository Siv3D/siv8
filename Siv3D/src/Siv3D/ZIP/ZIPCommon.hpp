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
# include <algorithm>
# include <Siv3D/BinaryFileReader.hpp>
# include <Siv3D/Unicode.hpp>
# include <Siv3D/ZIPTypes.hpp>
# include <Siv3D/Utility.hpp>
# include "../FileSystem/AtomicFileWriter.hpp"
# include "../../ThirdParty/minizip-ng/mz.h"
# include "../../ThirdParty/minizip-ng/mz_strm.h"
# include "../../ThirdParty/minizip-ng/mz_zip.h"

namespace s3d::detail
{
	inline constexpr int32 ZIPChunkSize = (64 * 1024);

	// minizip uses offsets relative to the start of the supplied ZIP.
	class ZIPStream final : public mz_stream
	{
	public:

		IReader* input = nullptr;
		IWriter* output = nullptr;
		int64 start = 0;
		int64 length = 0;
		bool failed = false;
		void* zip = nullptr;

		ZIPStream() : mz_stream{ &Table, nullptr } {}
		ZIPStream(const ZIPStream&) = delete;
		ZIPStream& operator =(const ZIPStream&) = delete;

		~ZIPStream()
		{
			failed = true; // Discard writes on cancellation.
			close();
		}

		bool open()
		{
			if (input)
			{
				start = input->getPos();
				const int64 end = input->size();
				if ((start < 0) || (end < start) || (input->setPos(end) != end))
				{
					failed = true;
					return false;
				}
				length = (end - start);
			}

			zip = mz_zip_create();
			return zip && (mz_zip_open(zip, static_cast<mz_stream*>(this),
				(input ? MZ_OPEN_MODE_READ : (MZ_OPEN_MODE_WRITE | MZ_OPEN_MODE_CREATE))) == MZ_OK) && (not failed);
		}

		bool close() noexcept
		{
			if (not zip)
			{
				return false;
			}
			const int32 status = mz_zip_close(zip);
			mz_zip_delete(&zip);
			return ((status == MZ_OK) && (not failed));
		}

	private:

		static ZIPStream& Self(void* stream)
		{
			return *static_cast<ZIPStream*>(static_cast<mz_stream*>(stream));
		}

		static int32 Read(void* stream, void* dst, const int32 count)
		{
			auto& s = Self(stream);
			if ((not s.input) || s.failed || (count < 0))
			{
				return MZ_READ_ERROR;
			}
			try
			{
				const int64 remaining = ((s.start + s.length) - s.input->getPos());
				const int32 size = static_cast<int32>(Min<int64>(remaining, count));
				if ((size == 0) || ((size > 0) && s.input->readFully(dst, size)))
				{
					return size;
				}
			}
			catch (...) {}
			s.failed = true;
			return MZ_READ_ERROR;
		}

		static int32 Write(void* stream, const void* src, const int32 count)
		{
			auto& s = Self(stream);
			try
			{
				if (s.output && (not s.failed) && (count >= 0) && (s.output->write(src, count) == count))
				{
					return count;
				}
			}
			catch (...) {}
			s.failed = true;
			return MZ_WRITE_ERROR;
		}

		static int64 Tell(void* stream)
		{
			auto& s = Self(stream);
			try
			{
				return (s.input ? (s.input->getPos() - s.start) : s.output->getPos());
			}
			catch (...)
			{
				s.failed = true;
				return MZ_TELL_ERROR;
			}
		}

		static int32 Seek(void* stream, const int64 offset, const int32 origin)
		{
			auto& s = Self(stream);
			try
			{
				const int64 end = (s.input ? s.length : s.output->size());
				const int64 pos = ((origin == MZ_SEEK_SET) ? 0 : ((origin == MZ_SEEK_END) ? end : Tell(stream)));
				if (s.failed || (pos < 0) || (offset < -pos) || ((end - pos) < offset))
				{
					return MZ_SEEK_ERROR;
				}
				const int64 target = (s.start + (pos + offset));
				if (s.input ? (s.input->setPos(target) == target) : s.output->setPos(target))
				{
					return MZ_OK;
				}
			}
			catch (...) {}
			s.failed = true;
			return MZ_SEEK_ERROR;
		}

		static int32 Error(void* stream)
		{
			return (Self(stream).failed ? MZ_STREAM_ERROR : MZ_OK);
		}

		inline static mz_stream_vtbl Table{
			nullptr, [](void*) -> int32 { return MZ_OK; }, Read, Write, Tell, Seek,
			nullptr, Error, nullptr, nullptr, nullptr, nullptr
		};
	};

	[[nodiscard]]
	inline ZIPErrorCode ZIPOutputError(const StagedOutput& output)
	{
		return (output.alreadyExists() ? ZIPErrorCode::DestinationExists : ZIPErrorCode::IOError);
	}

	[[nodiscard]]
	inline bool GetZIPPassword(const StringView password, const bool aes, std::string& utf8)
	{
		if (password.isEmpty() || password.contains(U'\0') || (not Unicode::ValidateUTF32(password)))
		{
			return false;
		}
		Unicode::ToUTF8(password, utf8);
		return ((not aes) || (utf8.size() <= 128));
	}

	[[nodiscard]]
	inline bool IsZIPDeviceName(std::u32string_view part)
	{
		part = part.substr(0, part.find(U'.'));
		while (part.ends_with(U' '))
		{
			part.remove_suffix(1);
		}
		if ((part.size() < 3) || (7 < part.size()))
		{
			return false;
		}

		char32_t upper[7];
		for (size_t i = 0; i < part.size(); ++i)
		{
			const auto ch = part[i];
			upper[i] = ((U'a' <= ch) && (ch <= U'z')) ? (ch - 32) : ch;
		}
		const std::u32string_view name{ upper, part.size() };
		return ((name == U"CON") || (name == U"PRN") || (name == U"AUX") || (name == U"NUL")
			|| (name == U"CONIN$") || (name == U"CONOUT$")
			|| ((name.size() == 4) && (name.starts_with(U"COM") || name.starts_with(U"LPT"))
				&& std::u32string_view{ U"123456789¹²³" }.contains(name[3])));
	}

	[[nodiscard]]
	inline bool IsValidZIPPath(std::u32string_view name, const bool directory)
	{
		if (directory && name.ends_with(U'/'))
		{
			name.remove_suffix(1);
		}
		for (;;)
		{
			const size_t slash = name.find(U'/');
			const auto part = name.substr(0, slash);
			if (part.empty() || part.ends_with(U'.') || part.ends_with(U' ') || IsZIPDeviceName(part)
				|| (part.find_first_of(U"\\:\"<>|?*") != part.npos)
				|| std::ranges::any_of(part, [](char32_t ch) { return (ch < 32); }))
			{
				return false;
			}
			if (slash == name.npos)
			{
				return true;
			}
			name.remove_prefix(slash + 1);
		}
	}
}

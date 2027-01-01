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
# include <memory>
# define TIFF_DISABLE_DEPRECATED
# include <ThirdParty-prebuilt/libtiff/tiffio.h>
# undef TIFF_DISABLE_DEPRECATED

namespace s3d::detail
{
	using TIFFHandle = std::unique_ptr<TIFF, decltype(&TIFFClose)>;

	// I/O の所有権は呼び出し側に残し、診断とメモリの制限はこのハンドルだけに適用する。
	[[nodiscard]]
	inline TIFFHandle OpenTIFF(const char* mode, thandle_t data, TIFFReadWriteProc read, TIFFReadWriteProc write,
		TIFFSeekProc seek, TIFFSizeProc size)
	{
		const std::unique_ptr<TIFFOpenOptions, decltype(&TIFFOpenOptionsFree)> options{ TIFFOpenOptionsAlloc(), TIFFOpenOptionsFree };

		if (not options)
		{
			return{ nullptr, TIFFClose };
		}

		constexpr TIFFErrorHandlerExtR Handled = [](TIFF*, void*, const char*, const char*, va_list) { return 1; };
		constexpr TIFFReadWriteProc Unsupported = [](thandle_t, void*, tmsize_t) { return tmsize_t{ -1 }; };
		constexpr TIFFCloseProc Close = [](thandle_t) { return 0; };

		TIFFOpenOptionsSetErrorHandlerExtR(options.get(), Handled, nullptr);
		TIFFOpenOptionsSetWarningHandlerExtR(options.get(), Handled, nullptr);
		TIFFOpenOptionsSetMaxSingleMemAlloc(options.get(), (256 * 1024 * 1024));
		TIFFOpenOptionsSetMaxCumulatedMemAlloc(options.get(), (512 * 1024 * 1024));

		return{ TIFFClientOpenExt("Siv3D", mode, data, (read ? read : Unsupported), (write ? write : Unsupported),
			seek, Close, size, nullptr, nullptr, options.get()), TIFFClose };
	}
}

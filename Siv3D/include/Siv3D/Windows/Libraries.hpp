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
# include "../Platform.hpp"

# if (SIV3D_PLATFORM(WINDOWS) && !defined(SIV3D_LIBRARY_BUILD))

	// デバッグビルドの場合、ライブラリ名にサフィックスを付ける
	# if SIV3D_LIBRARY_BUILD_DEBUG
	#	define SIV3D_DEBUG_LIB_SUFFIX(s) #s
	# else
	#	define SIV3D_DEBUG_LIB_SUFFIX(s)
	# endif

	# pragma comment (linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='amd64' publicKeyToken='6595b64144ccf1df' language='*'\"")
	# pragma comment (lib, "bcrypt")
	# pragma comment (lib, "comctl32")
	# pragma comment (lib, "crypt32")
	# pragma comment (lib, "dwmapi")
	# pragma comment (lib, "imm32")
	# pragma comment (lib, "iphlpapi")
	# pragma comment (lib, "mfplat")
	# pragma comment (lib, "mfreadwrite")
	# pragma comment (lib, "mfuuid")
	# pragma comment (lib, "mincore")
	# pragma comment (lib, "ncrypt")
	# pragma comment (lib, "Secur32")
	# pragma comment (lib, "setupapi")
	# pragma comment (lib, "winhttp")
	# pragma comment (lib, "winmm")
	# pragma comment (lib, "wininet")
	# pragma comment (lib, "ws2_32")
	# pragma comment (lib, "freetype/freetype" SIV3D_DEBUG_LIB_SUFFIX(_d))
	# pragma comment (lib, "harfbuzz/harfbuzz-raster" SIV3D_DEBUG_LIB_SUFFIX(_d))
	# pragma comment (lib, "harfbuzz/harfbuzz" SIV3D_DEBUG_LIB_SUFFIX(_d))
	# pragma comment (lib, "libjpeg-turbo/turbojpeg-static" SIV3D_DEBUG_LIB_SUFFIX(_d))
	# pragma comment (lib, "libpng/libpng16" SIV3D_DEBUG_LIB_SUFFIX(_d))
	# pragma comment (lib, "libtiff/tiff" SIV3D_DEBUG_LIB_SUFFIX(_d))
	# pragma comment (lib, "libFLAC/FLAC" SIV3D_DEBUG_LIB_SUFFIX(_d))
	# pragma comment (lib, "libvorbis/vorbis" SIV3D_DEBUG_LIB_SUFFIX(_d))
	# pragma comment (lib, "libopusenc/opusenc" SIV3D_DEBUG_LIB_SUFFIX(_d))
	# pragma comment (lib, "libopus/opus" SIV3D_DEBUG_LIB_SUFFIX(_d))
	# pragma comment (lib, "libogg/ogg" SIV3D_DEBUG_LIB_SUFFIX(_d))
	# pragma comment (lib, "libwebp/libwebp" SIV3D_DEBUG_LIB_SUFFIX(_d))
	# pragma comment (lib, "libwebp/libsharpyuv" SIV3D_DEBUG_LIB_SUFFIX(_d))
	# pragma comment (lib, "opencv/opencv_core4100" SIV3D_DEBUG_LIB_SUFFIX(d))
	# pragma comment (lib, "opencv/opencv_imgproc4100" SIV3D_DEBUG_LIB_SUFFIX(d))
	# pragma comment (lib, "zlib/zlib" SIV3D_DEBUG_LIB_SUFFIX(d))
	# pragma comment (lib, "curl/libcurl" SIV3D_DEBUG_LIB_SUFFIX(_d))
	# pragma comment (lib, "siv3d/Siv3D" SIV3D_DEBUG_LIB_SUFFIX(_d))

	# if (SIV3D_USE_MIMALLOC)
	#	pragma comment (lib, "mimalloc/mimalloc" SIV3D_DEBUG_LIB_SUFFIX(-debug))
	# endif

	# undef SIV3D_DEBUG_LIB_SUFFIX

# endif // (SIV3D_PLATFORM(WINDOWS) && !defined(SIV3D_LIBRARY_BUILD))

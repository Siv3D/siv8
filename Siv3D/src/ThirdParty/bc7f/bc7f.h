// Siv3D's private interface to the BC7 encoder extracted from Basis Universal.
#pragma once
#include <cstdint>

namespace siv3d_bc7f
{
	// Thread-safe; call once before starting a batch of blocks.
	void initialize();

	// Encode 16 row-major RGBA8 pixels into 16 BC7 bytes. Both buffers may be unaligned.
	void compress_block(void* dst, const std::uint8_t* rgba);
}

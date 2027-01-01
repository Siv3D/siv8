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

namespace s3d
{
	template <ReaderObject Reader>
	ZIPReader::ZIPReader(
		Reader&& reader,
		const ZIPReaderOptions& options)
		: ZIPReader{
			std::make_unique<Reader>(std::forward<Reader>(reader)),
			options
		} {}

	template <ReaderObject Reader>
	Result<void, ZIPError> ZIPReader::open(
		Reader&& reader,
		const ZIPReaderOptions& options)
	{
		return open(
			std::make_unique<Reader>(std::forward<Reader>(reader)),
			options);
	}
}

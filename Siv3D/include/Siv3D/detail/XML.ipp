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
	inline bool XML::isValid() const noexcept
	{
		return static_cast<bool>(m_document);
	}

	inline bool XML::isInvalid() const noexcept
	{
		return (not isValid());
	}

	inline XML::operator bool() const noexcept
	{
		return isValid();
	}

	template <ReaderObject Reader>
	XML XML::Load(Reader&& reader, const XMLReadOptions& options)
	{
		Reader owned(std::move(reader));
		return Load(owned, options);
	}

	template <ReaderObject Reader>
	Result<XML, Array<XMLParseErrorReason>> XML::LoadResult(Reader&& reader, const XMLReadOptions& options)
	{
		Reader owned(std::move(reader));
		return LoadResult(owned, options);
	}
}

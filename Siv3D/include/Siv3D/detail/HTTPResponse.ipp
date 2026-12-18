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
	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	inline HTTPResponse::HTTPResponse(const HTTPStatusCode statusCode, HTTPHeaders headers, Blob body, URL url) noexcept
		: m_statusCode{ statusCode }
		, m_headers{ std::move(headers) }
		, m_body{ std::move(body) }
		, m_url{ std::move(url) } {}

	////////////////////////////////////////////////////////////////
	//
	//	Status
	//
	////////////////////////////////////////////////////////////////

	inline HTTPStatusCode HTTPResponse::getStatusCode() const noexcept
	{
		return m_statusCode;
	}

	inline int32 HTTPResponse::getStatusCodeInt() const noexcept
	{
		return FromEnum(m_statusCode);
	}

	inline bool HTTPResponse::isOK() const noexcept
	{
		return (m_statusCode == HTTPStatusCode::Ok);
	}

	inline bool HTTPResponse::isSuccessful() const noexcept
	{
		return SimpleHTTP::IsSuccess(m_statusCode);
	}

	inline bool HTTPResponse::isRedirect() const noexcept
	{
		return SimpleHTTP::IsRedirect(m_statusCode);
	}

	inline bool HTTPResponse::isClientError() const noexcept
	{
		return SimpleHTTP::IsClientError(m_statusCode);
	}

	inline bool HTTPResponse::isServerError() const noexcept
	{
		return SimpleHTTP::IsServerError(m_statusCode);
	}

	////////////////////////////////////////////////////////////////
	//
	//	headers
	//
	////////////////////////////////////////////////////////////////

	inline const HTTPHeaders& HTTPResponse::headers() const& noexcept
	{
		return m_headers;
	}

	////////////////////////////////////////////////////////////////
	//
	//	isSaved
	//
	////////////////////////////////////////////////////////////////

	inline bool HTTPResponse::isSaved() const noexcept
	{
		return (not m_savedPath.isEmpty());
	}

	////////////////////////////////////////////////////////////////
	//
	//	savedPath
	//
	////////////////////////////////////////////////////////////////

	inline const FilePath& HTTPResponse::savedPath() const& noexcept
	{
		return m_savedPath;
	}

	////////////////////////////////////////////////////////////////
	//
	//	body
	//
	////////////////////////////////////////////////////////////////

	inline const Blob& HTTPResponse::body() const& noexcept
	{
		return m_body;
	}

	inline Blob HTTPResponse::body() && noexcept
	{
		return std::move(m_body);
	}

	////////////////////////////////////////////////////////////////
	//
	//	bodyReader
	//
	////////////////////////////////////////////////////////////////

	inline MemoryViewReader HTTPResponse::bodyReader() const& noexcept
	{
		return MemoryViewReader{ m_body.data(), m_body.size() };
	}
}

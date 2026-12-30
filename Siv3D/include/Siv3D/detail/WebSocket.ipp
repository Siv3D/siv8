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

namespace s3d
{
	inline WebSocketEvent::WebSocketEvent(Value&& value) noexcept
		: m_value{ std::move(value) } {}

	inline const WebSocketOpened* WebSocketEvent::opened() const& noexcept
	{
		return std::get_if<WebSocketOpened>(&m_value);
	}

	inline Optional<std::string_view> WebSocketEvent::textUTF8() const& noexcept
	{
		if (const auto* s = std::get_if<std::string>(&m_value))
		{
			return std::string_view{ *s };
		}

		return none;
	}

	inline const Blob* WebSocketEvent::binary() const& noexcept
	{
		return std::get_if<Blob>(&m_value);
	}

	inline const WebSocketClosed* WebSocketEvent::closed() const& noexcept
	{
		return std::get_if<WebSocketClosed>(&m_value);
	}

	inline bool WebSocket::isOpen() const noexcept
	{
		return (status() == WebSocketStatus::Open);
	}
}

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
# include "WebSocketTransport.hpp"

namespace s3d
{
	class SIV3D_NOVTABLE ISiv3DWebSocket
	{
	public:

		[[nodiscard]]
		static ISiv3DWebSocket* Create();

		virtual ~ISiv3DWebSocket() = default;

		virtual void submit(const std::shared_ptr<detail::WebSocketState>& state, detail::WebSocketEndpoint&& endpoint) = 0;
	};
}

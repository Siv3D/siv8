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
# include "HTTPTask.hpp"

namespace s3d
{
	class SIV3D_NOVTABLE ISiv3DHTTP
	{
	public:

		[[nodiscard]]
		static ISiv3DHTTP* Create();

		virtual ~ISiv3DHTTP() = default;

		virtual void submit(detail::HTTPJob&& job) = 0;
	};
}

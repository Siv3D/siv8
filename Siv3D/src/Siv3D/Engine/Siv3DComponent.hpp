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
# include <Siv3D/Platform.hpp>

namespace s3d
{
	template <class Interface>
	class Siv3DComponent
	{
	public:

		~Siv3DComponent()
		{
			// must be released prior to the destructor executing
			SIV3D_ASSERT(pInterface == nullptr);
		}

		[[nodiscard]]
		Interface* get() noexcept
		{
			return pInterface;
		}

		void release()
		{
			delete pInterface;
			pInterface = nullptr;
		}

	private:

		Interface* pInterface = Interface::Create();
	};
}

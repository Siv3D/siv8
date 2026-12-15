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
# include "../Error.hpp"
# include "../String.hpp"

namespace s3d
{	
	////////////////////////////////////////////////////////////////
	//
	//	InternalEngineError
	//
	////////////////////////////////////////////////////////////////

	/// @brief エンジン内部エラー
	class InternalEngineError final : public Error
	{
	public:

		using Error::Error;
		
		////////////////////////////////////////////////////////////////
		//
		//	type
		//
		////////////////////////////////////////////////////////////////

		/// @brief エラーの種類を返します。
		/// @return U"InternalEngineError"
		[[nodiscard]]
		constexpr String type() const override
		{
			return U"InternalEngineError";
		}
	};
}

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
	constexpr bool TextDrawResult::succeeded() const noexcept
	{
		return (status != Status::Failed);
	}

	constexpr bool TextDrawResult::fits() const noexcept
	{
		return (status == Status::Fits);
	}

	constexpr bool TextDrawResult::isTruncated() const noexcept
	{
		return (status == Status::Truncated);
	}
}

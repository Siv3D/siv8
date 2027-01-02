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
# include <Siv3D/Common.hpp>
# include <Siv3D/IImageEncoder.hpp>

namespace s3d
{
	class SIV3D_NOVTABLE ISiv3DImageEncoder
	{
	public:

		[[nodiscard]]
		static ISiv3DImageEncoder* Create();

		virtual ~ISiv3DImageEncoder() = default;

		virtual void init() = 0;

		virtual bool add(std::unique_ptr<IImageEncoder> encoder) = 0;

		virtual void remove(StringView encoderName) = 0;

		virtual const Array<std::unique_ptr<IImageEncoder>>& enumEncoder() const noexcept = 0;

		virtual String getEncoderNameFromExtension(StringView extension) const = 0;

		virtual bool save(ImageView image, StringView encoderName, FilePathView path, IsAlphaPremultiplied premultiplied) const = 0;

		virtual bool encode(ImageView image, StringView encoderName, IWriter& writer, IsAlphaPremultiplied premultiplied) const = 0;

		virtual Blob encode(ImageView image, StringView encoderName, IsAlphaPremultiplied premultiplied) const = 0;
	};
}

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
# include <span>
# include <Siv3D/SVG.hpp>
# include <ThirdParty/lunasvg/lunasvg.h>

namespace s3d
{
	class SVG::SVGDetail
	{
	public:

		bool parse(std::span<const Byte> source);

		[[nodiscard]]
		bool isEmpty() const noexcept;

		[[nodiscard]]
		double width() const noexcept;

		[[nodiscard]]
		double height() const noexcept;

		void clear();

		[[nodiscard]]
		Image render(const Optional<int32>& maxWidth, const Optional<int32>& maxHeight, const Color& background, PremultiplyAlpha premultiplyAlpha) const;

	private:

		std::unique_ptr<lunasvg::Document> m_document;
	};
}

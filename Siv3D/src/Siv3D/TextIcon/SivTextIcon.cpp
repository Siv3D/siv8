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

# include <Siv3D/TextIcon.hpp>
# include <Siv3D/FloatQuad.hpp>
# include <Siv3D/Image.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/Renderer2D/IRenderer2D.hpp>

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		bool IsValid(const TextIconOptions& options) noexcept
		{
			return ((0 < options.height) && (0 <= options.advance.value_or(0.0)));
		}

		[[nodiscard]]
		bool IsValid(const TextureRegion& source) noexcept
		{
			return (source.texture && (source.size.x != 0) && (source.size.y != 0));
		}

		[[nodiscard]]
		TextureRegion MakeSource(const ImageView view, const PremultiplyAlpha premultiplyAlpha)
		{
			Image image = view.cloned();

			if (premultiplyAlpha)
			{
				image.premultiplyAlpha();
			}

			return TextureRegion{ Texture{ image } };
		}
	}

	struct TextIcon::Data
	{
		Texture texture;
		FloatRect uv;
		String altText;
		TextIconOptions options;
		RectF region;
		double advance;

		Data(const TextureRegion& source, const StringView text, const TextIconOptions& settings)
			: texture{ source.texture }
			, altText{ text }
			, options{ settings }
		{
			setRegion(source);
		}

		void setRegion(const TextureRegion& source) noexcept
		{
			// 描画サイズによる反転も UV に含め、幅と高さを正にそろえる。
			uv = source.uvRect;
			if (source.size.x < 0)
			{
				std::swap(uv.left, uv.right);
			}
			if (source.size.y < 0)
			{
				std::swap(uv.top, uv.bottom);
			}

			const double width = (options.height * std::abs(static_cast<double>(source.size.x) / source.size.y));
			advance = options.advance.value_or(width);
			region = RectF{ ((advance - width) * 0.5), (-options.baseline * options.height), width, options.height };
		}
	};

	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	TextIcon::TextIcon(const TextureRegion& source, const StringView altText, const TextIconOptions& options)
	{
		if (IsValid(source) && IsValid(options))
		{
			m_data = std::make_shared<Data>(source, altText, options);
		}
	}

	TextIcon::TextIcon(const ImageView source, const StringView altText, const TextIconOptions& options, const PremultiplyAlpha premultiplyAlpha)
	{
		if (source && IsValid(options))
		{
			const auto region = MakeSource(source, premultiplyAlpha);
			if (region.texture)
			{
				m_data = std::make_shared<Data>(region, altText, options);
			}
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	isEmpty
	//
	////////////////////////////////////////////////////////////////

	bool TextIcon::isEmpty() const noexcept
	{
		return (not m_data);
	}

	TextIcon::operator bool() const noexcept
	{
		return (not isEmpty());
	}

	////////////////////////////////////////////////////////////////
	//
	//	altText
	//
	////////////////////////////////////////////////////////////////

	StringView TextIcon::altText() const noexcept
	{
		return (m_data ? StringView{ m_data->altText } : StringView{});
	}

	////////////////////////////////////////////////////////////////
	//
	//	replace
	//
	////////////////////////////////////////////////////////////////

	bool TextIcon::replace(const TextureRegion& source)
	{
		if ((not m_data) || (not IsValid(source)))
		{
			return false;
		}

		m_data->texture = source.texture;
		m_data->setRegion(source);
		return true;
	}

	bool TextIcon::replace(const ImageView source, const PremultiplyAlpha premultiplyAlpha)
	{
		return (m_data && source && replace(MakeSource(source, premultiplyAlpha)));
	}

	////////////////////////////////////////////////////////////////
	//
	//	advance
	//
	////////////////////////////////////////////////////////////////

	double TextIcon::advance(const double size) const noexcept
	{
		return ((m_data && (0 < size)) ? (m_data->advance * size) : 0.0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	regionBase
	//
	////////////////////////////////////////////////////////////////

	RectF TextIcon::regionBase(const double size, const Vec2 pos) const noexcept
	{
		if ((not m_data) || (size <= 0))
		{
			return{ pos, 0, 0 };
		}

		const auto& region = m_data->region;
		return{ (pos + region.pos * size), (region.size * size) };
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawBase
	//
	////////////////////////////////////////////////////////////////

	RectF TextIcon::drawBase(const double size, const Vec2 pos, const ColorF& color) const
	{
		const RectF rect = regionBase(size, pos);
		if (0 < rect.h)
		{
			const ColorF diffuse = (m_data->options.tint ? color : ColorF{ 1.0, color.a });
			SIV3D_ENGINE(Renderer2D)->addTexturedQuad(
				m_data->texture, FloatQuad::FromRect(rect.x, rect.y, rect.w, rect.h), m_data->uv, diffuse.toFloat4());
		}

		return rect;
	}
}

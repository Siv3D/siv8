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

# include <limits>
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
		Float2 sourceSize;
		RectF region;
		double advance;
		double verticalAdvance;
		bool tint;

		Data(const TextureRegion& source, const StringView text, const TextIconOptions& settings)
			: texture{ source.texture }
			, altText{ text }
			, sourceSize{ source.size }
			, tint{ settings.tint }
		{
			setUV(source);

			const double width = (settings.height * std::abs(static_cast<double>(sourceSize.x) / sourceSize.y));
			advance = settings.advance.value_or(width);
			verticalAdvance = settings.advance.value_or(settings.height);
			region = RectF{ ((advance - width) * 0.5), (-settings.baseline * settings.height), width, settings.height };
		}

		[[nodiscard]]
		bool hasSameAspectRatio(const double width, const double height) const noexcept
		{
			// 一様に拡縮しても Float2 の各軸は別々に丸められる。常に作成時の寸法と比較する。
			const double a = std::abs(sourceSize.x * height);
			const double b = std::abs(sourceSize.y * width);
			return (std::abs(a - b) <= (2 * std::numeric_limits<float>::epsilon() * Max(a, b)));
		}

		void setUV(const TextureRegion& source) noexcept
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

	StringView TextIcon::altText() const& noexcept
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
		if ((not m_data) || (not IsValid(source)) || (not m_data->hasSameAspectRatio(source.size.x, source.size.y)))
		{
			return false;
		}

		m_data->texture = source.texture;
		m_data->setUV(source);
		return true;
	}

	bool TextIcon::replace(const ImageView source, const PremultiplyAlpha premultiplyAlpha)
	{
		// 縦横比が異なるときは画素の複製とテクスチャ作成を省く。
		return (m_data && source && m_data->hasSameAspectRatio(source.width(), source.height())
			&& replace(MakeSource(source, premultiplyAlpha)));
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

	double TextIcon::verticalAdvance(const double size) const noexcept
	{
		return ((m_data && (0 < size)) ? (m_data->verticalAdvance * size) : 0.0);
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
			const ColorF diffuse = (m_data->tint ? color : ColorF{ 1.0, color.a });
			SIV3D_ENGINE(Renderer2D)->addTexturedQuad(
				m_data->texture, FloatQuad::FromRect(rect.x, rect.y, rect.w, rect.h), m_data->uv, diffuse.toFloat4());
		}

		return rect;
	}
}

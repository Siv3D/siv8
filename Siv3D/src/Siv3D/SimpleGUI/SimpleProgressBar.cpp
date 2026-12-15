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

# include <Siv3D/GUIColorStyle.hpp>
# include <Siv3D/GUIShapeStyle.hpp>
# include <Siv3D/SimpleGUI/SimpleProgressBar.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/Renderer2D/IRenderer2D.hpp>
# include <Siv3D/Polygon/TriangleFan.hpp>
# include "ProgressBarFill.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	SimpleProgressBar::SimpleProgressBar(const double progress, const Vec2& pos, const Theme theme)
		: SimpleProgressBar{ progress, pos, DefaultWidth, theme } {}

	SimpleProgressBar::SimpleProgressBar(const double progress, const Vec2& pos, const double width, const Theme theme)
		: SimpleProgressBar{ progress, pos, Anchor::TopLeft, width, theme } {}

	SimpleProgressBar::SimpleProgressBar(const double progress, const Vec2& pos, const double width, const bool enabled, const Theme theme)
		: SimpleProgressBar{ progress, pos, Anchor::TopLeft, width, enabled, theme } {}

	SimpleProgressBar::SimpleProgressBar(const double progress, const Vec2& pos, const Anchor anchor, const Theme theme)
		: SimpleProgressBar{ progress, pos, anchor, DefaultWidth, theme } {}

	SimpleProgressBar::SimpleProgressBar(const double progress, const Vec2& pos, const Anchor anchor, const double width, const Theme theme)
		: SimpleProgressBar{ progress, pos, anchor, width, true, theme } {}

	SimpleProgressBar::SimpleProgressBar(const double progress, const Vec2& pos, const Anchor anchor, const double width, bool enabled, const Theme theme)
		: ISimpleGUIElement{ pos, anchor, enabled, theme }
		, m_width{ width }
		, m_state{ .progress = Clamp(progress, 0.0, 1.0) } {}

	////////////////////////////////////////////////////////////////
	//
	//	setWidth, getWidth
	//
	////////////////////////////////////////////////////////////////

	SimpleProgressBar& SimpleProgressBar::setWidth(const double width)
	{
		if (const auto oldWidth = std::exchange(m_width, width);
			oldWidth != m_width)
		{
			setDirty();
		}

		return *this;
	}

	double SimpleProgressBar::getWidth() const
	{
		return m_width;
	}

	////////////////////////////////////////////////////////////////
	//
	//	setProgress, getProgress
	//
	////////////////////////////////////////////////////////////////

	SimpleProgressBar& SimpleProgressBar::setProgress(const double progress)
	{
		if (const auto oldProgress = std::exchange(m_state.progress, Clamp(progress, 0.0, 1.0));
			oldProgress != m_state.progress)
		{
			setDirty();
		}

		return *this;
	}

	double SimpleProgressBar::getProgress() const
	{
		return m_state.progress;
	}

	////////////////////////////////////////////////////////////////
	//
	//	region
	//
	////////////////////////////////////////////////////////////////

	RectF SimpleProgressBar::region() const
	{
		const GUIShapeStyle& shapeStyle = getTheme().getShapeStyle();
		const double barHeight = shapeStyle[Theme::Constant::ProgressBarHeight];
		const double height = (barHeight + shapeStyle[Theme::Constant::ProgressBarVerticalPadding] * 2.0);

		if (isDirty())
		{
			const double barWidth = Max(1.0, (m_width - shapeStyle[Theme::Constant::ProgressBarPaddingLeft] - shapeStyle[Theme::Constant::ProgressBarPaddingRight]));
			const double cornerRadius = Min(shapeStyle[Theme::Constant::ProgressBarCornerRadius], (barHeight / 2.0));
			const RoundRect track{ 0, 0, barWidth, barHeight, cornerRadius };
			if (m_cache.track != track)
			{
				m_cache.track = track;
				m_cache.outline.clear();
			}

			if ((m_state.progress <= 0.0) || (not IsFinite(m_state.progress)))
			{
				m_cache.vertices.clear();
			}
			else
			{
				if (m_cache.outline.isEmpty())
				{
					auto outline = track.outer(QualityFactor{ 1.0 });
					// A cut removes at least one vertex and adds at most two.
					if (3 <= outline.size())
					{
						m_cache.indices = detail::MakeTriangleFan(outline.size() + 1);
					}
					m_cache.outline = std::move(outline);
				}

				detail::BuildProgressBarFill(m_cache.vertices, m_cache.outline, barWidth, m_state.progress);
			}

			clearDirty();
		}

		return{ getAnchor(), getPos(), m_width, height };
	}

	////////////////////////////////////////////////////////////////
	//
	//	updateBase
	//
	////////////////////////////////////////////////////////////////

	bool SimpleProgressBar::updateBase()
	{
		return false;
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawBase
	//
	////////////////////////////////////////////////////////////////

	void SimpleProgressBar::drawBase() const
	{
		if (not isVisible())
		{
			return;
		}

		const GUIColorStyle& colorStyle = getTheme().getColorStyle();
		const GUIShapeStyle& shapeStyle = getTheme().getShapeStyle();
		const RectF backgroundRect = region();

		// 背景描画
		if (const ColorF backgroundColor = colorStyle.getBackgroundColor(isEnabled(), m_mouseState.hovered, m_mouseState.pressed);
			(0.0 < backgroundColor.a))
		{
			backgroundRect.draw(backgroundColor);
		}

		// プログレスバー描画
		{
			const Vec2 offset{
				(backgroundRect.x + shapeStyle[Theme::Constant::ProgressBarPaddingLeft]),
				(backgroundRect.y + shapeStyle[Theme::Constant::ProgressBarVerticalPadding])
			};
			const RoundRect box = m_cache.track.movedBy(offset);

			const ColorF innerShadowColor = colorStyle.getInnerShadowColor(isEnabled(), m_mouseState.hovered, m_mouseState.pressed);
			box.draw(innerShadowColor);

			const double innerShadowThickness = shapeStyle[Theme::Constant::InnerShadowThickness];
			const double innerRadius = (((box.w - innerShadowThickness) / box.w) * box.r);
			const RoundRect innerRect = box.stretched(-innerShadowThickness).withR(innerRadius);
			const ColorF containerColor = colorStyle.getContainerColor(isEnabled(), m_mouseState.hovered, m_mouseState.pressed);
			innerRect.draw(containerColor);

			if (3 <= m_cache.vertices.size())
			{
				const ColorF fillColor = colorStyle.getFillColor(isEnabled(), m_mouseState.hovered, m_mouseState.pressed);
				const auto indices = std::span{ m_cache.indices }.first(m_cache.vertices.size() - 2);
				SIV3D_ENGINE(Renderer2D)->addPolygon(m_cache.vertices, indices, Float2{ offset }, fillColor.toFloat4());
			}
		}
	}
}

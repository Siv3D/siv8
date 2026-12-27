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

# include <Siv3D/DrawableText.hpp>
# include <Siv3D/DrawableRichText.hpp>
# include <Siv3D/TextLayout.hpp>
# include <Siv3D/Char.hpp>
# include <Siv3D/Font/DrawableTextLayout.hpp>
# include <Siv3D/TextStyle.hpp>
# include <Siv3D/TextLayoutResult.hpp>
# include <Siv3D/TextEffect/BasicTextEffect.hpp>
# include <Siv3D/Font/IFont.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>

namespace s3d
{
	namespace detail
	{
		// ラベルごとに直近の矩形用の配置を保持する。位置と乗算色は配置に影響しない。
		struct LabelLayout
		{
			TextDrawOptions options;
			double characterSpacing;
			double lineHeightScale;
			TextLayout layout;

			// 行数の上限は幅・高さと同様に、字形形成と改行候補を再利用して変更できる。
			[[nodiscard]]
			bool matches(const TextDrawOptions& other, const double spacing, const double scale) const noexcept
			{
				return ((characterSpacing == spacing) && (lineHeightScale == scale)
					&& (options.size == other.size) && (options.wrap == other.wrap) && (options.overflow == other.overflow)
					&& (options.lineGap == other.lineGap) && (options.ligatures == other.ligatures)
					&& (options.language == other.language));
			}

			static const TextLayout& Get(std::shared_ptr<LabelLayout>& cache, const Font& font, const auto& text,
				const SizeF bounds, const TextDrawOptions& options, const EnableLigatures ligatures = EnableLigatures::Yes,
				const double characterSpacing = 0, const double lineHeightScale = 1,
				const ReadingDirection direction = ReadingDirection::LeftToRight)
			{
				static const TextLayout Empty;
				const TextLayoutConstraints limits{ bounds.x, bounds.y, options.maxLines };
				const bool reuse = (cache && cache->matches(options, characterSpacing, lineHeightScale));
				if (reuse && (cache->layout.m_constraints == limits))
				{
					return cache->layout;
				}

				if (reuse && (cache.use_count() == 1))
				{
					if (cache->layout.reflow(limits))
					{
						return cache->layout;
					}
					// 負の寸法では直前の配置を保ち、再形成に失敗した配置だけを破棄する。
					if (not cache->layout)
					{
						cache.reset();
					}
					return Empty;
				}

				auto next = std::make_shared<LabelLayout>();
				next->options = options;
				next->characterSpacing = characterSpacing;
				next->lineHeightScale = lineHeightScale;
				if (reuse)
				{
					// コピー元や効果からの呼び出し元が使っている行・字形の配列は複製しない。
					next->layout.m_prepared = cache->layout.m_prepared;
					if (not next->layout.reflow(limits))
					{
						return Empty;
					}
				}
				else
				{
					next->layout = TextLayout{ font, text, {
						.size = options.size,
						.width = bounds.x,
						.height = bounds.y,
						.wrap = options.wrap,
						.maxLines = options.maxLines,
						.overflow = options.overflow,
						.lineGap = options.lineGap,
						.ligatures = (ligatures ? options.ligatures : EnableLigatures::No),
						.language = options.language,
						.characterSpacing = characterSpacing,
						.lineHeightScale = lineHeightScale,
						.direction = direction,
					} };
					if (not next->layout)
					{
						return Empty;
					}
				}
				cache = std::move(next);
				return cache->layout;
			}

			struct Placement
			{
				const TextLayout& layout;
				Vec2 pos;
			};

			// 読み方向はラベルごとに固定。縦書きは再配置後の実幅で枠の右端にそろえる。
			static Placement Place(const DrawableText& label, const RectF& area, const TextDrawOptions& options,
				const TextStyle& style = TextStyle::Default())
			{
				const auto direction = label.readingDirection();
				const auto& layout = Get(label.m_layout, label.font(), label.text(), area.size, options, label.m_ligatures,
					style.characterSpacing, style.lineHeightScale, direction);
				return{ layout, ((direction == ReadingDirection::TopToBottom) ? area.tr().movedBy(-layout.width(), 0) : area.pos) };
			}

			static TextDrawResult Draw(const TextLayout& layout, const Vec2 pos, const ColorF& color)
			{
				return (layout.draw(pos, color) ? Result(layout, pos) : TextDrawResult{});
			}

			static TextDrawResult Result(const TextLayout& layout, const Vec2 pos)
			{
				using Status = TextDrawResult::Status;
				const auto status = (layout.isTruncated() ? Status::Truncated : (layout.fits() ? Status::Fits : Status::Overflow));
				return{ status, layout.region(pos), layout.omittedRange() };
			}

			static TextLayoutResult Measure(const TextLayout& layout, const Vec2 pos)
			{
				return (layout ? TextLayoutResult{ layout.fits(), layout.region(pos) } : TextLayoutResult{});
			}
		};
	}

	////////////////////////////////////////////////////////////////
	//
	//	DrawableRichText
	//
	////////////////////////////////////////////////////////////////

	DrawableRichText::DrawableRichText(const Font& font, RichText text)
		: m_font{ font }
		, m_text{ std::move(text) } {}

	// 位置指定では字間と行高倍率だけが配置を変える。コピーしたラベルの配置は上書きしない。
	struct DrawableRichText::UnboundedLayout
	{
		double characterSpacing;
		double lineHeightScale;
		TextLayout layout;

		UnboundedLayout(const Font& font, const RichText& text, const TextStyle& style)
			: characterSpacing{ style.characterSpacing }
			, lineHeightScale{ style.lineHeightScale }
			, layout{ font, text, { .overflow = TextOverflow::Stop, .characterSpacing = characterSpacing, .lineHeightScale = lineHeightScale } } {}
	};

	RectF DrawableRichText::place(const TextStyle& style, Vec2 pos, const Origin origin, const ColorF* const color) const
	{
		if ((not m_unbounded) || (m_unbounded->characterSpacing != style.characterSpacing)
			|| (m_unbounded->lineHeightScale != style.lineHeightScale))
		{
			m_unbounded = std::make_shared<UnboundedLayout>(m_font, m_text, style);
		}

		const auto& layout = m_unbounded->layout;
		if (not layout)
		{
			return{};
		}
		if (origin == Origin::Center)
		{
			pos -= (layout.region().size * 0.5);
		}
		else if (origin == Origin::Baseline)
		{
			if (layout.lines().isEmpty())
			{
				return{};
			}
			pos -= layout.lines().front().baseline;
		}

		return ((not color) || layout.draw(style, pos, *color)) ? layout.region(pos) : RectF{};
	}

	RectF DrawableRichText::region(const Vec2 pos) const
	{
		return region(TextStyle::Default(), pos);
	}

	RectF DrawableRichText::regionAt(const Vec2 pos) const
	{
		return regionAt(TextStyle::Default(), pos);
	}

	RectF DrawableRichText::regionBase(const Vec2 pos) const
	{
		return regionBase(TextStyle::Default(), pos);
	}

	RectF DrawableRichText::draw(const Vec2 pos, const ColorF& color) const
	{
		return draw(TextStyle::Default(), pos, color);
	}

	RectF DrawableRichText::draw(const double x, const double y, const ColorF& color) const
	{
		return draw(Vec2{ x, y }, color);
	}

	RectF DrawableRichText::draw(const TextStyle& style, const double x, const double y, const ColorF& color) const
	{
		return draw(style, Vec2{ x, y }, color);
	}

	RectF DrawableRichText::drawAt(const Vec2 pos, const ColorF& color) const
	{
		return drawAt(TextStyle::Default(), pos, color);
	}

	RectF DrawableRichText::drawBase(const Vec2 pos, const ColorF& color) const
	{
		return drawBase(TextStyle::Default(), pos, color);
	}

	TextDrawResult DrawableRichText::draw(const RectF& area, const ColorF& color) const
	{
		return draw(area, TextDrawOptions{}, color);
	}

	TextDrawResult DrawableRichText::draw(const RectF& area, const TextDrawOptions& options, const ColorF& color) const
	{
		return draw(TextStyle::Default(), area, options, color);
	}

	TextDrawResult DrawableRichText::draw(const TextStyle& style, const RectF& area, const TextDrawOptions& options, const ColorF& color) const
	{
		const auto& layout = detail::LabelLayout::Get(m_layout, m_font, m_text, area.size, options,
			EnableLigatures::Yes, style.characterSpacing, style.lineHeightScale);
		return (layout.draw(style, area.pos, color) ? detail::LabelLayout::Result(layout, area.pos) : TextDrawResult{});
	}

	TextLayoutResult DrawableRichText::fits(const RectF& area, const TextDrawOptions& options) const
	{
		return fits(TextStyle::Default(), area, options);
	}

	TextLayoutResult DrawableRichText::fits(const TextStyle& style, const RectF& area, const TextDrawOptions& options) const
	{
		const auto& layout = detail::LabelLayout::Get(m_layout, m_font, m_text, area.size, options,
			EnableLigatures::Yes, style.characterSpacing, style.lineHeightScale);
		return detail::LabelLayout::Measure(layout, area.pos);
	}

	////////////////////////////////////////////////////////////////
	//
	//	DrawableText
	//
	////////////////////////////////////////////////////////////////

	const Font& DrawableText::font() const& noexcept
	{
		return m_font;
	}

	Font DrawableText::font() && noexcept
	{
		return m_font;
	}

	const String& DrawableText::text() const& noexcept
	{
		if (m_source)
		{
			return m_source->text;
		}
		static const String Empty;
		return Empty;
	}

	String DrawableText::text() &&
	{
		if (not m_source)
		{
			return{};
		}
		String result = ((m_source.use_count() == 1) ? std::move(m_source->text) : String{ m_source->text });
		m_source.reset();
		m_layout.reset();
		return result;
	}

	const DrawableText::Source& DrawableText::resolvedSource() const
	{
		if (not m_source)
		{
			static const Source Empty;
			return Empty;
		}
		if (not m_source->resolved)
		{
			SIV3D_ENGINE(Font)->resolveDrawableText(*this, m_ligatures);
			m_source->resolved = true;
		}
		return *m_source;
	}

	const Array<ResolvedGlyph>& DrawableText::resolvedGlyphs() const&
	{
		return resolvedSource().glyphs;
	}

	Array<ResolvedGlyph> DrawableText::resolvedGlyphs() &&
	{
		if (m_source.use_count() != 1)
		{
			return resolvedGlyphs();
		}
		(void)resolvedGlyphs();
		m_source->positions.clear();
		m_source->resolved = false;
		return std::exchange(m_source->glyphs, {});
	}

	ReadingDirection DrawableText::readingDirection() const noexcept
	{
		return m_readingDirection;
	}

	DrawableText::DrawableText(const Font& _font, const String& _text, const EnableLigatures enableLigatures)
		: DrawableText{ _font, String{ _text }, ReadingDirection::LeftToRight, enableLigatures } {}

	DrawableText::DrawableText(const Font& _font, String&& _text, const EnableLigatures enableLigatures)
		: DrawableText{ _font, std::move(_text), ReadingDirection::LeftToRight, enableLigatures } {}

	DrawableText::DrawableText(const Font& _font, const String& _text, const ReadingDirection _readingDirection, const EnableLigatures enableLigatures)
		: DrawableText{ _font, String{ _text }, _readingDirection, enableLigatures } {}

	DrawableText::DrawableText(const Font& _font, String&& _text, const ReadingDirection _readingDirection, const EnableLigatures enableLigatures)
		: m_font{ _font }
		, m_source{ std::make_shared<Source>(std::move(_text)) }
		, m_readingDirection{ _readingDirection }
		, m_ligatures{ enableLigatures } {}

	////////////////////////////////////////////////////////////////
	//
	//	getXAdvances
	//
	////////////////////////////////////////////////////////////////

	Array<double> DrawableText::getXAdvances() const
	{
		return getXAdvances(m_font.baseSize());
	}

	Array<double> DrawableText::getXAdvances(const double fontSize) const
	{
		if (m_readingDirection == ReadingDirection::TopToBottom)
		{
			return SIV3D_ENGINE(Font)->getXAdvances(m_font.id(), text(), resolvedGlyphs(), fontSize);
		}
		return DrawableTextLayout{ *this, SIV3D_ENGINE(Font)->getInfo(m_font.id()), fontSize, TextStyle::Default() }.advances();
	}

	////////////////////////////////////////////////////////////////
	//
	//	region
	//
	////////////////////////////////////////////////////////////////

	RectF DrawableText::region(const double x, const double y) const
	{
		return region(TextStyle::Default(), m_font.baseSize(), Vec2{ x, y });
	}

	RectF DrawableText::region(const Vec2 pos) const
	{
		return region(TextStyle::Default(), m_font.baseSize(), pos);
	}

	RectF DrawableText::region(const double size, const double x, const double y) const
	{
		return region(TextStyle::Default(), size, Vec2{ x, y });
	}

	RectF DrawableText::region(const Anchor anchor, const double x, const double y) const
	{
		return region(anchor, Vec2{ x, y });
	}

	RectF DrawableText::region(const Anchor anchor, const Vec2 pos) const
	{
		return region(TextStyle::Default(), m_font.baseSize(), anchor, pos);
	}

	RectF DrawableText::region(const double size, const Vec2 pos) const
	{
		return region(TextStyle::Default(), size, pos);
	}

	RectF DrawableText::region(const double size, const Anchor anchor, const double x, const double y) const
	{
		return region(size, anchor, Vec2{ x, y });
	}

	RectF DrawableText::region(const double size, const Anchor anchor, const Vec2 pos) const
	{
		return region(TextStyle::Default(), size, anchor, pos);
	}

	RectF DrawableText::region(const TextStyle& textStyle, const double size, const double x, const double y) const
	{
		return region(textStyle, size, Vec2{ x, y });
	}

	RectF DrawableText::region(const TextStyle& textStyle, const double size, const Vec2 pos) const
	{
		return SIV3D_ENGINE(Font)->processDrawableText(*this, pos, size, textStyle, nullptr, false);
	}

	RectF DrawableText::region(const TextStyle& textStyle, const double size, const Anchor anchor, const double x, const double y) const
	{
		return region(textStyle, size, anchor, Vec2{ x, y });
	}

	RectF DrawableText::region(const TextStyle& textStyle, const double size, const Anchor anchor, const Vec2 pos) const
	{
		return{ anchor, pos, region(textStyle, size).size };
	}

	////////////////////////////////////////////////////////////////
	//
	//	regionBase
	//
	////////////////////////////////////////////////////////////////

	RectF DrawableText::regionBase(const double x, const double y) const
	{
		return regionBase(m_font.baseSize(), Vec2{ x, y });
	}

	RectF DrawableText::regionBase(const Vec2 pos) const
	{
		return regionBase(TextStyle::Default(), m_font.baseSize(), pos);
	}

	RectF DrawableText::regionBase(const Arg::left_<Vec2> left) const
	{
		return regionBase(TextStyle::Default(), m_font.baseSize(), left);
	}

	RectF DrawableText::regionBase(const Arg::center_<Vec2> center) const
	{
		return regionBase(TextStyle::Default(), m_font.baseSize(), center);
	}

	RectF DrawableText::regionBase(const Arg::right_<Vec2> right) const
	{
		return regionBase(TextStyle::Default(), m_font.baseSize(), right);
	}

	RectF DrawableText::regionBase(const double size, const double x, const double y) const
	{
		return regionBase(TextStyle::Default(), size, Vec2{ x, y });
	}

	RectF DrawableText::regionBase(const double size, const Vec2 pos) const
	{
		return regionBase(TextStyle::Default(), size, pos);
	}

	RectF DrawableText::regionBase(const double size, const Arg::left_<Vec2> left) const
	{
		return regionBase(TextStyle::Default(), size, left);
	}

	RectF DrawableText::regionBase(const double size, const Arg::center_<Vec2> center) const
	{
		return regionBase(TextStyle::Default(), size, center);
	}

	RectF DrawableText::regionBase(const double size, const Arg::right_<Vec2> right) const
	{
		return regionBase(TextStyle::Default(), size, right);
	}

	RectF DrawableText::regionBase(const TextStyle& textStyle, const double size, const double x, const double y) const
	{
		return regionBase(textStyle, size, Vec2{ x, y });
	}

	RectF DrawableText::regionBase(const TextStyle& textStyle, const double size, const Vec2 pos) const
	{
		return SIV3D_ENGINE(Font)->processDrawableText(*this, pos, size, textStyle, nullptr, true);
	}

	RectF DrawableText::regionBase(const TextStyle& textStyle, const double size, const Arg::left_<Vec2> left) const
	{
		if (m_readingDirection == ReadingDirection::TopToBottom)
		{
			return region(textStyle, size, Anchor::TopLeft, *left);
		}
		return regionBase(textStyle, size, *left);
	}

	RectF DrawableText::regionBase(const TextStyle& textStyle, const double size, const Arg::center_<Vec2> center) const
	{
		return regionBaseAt(textStyle, size, *center);
	}

	RectF DrawableText::regionBase(const TextStyle& textStyle, const double size, const Arg::right_<Vec2> right) const
	{
		const RectF bounds = regionBase(textStyle, size);
		return bounds.movedBy((right->x - bounds.rightX()), right->y);
	}

	////////////////////////////////////////////////////////////////
	//
	//	regionAt
	//
	////////////////////////////////////////////////////////////////

	RectF DrawableText::regionAt(const double x, const double y) const
	{
		return regionAt(TextStyle::Default(), m_font.baseSize(), Vec2{ x, y });
	}

	RectF DrawableText::regionAt(const Vec2 pos) const
	{
		return regionAt(TextStyle::Default(), m_font.baseSize(), pos);
	}

	RectF DrawableText::regionAt(const double size, const double x, const double y) const
	{
		return regionAt(TextStyle::Default(), size, Vec2{ x, y });
	}

	RectF DrawableText::regionAt(const double size, const Vec2 pos) const
	{
		return regionAt(TextStyle::Default(), size, pos);
	}

	RectF DrawableText::regionAt(const TextStyle& textStyle, const double size, const double x, const double y) const
	{
		return regionAt(textStyle, size, Vec2{ x, y });
	}

	RectF DrawableText::regionAt(const TextStyle& textStyle, const double size, const Vec2 pos) const
	{
		const RectF textRegion = region(textStyle, size);

		return textRegion.movedBy(pos - textRegion.center());
	}

	////////////////////////////////////////////////////////////////
	//
	//	regionBaseAt
	//
	////////////////////////////////////////////////////////////////

	RectF DrawableText::regionBaseAt(const double x, const double y) const
	{
		return regionBaseAt(m_font.baseSize(), Vec2{ x, y });
	}

	RectF DrawableText::regionBaseAt(const Vec2 pos) const
	{
		return regionBaseAt(TextStyle::Default(), m_font.baseSize(), pos);
	}

	RectF DrawableText::regionBaseAt(const double size, const double x, const double y) const
	{
		return regionBaseAt(TextStyle::Default(), size, Vec2{ x, y });
	}

	RectF DrawableText::regionBaseAt(const double size, const Vec2 pos) const
	{
		return regionBaseAt(TextStyle::Default(), size, pos);
	}

	RectF DrawableText::regionBaseAt(const TextStyle& textStyle, const double size, const double x, const double y) const
	{
		return regionBaseAt(textStyle, size, Vec2{ x, y });
	}

	RectF DrawableText::regionBaseAt(const TextStyle& textStyle, const double size, const Vec2 pos) const
	{
		const RectF textRegion = regionBase(textStyle, size);
		
		return textRegion.movedBy((pos.x - textRegion.center().x), pos.y);
	}

	////////////////////////////////////////////////////////////////
	//
	//	draw
	//
	////////////////////////////////////////////////////////////////

	RectF DrawableText::draw(const double x, const double y, const ColorF& color) const
	{
		return draw(TextStyle::Default(), m_font.baseSize(), Vec2{ x, y }, color);
	}

	RectF DrawableText::draw(const Vec2& pos, const ColorF& color) const
	{
		return draw(TextStyle::Default(), m_font.baseSize(), pos, color);
	}

	RectF DrawableText::draw(const Anchor anchor, const double x, const double y, const ColorF& color) const
	{
		return draw(anchor, Vec2{ x, y }, color);
	}

	RectF DrawableText::draw(const Anchor anchor, const Vec2& pos, const ColorF& color) const
	{
		return draw(TextStyle::Default(), m_font.baseSize(), anchor, pos, color);
	}

	TextDrawResult DrawableText::draw(const RectF& area, const ColorF& color) const
	{
		return draw(area, TextDrawOptions{}, color);
	}

	TextDrawResult DrawableText::draw(const RectF& area, const TextDrawOptions& options, const ColorF& color) const
	{
		const auto [layout, pos] = detail::LabelLayout::Place(*this, area, options);
		return detail::LabelLayout::Draw(layout, pos, color);
	}

	RectF DrawableText::draw(const double size, const double x, const double y, const ColorF& color) const
	{
		return draw(TextStyle::Default(), size, Vec2{ x, y }, color);
	}

	RectF DrawableText::draw(const double size, const Vec2& pos, const ColorF& color) const
	{
		return draw(TextStyle::Default(), size, pos, color);
	}

	RectF DrawableText::draw(const double size, const Anchor anchor, const double x, const double y, const ColorF& color) const
	{
		return draw(size, anchor, Vec2{ x, y }, color);
	}

	RectF DrawableText::draw(const double size, const Anchor anchor, const Vec2& pos, const ColorF& color) const
	{
		return draw(TextStyle::Default(), size, anchor, pos, color);
	}

	TextDrawResult DrawableText::draw(const double size, const RectF& area, const ColorF& color) const
	{
		return draw(area, { .size = size }, color);
	}

	RectF DrawableText::draw(const TextStyle& textStyle, const double x, const double y, const ColorF& color) const
	{
		return draw(textStyle, m_font.baseSize(), Vec2{ x, y }, color);
	}

	RectF DrawableText::draw(const TextStyle& textStyle, const Vec2& pos, const ColorF& color) const
	{
		return draw(textStyle, m_font.baseSize(), pos, color);
	}

	RectF DrawableText::draw(const TextStyle& textStyle, const Anchor anchor, const double x, const double y, const ColorF& color) const
	{
		return draw(textStyle, anchor, Vec2{ x, y }, color);
	}

	RectF DrawableText::draw(const TextStyle& textStyle, const Anchor anchor, const Vec2& pos, const ColorF& color) const
	{
		return draw(textStyle, m_font.baseSize(), anchor, pos, color);
	}

	TextDrawResult DrawableText::draw(const TextStyle& textStyle, const RectF& area, const ColorF& color) const
	{
		return draw(textStyle, area, TextDrawOptions{}, color);
	}

	TextDrawResult DrawableText::draw(const TextStyle& textStyle, const RectF& area, const TextDrawOptions& options, const ColorF& color) const
	{
		if (textStyle.type != TextStyle::Type::Default)
		{
			return draw(textStyle, area, options, TextEffect::BasicTextEffect{ color });
		}
		const auto [layout, pos] = detail::LabelLayout::Place(*this, area, options, textStyle);
		return detail::LabelLayout::Draw(layout, pos, color);
	}

	RectF DrawableText::draw(const TextStyle& textStyle, const double size, const double x, const double y, const ColorF& color) const
	{
		return draw(textStyle, size, Vec2{ x, y }, color);
	}

	RectF DrawableText::draw(const TextStyle& textStyle, const double size, const Vec2& pos, const ColorF& color) const
	{
		return draw(textStyle, size, pos, TextEffect::BasicTextEffect{ color });
	}

	RectF DrawableText::draw(const TextStyle& textStyle, const double size, const Anchor anchor, const double x, const double y, const ColorF& color) const
	{
		return draw(textStyle, size, anchor, Vec2{ x, y }, color);
	}

	RectF DrawableText::draw(const TextStyle& textStyle, const double size, const Anchor anchor, const Vec2& pos, const ColorF& color) const
	{
		return draw(textStyle, size, anchor, pos, TextEffect::BasicTextEffect{ color });
	}

	TextDrawResult DrawableText::draw(const TextStyle& textStyle, const double size, const RectF& area, const ColorF& color) const
	{
		return draw(textStyle, area, { .size = size }, color);
	}

	RectF DrawableText::draw(const double x, const double y, const ITextEffect& textEffect) const
	{
		return draw(TextStyle::Default(), m_font.baseSize(), Vec2{ x, y }, textEffect);
	}

	RectF DrawableText::draw(const Vec2& pos, const ITextEffect& textEffect) const
	{
		return draw(TextStyle::Default(), m_font.baseSize(), pos, textEffect);
	}

	RectF DrawableText::draw(const Anchor anchor, const double x, const double y, const ITextEffect& textEffect) const
	{
		return draw(anchor, Vec2{ x, y }, textEffect);
	}

	RectF DrawableText::draw(const Anchor anchor, const Vec2& pos, const ITextEffect& textEffect) const
	{
		return draw(TextStyle::Default(), m_font.baseSize(), anchor, pos, textEffect);
	}

	TextDrawResult DrawableText::draw(const RectF& area, const ITextEffect& textEffect) const
	{
		return draw(TextStyle::Default(), area, TextDrawOptions{}, textEffect);
	}

	TextDrawResult DrawableText::draw(const RectF& area, const TextDrawOptions& options, const ITextEffect& textEffect) const
	{
		return draw(TextStyle::Default(), area, options, textEffect);
	}

	RectF DrawableText::draw(const double size, const double x, const double y, const ITextEffect& textEffect) const
	{
		return draw(TextStyle::Default(), size, Vec2{ x, y }, textEffect);
	}

	RectF DrawableText::draw(const double size, const Vec2& pos, const ITextEffect& textEffect) const
	{
		return draw(TextStyle::Default(), size, pos, textEffect);
	}

	RectF DrawableText::draw(const double size, const Anchor anchor, const double x, const double y, const ITextEffect& textEffect) const
	{
		return draw(size, anchor, Vec2{ x, y }, textEffect);
	}

	RectF DrawableText::draw(const double size, const Anchor anchor, const Vec2& pos, const ITextEffect& textEffect) const
	{
		return draw(TextStyle::Default(), size, anchor, pos, textEffect);
	}

	TextDrawResult DrawableText::draw(const double size, const RectF& area, const ITextEffect& textEffect) const
	{
		return draw(TextStyle::Default(), size, area, textEffect);
	}

	RectF DrawableText::draw(const TextStyle& textStyle, const double x, const double y, const ITextEffect& textEffect) const
	{
		return draw(textStyle, m_font.baseSize(), Vec2{ x, y }, textEffect);
	}

	RectF DrawableText::draw(const TextStyle& textStyle, const Vec2& pos, const ITextEffect& textEffect) const
	{
		return draw(textStyle, m_font.baseSize(), pos, textEffect);
	}

	RectF DrawableText::draw(const TextStyle& textStyle, const Anchor anchor, const double x, const double y, const ITextEffect& textEffect) const
	{
		return draw(textStyle, anchor, Vec2{ x, y }, textEffect);
	}

	RectF DrawableText::draw(const TextStyle& textStyle, const Anchor anchor, const Vec2& pos, const ITextEffect& textEffect) const
	{
		return draw(textStyle, m_font.baseSize(), anchor, pos, textEffect);
	}

	TextDrawResult DrawableText::draw(const TextStyle& textStyle, const RectF& area, const ITextEffect& textEffect) const
	{
		return draw(textStyle, area, TextDrawOptions{}, textEffect);
	}

	TextDrawResult DrawableText::draw(const TextStyle& textStyle, const RectF& area, const TextDrawOptions& options, const ITextEffect& textEffect) const
	{
		const auto [layout, pos] = detail::LabelLayout::Place(*this, area, options, textStyle);
		if (not layout)
		{
			return{};
		}

		// 効果内で同じラベルを別の枠に再配置しても、描画中の区間と字形を保持する。
		const auto keepAlive = m_layout;
		const TextStyle style = textStyle;
		return (SIV3D_ENGINE(Font)->drawStyledText(layout, pos, style, textEffect)
			? detail::LabelLayout::Result(layout, pos) : TextDrawResult{});
	}

	RectF DrawableText::draw(const TextStyle& textStyle, const double size, const double x, const double y, const ITextEffect& textEffect) const
	{
		return draw(textStyle, size, Vec2{ x, y }, textEffect);
	}

	RectF DrawableText::draw(const TextStyle& textStyle, const double size, const Vec2& pos, const ITextEffect& textEffect) const
	{
		return SIV3D_ENGINE(Font)->processDrawableText(*this, pos, size, textStyle, &textEffect, false);
	}

	RectF DrawableText::draw(const TextStyle& textStyle, const double size, const Anchor anchor, const double x, const double y, const ITextEffect& textEffect) const
	{
		return draw(textStyle, size, anchor, Vec2{ x, y }, textEffect);
	}

	RectF DrawableText::draw(const TextStyle& textStyle, const double size, const Anchor anchor, const Vec2& pos, const ITextEffect& textEffect) const
	{
		if ((anchor == Anchor::TopLeft) && (m_readingDirection != ReadingDirection::TopToBottom))
		{
			return draw(textStyle, size, pos, textEffect);
		}

		// 縦書きの描画起点は先頭列の上端なので、原点で計測した配置領域の左上との差を補正する。
		const RectF textRegion = region(textStyle, size);
		const Vec2 topLeft = RectF{ anchor, pos, textRegion.size }.pos;
		return draw(textStyle, size, (topLeft - textRegion.pos), textEffect);
	}

	TextDrawResult DrawableText::draw(const TextStyle& textStyle, const double size, const RectF& area, const ITextEffect& textEffect) const
	{
		return draw(textStyle, area, { .size = size }, textEffect);
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawBase
	//
	////////////////////////////////////////////////////////////////

	RectF DrawableText::drawBase(const double x, const double y, const ColorF& color) const
	{
		return drawBase(TextStyle::Default(), m_font.baseSize(), Vec2{ x, y }, color);
	}

	RectF DrawableText::drawBase(const Vec2& pos, const ColorF& color) const
	{
		return drawBase(TextStyle::Default(), m_font.baseSize(), pos, color);
	}

	RectF DrawableText::drawBase(const Arg::left_<Vec2> left, const ColorF& color) const
	{
		return drawBase(TextStyle::Default(), m_font.baseSize(), left, color);
	}

	RectF DrawableText::drawBase(const Arg::center_<Vec2> center, const ColorF& color) const
	{
		return drawBase(TextStyle::Default(), m_font.baseSize(), center, color);
	}

	RectF DrawableText::drawBase(const Arg::right_<Vec2> right, const ColorF& color) const
	{
		return drawBase(TextStyle::Default(), m_font.baseSize(), right, color);
	}

	RectF DrawableText::drawBase(const double size, const double x, const double y, const ColorF& color) const
	{
		return drawBase(TextStyle::Default(), size, Vec2{ x, y }, color);
	}

	RectF DrawableText::drawBase(const double size, const Vec2& pos, const ColorF& color) const
	{
		return drawBase(TextStyle::Default(), size, pos, color);
	}

	RectF DrawableText::drawBase(const double size, const Arg::left_<Vec2> left, const ColorF& color) const
	{
		return drawBase(TextStyle::Default(), size, left, color);
	}

	RectF DrawableText::drawBase(const double size, const Arg::center_<Vec2> center, const ColorF& color) const
	{
		return drawBase(TextStyle::Default(), size, center, color);
	}

	RectF DrawableText::drawBase(const double size, const Arg::right_<Vec2> right, const ColorF& color) const
	{
		return drawBase(TextStyle::Default(), size, right, color);
	}

	RectF DrawableText::drawBase(const TextStyle& textStyle, const double x, const double y, const ColorF& color) const
	{
		return drawBase(textStyle, m_font.baseSize(), Vec2{ x, y }, color);
	}

	RectF DrawableText::drawBase(const TextStyle& textStyle, const Vec2& pos, const ColorF& color) const
	{
		return drawBase(textStyle, m_font.baseSize(), pos, color);
	}

	RectF DrawableText::drawBase(const TextStyle& textStyle, const Arg::left_<Vec2> left, const ColorF& color) const
	{
		return drawBase(textStyle, m_font.baseSize(), left, color);
	}

	RectF DrawableText::drawBase(const TextStyle& textStyle, const Arg::center_<Vec2> center, const ColorF& color) const
	{
		return drawBase(textStyle, m_font.baseSize(), center, color);
	}

	RectF DrawableText::drawBase(const TextStyle& textStyle, const Arg::right_<Vec2> right, const ColorF& color) const
	{
		return drawBase(textStyle, m_font.baseSize(), right, color);
	}

	RectF DrawableText::drawBase(const TextStyle& textStyle, const double size, const double x, const double y, const ColorF& color) const
	{
		return drawBase(textStyle, size, Vec2{ x, y }, color);
	}

	RectF DrawableText::drawBase(const TextStyle& textStyle, const double size, const Vec2& pos, const ColorF& color) const
	{
		return drawBase(textStyle, size, pos, TextEffect::BasicTextEffect{ color });
	}

	RectF DrawableText::drawBase(const TextStyle& textStyle, const double size, const Arg::left_<Vec2> left, const ColorF& color) const
	{
		return drawBase(textStyle, size, left, TextEffect::BasicTextEffect{ color });
	}

	RectF DrawableText::drawBase(const TextStyle& textStyle, const double size, const Arg::center_<Vec2> center, const ColorF& color) const
	{
		return drawBase(textStyle, size, center, TextEffect::BasicTextEffect{ color });
	}

	RectF DrawableText::drawBase(const TextStyle& textStyle, const double size, const Arg::right_<Vec2> right, const ColorF& color) const
	{
		return drawBase(textStyle, size, right, TextEffect::BasicTextEffect{ color });
	}

	RectF DrawableText::drawBase(const double x, const double y, const ITextEffect& textEffect) const
	{
		return drawBase(TextStyle::Default(), m_font.baseSize(), Vec2{ x, y }, textEffect);
	}

	RectF DrawableText::drawBase(const Vec2& pos, const ITextEffect& textEffect) const
	{
		return drawBase(TextStyle::Default(), m_font.baseSize(), pos, textEffect);
	}

	RectF DrawableText::drawBase(const Arg::left_<Vec2> left, const ITextEffect& textEffect) const
	{
		return drawBase(TextStyle::Default(), m_font.baseSize(), left, textEffect);
	}

	RectF DrawableText::drawBase(const Arg::center_<Vec2> center, const ITextEffect& textEffect) const
	{
		return drawBase(TextStyle::Default(), m_font.baseSize(), center, textEffect);
	}

	RectF DrawableText::drawBase(const Arg::right_<Vec2> right, const ITextEffect& textEffect) const
	{
		return drawBase(TextStyle::Default(), m_font.baseSize(), right, textEffect);
	}

	RectF DrawableText::drawBase(const double size, const double x, const double y, const ITextEffect& textEffect) const
	{
		return drawBase(TextStyle::Default(), size, Vec2{ x, y }, textEffect);
	}

	RectF DrawableText::drawBase(const double size, const Vec2& pos, const ITextEffect& textEffect) const
	{
		return drawBase(TextStyle::Default(), size, pos, textEffect);
	}

	RectF DrawableText::drawBase(const double size, const Arg::left_<Vec2> left, const ITextEffect& textEffect) const
	{
		return drawBase(TextStyle::Default(), size, left, textEffect);
	}

	RectF DrawableText::drawBase(const double size, const Arg::center_<Vec2> center, const ITextEffect& textEffect) const
	{
		return drawBase(TextStyle::Default(), size, center, textEffect);
	}

	RectF DrawableText::drawBase(const double size, const Arg::right_<Vec2> right, const ITextEffect& textEffect) const
	{
		return drawBase(TextStyle::Default(), size, right, textEffect);
	}

	RectF DrawableText::drawBase(const TextStyle& textStyle, const double x, const double y, const ITextEffect& textEffect) const
	{
		return drawBase(textStyle, m_font.baseSize(), Vec2{ x, y }, textEffect);
	}

	RectF DrawableText::drawBase(const TextStyle& textStyle, const Vec2& pos, const ITextEffect& textEffect) const
	{
		return drawBase(textStyle, m_font.baseSize(), pos, textEffect);
	}

	RectF DrawableText::drawBase(const TextStyle& textStyle, const Arg::left_<Vec2> left, const ITextEffect& textEffect) const
	{
		return drawBase(textStyle, m_font.baseSize(), left, textEffect);
	}

	RectF DrawableText::drawBase(const TextStyle& textStyle, const Arg::center_<Vec2> center, const ITextEffect& textEffect) const
	{
		return drawBase(textStyle, m_font.baseSize(), center, textEffect);
	}

	RectF DrawableText::drawBase(const TextStyle& textStyle, const Arg::right_<Vec2> right, const ITextEffect& textEffect) const
	{
		return drawBase(textStyle, m_font.baseSize(), right, textEffect);
	}

	RectF DrawableText::drawBase(const TextStyle& textStyle, const double size, const double x, const double y, const ITextEffect& textEffect) const
	{
		return drawBase(textStyle, size, Vec2{ x, y }, textEffect);
	}

	RectF DrawableText::drawBase(const TextStyle& textStyle, const double size, const Vec2& pos, const ITextEffect& textEffect) const
	{
		return SIV3D_ENGINE(Font)->processDrawableText(*this, pos, size, textStyle, &textEffect, true);
	}

	RectF DrawableText::drawBase(const TextStyle& textStyle, const double size, const Arg::left_<Vec2> left, const ITextEffect& textEffect) const
	{
		if (m_readingDirection == ReadingDirection::TopToBottom)
		{
			return draw(textStyle, size, Anchor::TopLeft, *left, textEffect);
		}
		return drawBase(textStyle, size, *left, textEffect);
	}

	RectF DrawableText::drawBase(const TextStyle& textStyle, const double size, const Arg::center_<Vec2> center, const ITextEffect& textEffect) const
	{
		return drawBaseAt(textStyle, size, *center, textEffect);
	}

	RectF DrawableText::drawBase(const TextStyle& textStyle, const double size, const Arg::right_<Vec2> right, const ITextEffect& textEffect) const
	{
		return drawBase(textStyle, size, right->movedBy(-regionBase(textStyle, size).rightX(), 0), textEffect);
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawAt
	//
	////////////////////////////////////////////////////////////////

	RectF DrawableText::drawAt(const double x, const double y, const ColorF& color) const
	{
		return drawAt(TextStyle::Default(), m_font.baseSize(), Vec2{ x, y }, color);
	}

	RectF DrawableText::drawAt(const Vec2& pos, const ColorF& color) const
	{
		return drawAt(TextStyle::Default(), m_font.baseSize(), pos, color);
	}

	RectF DrawableText::drawAt(const double size, const double x, const double y, const ColorF& color) const
	{
		return drawAt(TextStyle::Default(), size, Vec2{ x, y }, color);
	}

	RectF DrawableText::drawAt(const double size, const Vec2& pos, const ColorF& color) const
	{
		return drawAt(TextStyle::Default(), size, pos, color);
	}

	RectF DrawableText::drawAt(const TextStyle& textStyle, const double x, const double y, const ColorF& color) const
	{
		return drawAt(textStyle, m_font.baseSize(), Vec2{ x, y }, color);
	}

	RectF DrawableText::drawAt(const TextStyle& textStyle, const Vec2& pos, const ColorF& color) const
	{
		return drawAt(textStyle, m_font.baseSize(), pos, color);
	}

	RectF DrawableText::drawAt(const TextStyle& textStyle, const double size, const double x, const double y, const ColorF& color) const
	{
		return drawAt(textStyle, size, Vec2{ x, y }, color);
	}

	RectF DrawableText::drawAt(const TextStyle& textStyle, const double size, const Vec2& pos, const ColorF& color) const
	{
		const RectF textRegion = region(textStyle, size);

		return draw(textStyle, size, (pos - textRegion.center()), TextEffect::BasicTextEffect{ color });
	}

	RectF DrawableText::drawAt(const double x, const double y, const ITextEffect& textEffect) const
	{
		return drawAt(TextStyle::Default(), m_font.baseSize(), Vec2{ x, y }, textEffect);
	}

	RectF DrawableText::drawAt(const Vec2& pos, const ITextEffect& textEffect) const
	{
		return drawAt(TextStyle::Default(), m_font.baseSize(), pos, textEffect);
	}

	RectF DrawableText::drawAt(const double size, const double x, const double y, const ITextEffect& textEffect) const
	{
		return drawAt(TextStyle::Default(), size, Vec2{ x, y }, textEffect);
	}

	RectF DrawableText::drawAt(const double size, const Vec2& pos, const ITextEffect& textEffect) const
	{
		return drawAt(TextStyle::Default(), size, pos, textEffect);
	}

	RectF DrawableText::drawAt(const TextStyle& textStyle, const double x, const double y, const ITextEffect& textEffect) const
	{
		return drawAt(textStyle, m_font.baseSize(), Vec2{ x, y }, textEffect);
	}

	RectF DrawableText::drawAt(const TextStyle& textStyle, const Vec2& pos, const ITextEffect& textEffect) const
	{
		return drawAt(textStyle, m_font.baseSize(), pos, textEffect);
	}

	RectF DrawableText::drawAt(const TextStyle& textStyle, const double size, const double x, const double y, const ITextEffect& textEffect) const
	{
		return drawAt(textStyle, size, Vec2{ x, y }, textEffect);
	}

	RectF DrawableText::drawAt(const TextStyle& textStyle, const double size, const Vec2& pos, const ITextEffect& textEffect) const
	{
		const RectF textRegion = region(textStyle, size);

		return draw(textStyle, size, (pos - textRegion.center()), textEffect);
	}

	////////////////////////////////////////////////////////////////
	//
	//	drawBaseAt
	//
	////////////////////////////////////////////////////////////////

	RectF DrawableText::drawBaseAt(const double x, const double y, const ColorF& color) const
	{
		return drawBaseAt(TextStyle::Default(), m_font.baseSize(), Vec2{ x, y }, color);
	}

	RectF DrawableText::drawBaseAt(const Vec2& pos, const ColorF& color) const
	{
		return drawBaseAt(TextStyle::Default(), m_font.baseSize(), pos, color);
	}

	RectF DrawableText::drawBaseAt(const double size, const double x, const double y, const ColorF& color) const
	{
		return drawBaseAt(TextStyle::Default(), size, Vec2{ x, y }, color);
	}

	RectF DrawableText::drawBaseAt(const double size, const Vec2& pos, const ColorF& color) const
	{
		return drawBaseAt(TextStyle::Default(), size, pos, color);
	}

	RectF DrawableText::drawBaseAt(const TextStyle& textStyle, const double x, const double y, const ColorF& color) const
	{
		return drawBaseAt(textStyle, m_font.baseSize(), Vec2{ x, y }, color);
	}

	RectF DrawableText::drawBaseAt(const TextStyle& textStyle, const Vec2& pos, const ColorF& color) const
	{
		return drawBaseAt(textStyle, m_font.baseSize(), pos, color);
	}

	RectF DrawableText::drawBaseAt(const TextStyle& textStyle, const double size, const double x, const double y, const ColorF& color) const
	{
		return drawBaseAt(textStyle, size, Vec2{ x, y }, color);
	}

	RectF DrawableText::drawBaseAt(const TextStyle& textStyle, const double size, const Vec2& pos, const ColorF& color) const
	{
		return drawBaseAt(textStyle, size, pos, TextEffect::BasicTextEffect{ color });
	}

	RectF DrawableText::drawBaseAt(const double x, const double y, const ITextEffect& textEffect) const
	{
		return drawBaseAt(TextStyle::Default(), m_font.baseSize(), Vec2{ x, y }, textEffect);
	}

	RectF DrawableText::drawBaseAt(const Vec2& pos, const ITextEffect& textEffect) const
	{
		return drawBaseAt(TextStyle::Default(), m_font.baseSize(), pos, textEffect);
	}

	RectF DrawableText::drawBaseAt(const double size, const double x, const double y, const ITextEffect& textEffect) const
	{
		return drawBaseAt(TextStyle::Default(), size, Vec2{ x, y }, textEffect);
	}

	RectF DrawableText::drawBaseAt(const double size, const Vec2& pos, const ITextEffect& textEffect) const
	{
		return drawBaseAt(TextStyle::Default(), size, pos, textEffect);
	}

	RectF DrawableText::drawBaseAt(const TextStyle& textStyle, const double x, const double y, const ITextEffect& textEffect) const
	{
		return drawBaseAt(textStyle, m_font.baseSize(), Vec2{ x, y }, textEffect);
	}

	RectF DrawableText::drawBaseAt(const TextStyle& textStyle, const Vec2& pos, const ITextEffect& textEffect) const
	{
		return drawBaseAt(textStyle, m_font.baseSize(), pos, textEffect);
	}

	RectF DrawableText::drawBaseAt(const TextStyle& textStyle, const double size, const double x, const double y, const ITextEffect& textEffect) const
	{
		return drawBaseAt(textStyle, size, Vec2{ x, y }, textEffect);
	}

	RectF DrawableText::drawBaseAt(const TextStyle& textStyle, const double size, const Vec2& pos, const ITextEffect& textEffect) const
	{
		const RectF textRegion = regionBase(textStyle, size);

		return drawBase(textStyle, size, pos.movedBy(-textRegion.center().x, 0), textEffect);
	}

	////////////////////////////////////////////////////////////////
	//
	//	fits
	//
	////////////////////////////////////////////////////////////////

	TextLayoutResult DrawableText::fits(const RectF& area, const TextDrawOptions& options) const
	{
		const auto [layout, pos] = detail::LabelLayout::Place(*this, area, options);
		return detail::LabelLayout::Measure(layout, pos);
	}

	TextLayoutResult DrawableText::fits(const double size, const RectF& area) const
	{
		return fits(area, { .size = size });
	}

	TextLayoutResult DrawableText::fits(const TextStyle& textStyle, const RectF& area, const TextDrawOptions& options) const
	{
		const auto [layout, pos] = detail::LabelLayout::Place(*this, area, options, textStyle);
		return detail::LabelLayout::Measure(layout, pos);
	}

	TextLayoutResult DrawableText::fits(const TextStyle& textStyle, const double size, const RectF& area) const
	{
		return fits(textStyle, area, { .size = size });
	}

	namespace
	{
		template <class Shape, class Generate>
		Array<Shape> RenderGlyphShapes(const DrawableText& label, const double size, const Vec2& pos, Generate generate)
		{
			const auto& main = label.font();
			const DrawableTextLayout layout{ label, SIV3D_ENGINE(Font)->getInfo(main.id()), size, TextStyle::Default() };
			Array<Shape> shapes(Arg::reserve = label.resolvedGlyphs().size());
			layout.visit(pos, [&](const size_t, const ResolvedGlyph& resolved, const Vec2 baseline, double)
			{
				if (IsControl(label.text()[resolved.pos]))
				{
					shapes.emplace_back();
					return;
				}

				const Font& source = (resolved.fontIndex ? SIV3D_ENGINE(Font)->getFallbackFont(main.id(), resolved.fontIndex) : main);
				const double glyphScale = (resolved.fontIndex ? (size / source.baseSize()) : layout.scale());
				auto glyph = generate(source, resolved.glyphIndex);
				const Vec2 origin = (baseline + glyph.getBase(glyphScale));
				if constexpr (std::is_same_v<Shape, MultiPolygon>)
				{
					glyph.polygons.scaleFromOrigin(glyphScale).moveBy(origin);
					shapes.push_back(std::move(glyph.polygons));
				}
				else
				{
					for (auto& ring : glyph.rings)
					{
						ring.scaleFromOrigin(glyphScale).moveBy(origin);
					}
					shapes.push_back(std::move(glyph.rings));
				}
			});

			return shapes;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	renderOutlines
	//
	////////////////////////////////////////////////////////////////

	Array<Array<LineString>> DrawableText::renderOutlines(const Vec2& pos, const CloseRing closeRing) const
	{
		return renderOutlines(m_font.baseSize(), pos, closeRing);
	}

	Array<Array<LineString>> DrawableText::renderOutlines(const double fontSize, const Vec2& pos, const CloseRing closeRing) const
	{
		if (m_readingDirection == ReadingDirection::TopToBottom)
		{
			return DrawableText{ m_font, text(), m_ligatures }.renderOutlines(fontSize, pos, closeRing);
		}
		return RenderGlyphShapes<Array<LineString>>(*this, fontSize, pos, [&](const Font& source, const GlyphIndex index)
		{
			return source.generateOutlineGlyphByGlyphIndex(index, closeRing, m_readingDirection);
		});
	}

	////////////////////////////////////////////////////////////////
	//
	//	renderOutlinesAt
	//
	////////////////////////////////////////////////////////////////

	Array<Array<LineString>> DrawableText::renderOutlinesAt(const Vec2& center, const CloseRing closeRing) const
	{
		return renderOutlinesAt(m_font.baseSize(), center, closeRing);
	}

	Array<Array<LineString>> DrawableText::renderOutlinesAt(const double fontSize, const Vec2& center, const CloseRing closeRing) const
	{
		if (m_readingDirection == ReadingDirection::TopToBottom)
		{
			return DrawableText{ m_font, text(), m_ligatures }.renderOutlinesAt(fontSize, center, closeRing);
		}
		const RectF textRegion = region(fontSize);
		return renderOutlines(fontSize, (center - textRegion.center()), closeRing);
	}

	////////////////////////////////////////////////////////////////
	//
	//	renderPolygons
	//
	////////////////////////////////////////////////////////////////

	Array<MultiPolygon> DrawableText::renderPolygons(const Vec2& pos) const
	{
		return renderPolygons(m_font.baseSize(), pos);
	}

	Array<MultiPolygon> DrawableText::renderPolygons(const double fontSize, const Vec2& pos) const
	{
		if (m_readingDirection == ReadingDirection::TopToBottom)
		{
			return DrawableText{ m_font, text(), m_ligatures }.renderPolygons(fontSize, pos);
		}
		return RenderGlyphShapes<MultiPolygon>(*this, fontSize, pos, [&](const Font& source, const GlyphIndex index)
		{
			return source.generatePolygonGlyphByGlyphIndex(index, m_readingDirection);
		});
	}

	////////////////////////////////////////////////////////////////
	//
	//	renderPolygonsAt
	//
	////////////////////////////////////////////////////////////////

	Array<MultiPolygon> DrawableText::renderPolygonsAt(const Vec2& center) const
	{
		return renderPolygonsAt(m_font.baseSize(), center);
	}

	Array<MultiPolygon> DrawableText::renderPolygonsAt(const double fontSize, const Vec2& center) const
	{
		if (m_readingDirection == ReadingDirection::TopToBottom)
		{
			return DrawableText{ m_font, text(), m_ligatures }.renderPolygonsAt(fontSize, center);
		}
		const RectF textRegion = region(fontSize);
		return renderPolygons(fontSize, (center - textRegion.center()));
	}
}

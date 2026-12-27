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

# include <cmath>
# include <span>
# include <Siv3D/FloatQuad.hpp>
# include <Siv3D/FloatRect.hpp>
# include <Siv3D/GlyphContext.hpp>
# include <Siv3D/Graphics2D.hpp>
# include <Siv3D/ITextEffect.hpp>
# include <Siv3D/Line.hpp>
# include <Siv3D/Math.hpp>
# include <Siv3D/Optional.hpp>
# include <Siv3D/ScopeExit.hpp>
# include <Siv3D/ScopedCustomShader2D.hpp>
# include <Siv3D/TextLayout.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/Renderer2D/IRenderer2D.hpp>
# include "CFont.hpp"
# include "DrawableTextDrawing.hpp"
# include "GlyphCache/GlyphCacheManager.hpp"

namespace s3d
{
	namespace
	{
		// 縦書きも HarfBuzz の位置補正は横書きの字形原点を指す。縦用のベアリングを二重に加えない。
		constexpr ReadingDirection Horizontal = ReadingDirection::LeftToRight;

		// MSDF の影の半径から Line::drawShadow() のぼかし幅への換算係数。
		constexpr double ShadowBlurScale = 2.5;

		[[nodiscard]]
		Vec2 GlyphPosition(const GlyphCache& glyph, const Vec2 baseline, const double scale, const bool snap)
		{
			const Vec2 pos = (baseline + glyph.info.getBase(scale));
			return (snap ? Math::Round(pos) : pos);
		}

		// エフェクトから別の DrawableText を描く場合、シェーダの復元だけでは外側の定数は戻らない。
		thread_local const TextShaderState* ActiveMSDFDrawing = nullptr;

		// 文字送りでは末尾の区間の途中までが渡される。準備と描画に同じ字形列を使う。
		[[nodiscard]]
		std::span<const TextLineGlyph> VisibleGlyphs(const std::span<const TextLineGlyph> glyphs, const TextLineRun& run)
		{
			return glyphs.subspan(run.firstGlyph, Min(run.glyphCount, (glyphs.size() - run.firstGlyph)));
		}

		[[nodiscard]]
		ColorF RunColor(const TextLineRun& run, const ColorF& color) noexcept
		{
			return (run.color ? ColorF{ *run.color, (run.color->a * color.a) } : color);
		}

		// 線の塗りと同じ透明度で効果をフェードする。図形 API は乗算前の色を受け取る。
		[[nodiscard]]
		Float4 LineColor(const Float4& pma, const float alpha)
		{
			const auto color = ColorF{ Vec4{ pma } }.unpremultiplied();
			return color.withAlpha(color.a * alpha).toFloat4();
		}

		void SetLineEffects(TextDecorationLine& stroke, const TextStyle& style, const double size, const int32 baseSize)
		{
			using enum TextStyle::Type;
			const auto type = style.type;
			const double unit = (size * 0.01);
			stroke.rounded = ((type == RoundOutline) || (type == RoundOutlineShadow));
			if (stroke.rounded || (type == Outline) || (type == OutlineShadow))
			{
				// 太い内縁でも、元の線幅の半分か 1 px の大きい方を塗りに残す。
				const double limit = (stroke.half - Max(0.5, stroke.half * 0.5));
				stroke.inner = Clamp((style.innerThickness * unit), 0.0, limit);
				stroke.outer = Clamp((style.outerThickness * unit), 0.0, ((stroke.rounded ? 16.0 : 8.0) * size / baseSize));
				stroke.outline = LineColor(style.outlineColor, stroke.fill.w);
			}
			if ((type == Shadow) || (type == SoftShadow) || (type == OutlineShadow) || (type == RoundOutlineShadow))
			{
				stroke.shadow = LineColor(style.shadowColor, stroke.fill.w);
				stroke.offset = (Vec2{ style.shadowOffset } * unit);
				if (type == SoftShadow)
				{
					// MSDF の半径は基本サイズで最大 8 テクセル。図形のぼかし幅に換算する。
					stroke.blur = (Clamp((style.radius * unit), 0.0, (8.0 * size / baseSize)) * ShadowBlurScale);
				}
			}
		}

		// 塗りの色が変わっても影や輪郭の条件が一致すれば、両端以外に縁やぼかしを作らない。
		void VisitStrokes(const Array<TextDecorationLine>& strokes, const auto& same, const auto& draw)
		{
			for (size_t i = 0; i < strokes.size();)
			{
				const auto& stroke = strokes[i++];
				while ((i < strokes.size()) && strokes[i].joined && same(stroke, strokes[i]))
				{
					++i;
				}
				draw(stroke, strokes[i - 1].end, ((i < strokes.size()) && strokes[i].joined));
			}
		}

		// 連続する線の内側では、終端の縁取りも端の丸みも付けない。
		[[nodiscard]]
		FloatRect StrokeRect(const TextDecorationLine& s, const double end, const bool next, const bool vertical, const double spread)
		{
			// 短い線では両端の内縁を狭めて、長さも 1 px まで残す。
			const double maxInset = Max(0.0, ((end - s.begin - 1.0) * 0.5));
			const double extension = Max(spread, -maxInset);
			const double from = (s.begin - (s.joined ? 0 : extension));
			const double to = (end + (next ? 0 : extension));
			const double half = (s.half + spread);
			return (vertical ? FloatRect{ (s.center - half), from, (s.center + half), to }
				: FloatRect{ from, (s.center - half), to, (s.center + half) });
		}

		[[nodiscard]]
		std::array<float, 4> StrokeRadii(const TextDecorationLine& s, const bool next, const bool vertical)
		{
			const float r = (s.rounded ? static_cast<float>(s.outer) : 0.0f);
			const float a = (s.joined ? 0.0f : r);
			const float b = (next ? 0.0f : r);
			return (vertical ? std::array{ a, a, b, b } : std::array{ a, b, b, a });
		}

		// 丸い影も線との共通部分を抜く。移動量が 0 をまたいでも半透明の線の色を変えない。
		void DrawRoundShadow(const FloatRect& rect, const FloatRect& moved, const std::array<float, 4>& radii, const Float4& color)
		{
			auto* renderer = SIV3D_ENGINE(Renderer2D);
			FloatRect overlap{ Max(rect.left, moved.left), Max(rect.top, moved.top),
				Min(rect.right, moved.right), Min(rect.bottom, moved.bottom) };

			// 共通部分を角丸矩形で近似する。丸みが収まらない場合は直交する辺も縮める。
			// 隣の区間に接する辺は直線のままなので、縮めずに境界にそろえる。
			const bool left = ((radii[0] + radii[3]) > 0);
			const bool right = ((radii[1] + radii[2]) > 0);
			const bool top = ((radii[0] + radii[1]) > 0);
			const bool bottom = ((radii[2] + radii[3]) > 0);
			const float radius = Max(radii[0], radii[2]);
			const float dx = Max(0.0f, (radius - (overlap.bottom - overlap.top) * ((top && bottom) ? 0.5f : 1.0f)));
			const float dy = Max(0.0f, (radius - (overlap.right - overlap.left) * ((left && right) ? 0.5f : 1.0f)));
			if (radius <= (dx + dy))
			{
				renderer->addRoundRect(moved, radii, color);
				return;
			}
			overlap.left += (left ? dx : 0.0f);
			overlap.right -= (right ? dx : 0.0f);
			overlap.top += (top ? dy : 0.0f);
			overlap.bottom -= (bottom ? dy : 0.0f);
			auto inner = radii;
			for (auto& r : inner)
			{
				r = Max(0.0f, (r - (dx + dy)));
			}
			renderer->addRoundRectFrame(overlap, inner, moved, radii, color);
		}

		// 硬い影は元の矩形からはみ出す部分だけ描く。半透明の塗りの下に影を重ねない。
		void DrawSharpShadow(const FloatRect& rect, FloatRect moved, const Float4& color)
		{
			auto* renderer = SIV3D_ENGINE(Renderer2D);
			if ((moved.right <= rect.left) || (rect.right <= moved.left) || (moved.bottom <= rect.top) || (rect.bottom <= moved.top))
			{
				renderer->addRect(moved, color);
				return;
			}

			if (moved.top < rect.top)
			{
				renderer->addRect({ moved.left, moved.top, moved.right, rect.top }, color);
				moved.top = rect.top;
			}
			else if (rect.bottom < moved.bottom)
			{
				renderer->addRect({ moved.left, rect.bottom, moved.right, moved.bottom }, color);
				moved.bottom = rect.bottom;
			}
			if (moved.left < rect.left)
			{
				renderer->addRect({ moved.left, moved.top, rect.left, moved.bottom }, color);
			}
			else if (rect.right < moved.right)
			{
				renderer->addRect({ rect.right, moved.top, moved.right, moved.bottom }, color);
			}
		}

		void DrawLineShadows(const Array<TextDecorationLine>& strokes, const bool vertical)
		{
			VisitStrokes(strokes, [](const auto& a, const auto& b)
			{
				return ((a.shadow == b.shadow) && (a.offset == b.offset) && (a.blur == b.blur)
					&& (a.outer == b.outer) && (a.rounded == b.rounded));
			}, [vertical](const TextDecorationLine& s, const double end, const bool next)
			{
				if (s.shadow.w == 0)
				{
					return;
				}
				Float4 sharp = s.shadow;
				if (s.blur > 0)
				{
					// MSDF と同様、画面上の半径が 1 px に達するまでは硬い影から連続的に切り替える。
					const double t = (s.blur * SIV3D_ENGINE(Renderer2D)->getRasterScaling() / ShadowBlurScale);
					ColorF soft{ Vec4{ s.shadow } };
					if (t < 1.0)
					{
						// 影が重なる部分で合成後のアルファを保つ。両方のアルファの和を x として
						// x - t(1 - t)x² = 元のアルファ を解く。
						const double discriminant = Max(0.0, (1 - 4 * soft.a * t * (1 - t)));
						const double sum = (2 * soft.a / (1 + std::sqrt(discriminant)));
						soft.a = (sum * t);
						sharp.w = static_cast<float>(sum * (1 - t));
					}
					const Line line = (vertical ? Line{ s.center, s.begin, s.center, end } : Line{ s.begin, s.center, end, s.center });
					line.drawShadow(LineCap::Flat, (2 * s.half), s.offset, s.blur, 0, soft);
					if (1.0 <= t)
					{
						return;
					}
				}
				if (s.offset.isZero())
				{
					return;
				}
				const auto rect = StrokeRect(s, end, next, vertical, s.outer);
				const FloatRect moved{ (rect.left + s.offset.x), (rect.top + s.offset.y), (rect.right + s.offset.x), (rect.bottom + s.offset.y) };
				if (s.rounded && (s.outer > 0) && (not (s.joined && next)))
				{
					DrawRoundShadow(rect, moved, StrokeRadii(s, next, vertical), sharp);
				}
				else
				{
					DrawSharpShadow(rect, moved, sharp);
				}
			});
		}

		void DrawLineOutlines(const Array<TextDecorationLine>& strokes, const bool vertical)
		{
			VisitStrokes(strokes, [](const auto& a, const auto& b)
			{
				return ((a.outline == b.outline) && (a.inner == b.inner) && (a.outer == b.outer) && (a.rounded == b.rounded));
			}, [vertical](const TextDecorationLine& s, const double end, const bool next)
			{
				if ((s.outline.w == 0) || ((s.inner + s.outer) == 0))
				{
					return;
				}
				const auto inner = StrokeRect(s, end, next, vertical, -s.inner);
				const auto outer = StrokeRect(s, end, next, vertical, s.outer);
				SIV3D_ENGINE(Renderer2D)->addRoundRectFrame(inner, {}, outer, StrokeRadii(s, next, vertical), s.outline);
			});
		}

		void DrawLineFills(const Array<TextDecorationLine>& strokes, const bool vertical)
		{
			auto* renderer = SIV3D_ENGINE(Renderer2D);
			VisitStrokes(strokes, [](const auto& a, const auto& b)
			{
				return ((a.fill == b.fill) && (a.inner == b.inner));
			}, [=](const TextDecorationLine& s, const double end, const bool next)
			{
				renderer->addRect(StrokeRect(s, end, next, vertical, -s.inner), s.fill);
			});
		}

		// 結合記号も同じ上下端を使う。次のクラスタのペン位置には字間が入るので、末尾の字形の送りから下端を求める。
		void VisitVerticalGlyphs(const std::span<const TextLineGlyph> glyphs, const double y, const auto& draw)
		{
			for (size_t i = 0; i < glyphs.size();)
			{
				const size_t first = i++;
				while ((i < glyphs.size()) && (glyphs[i].source == glyphs[first].source))
				{
					++i;
				}
				const auto& last = glyphs[i - 1];
				const double top = (y + glyphs[first].pen.y);
				const double bottom = (y + (last.pen.y + last.advance.y));
				for (size_t j = first; j < i; ++j)
				{
					draw(j, top, bottom);
				}
			}
		}

		// Noto COLRv1 は縦原点の Y が 0。グリフ画像を送りの中央に置き、明示された位置補正は保つ。
		[[nodiscard]]
		Vec2 VerticalColorOrigin(const GlyphCache& cached, Vec2 origin, const double scale, const double top, const double bottom)
		{
			if ((origin.y == top) && (top < bottom))
			{
				origin.y += ((bottom - top) * 0.5 + (cached.info.top - cached.info.height * 0.5) * scale);
			}
			return origin;
		}

		void DrawGlyphs(const FontFaceInfo& info, const GlyphCacheManager& atlas, const std::span<const TextLineGlyph> glyphs,
			const Vec2 baseline, const double size, const ColorF& color, const bool vertical)
		{
			const double scale = (size / info.baseSize);
			const bool snap = ((info.renderingMethod == FontMethod::Bitmap) && (size == info.baseSize));
			const Float4 diffuse = (info.properties.hasColor ? ColorF{ 1.0, color.a } : color).toFloat4();
			const Texture& texture = atlas.getTexture();
			const Size atlasSize = texture.size();
			const Vec2 invSize{ (1.0 / atlasSize.x), (1.0 / atlasSize.y) };
			auto* renderer = SIV3D_ENGINE(Renderer2D);

			const auto draw = [&](const GlyphCache& cached, const Vec2 origin)
			{
				const int32 w = cached.textureRegionWidth;
				const int32 h = cached.textureRegionHeight;
				if ((w == 0) || (h == 0))
				{
					return;
				}

				const Vec2 pos = GlyphPosition(cached, origin, scale, snap);
				renderer->addTexturedQuad(texture, FloatQuad::FromRect(pos.x, pos.y, (w * scale), (h * scale)), cached.uvRect(invSize), diffuse);
			};

			if (vertical && info.properties.isCOLRv1)
			{
				VisitVerticalGlyphs(glyphs, baseline.y, [&](const size_t i, const double top, const double bottom)
				{
					const auto& glyph = glyphs[i];
					const auto& cached = atlas.get(glyph.glyphIndex, Horizontal);
					draw(cached, VerticalColorOrigin(cached, (baseline + glyph.pen + glyph.offset), scale, top, bottom));
				});
				return;
			}
			for (const auto& glyph : glyphs)
			{
				draw(atlas.get(glyph.glyphIndex, Horizontal), (baseline + glyph.pen + glyph.offset));
			}
		}
	}

	DrawableTextDrawing::DrawableTextDrawing(FontData& primary, const TextStyle& style, const double size, const ITextEffect& effect,
		const ReadingDirection direction, const int32 totalGlyphCount)
		: m_style{ style }
		, m_effect{ effect }
		, m_size{ size }
		, m_direction{ direction }
		, m_totalGlyphCount{ totalGlyphCount }
	{
		m_primary.data = &primary;
	}

	TextShaderState::~TextShaderState()
	{
		reset();
	}

	GlyphShader TextShaderState::Select(const FontFaceInfo& info, const TextStyle& style)
	{
		GlyphShader shader;
		const auto custom = (info.properties.hasColor ? TextStyle::Type::CustomColorFontShader : TextStyle::Type::CustomTextFontShader);
		if (style.type != custom)
		{
			shader.ps = &SIV3D_ENGINE(Font)->getFontShader(info.renderingMethod, style.type);
		}
		if ((info.renderingMethod == FontMethod::MSDF) && (not info.properties.hasColor) && (style.type != TextStyle::Type::Default))
		{
			shader.msdfBaseSize = info.baseSize;
		}
		return shader;
	}

	void TextShaderState::bind(const GlyphShader shader, const TextStyle& style)
	{
		if (shader.ps != m_activeShader)
		{
			if (shader.ps)
			{
				m_shader.emplace(*shader.ps);
			}
			else
			{
				m_shader.reset(); // 呼び出し側のカスタムシェーダに戻す
			}
			m_activeShader = shader.ps;
		}
		// 同じ書体・シェーダーでも区間ごとに輪郭色や影が変わる。指定は描画中のラベルまたは区間が保持する。
		if (shader.msdfBaseSize && ((shader.msdfBaseSize != m_msdfBaseSize) || (m_msdfStyle != &style)))
		{
			if (not m_msdfStyle)
			{
				m_previousMSDF = ActiveMSDFDrawing;
				ActiveMSDFDrawing = this;
			}
			m_msdfStyle = &style;
			m_msdfBaseSize = shader.msdfBaseSize;
			Graphics2D::SetMSDFParameters(style, m_msdfBaseSize);
		}
	}

	void TextShaderState::reset()
	{
		m_shader.reset();
		m_activeShader = nullptr;
		if (m_msdfStyle)
		{
			ActiveMSDFDrawing = m_previousMSDF;
			m_msdfStyle = nullptr;
			if (m_previousMSDF)
			{
				Graphics2D::SetMSDFParameters(*m_previousMSDF->m_msdfStyle, m_previousMSDF->m_msdfBaseSize);
			}
		}
	}

	bool DrawableTextDrawing::cache(const ResolvedGlyph& glyph)
	{
		// 主書体のみで描ける場合、フォールバック登録数によらず配列の確保は不要。
		if (m_fallbacks.size() < glyph.fontIndex)
		{
			const auto& fallbacks = m_primary.data->getFallbackFonts();
			if (fallbacks.size() < glyph.fontIndex)
			{
				return false;
			}
			m_fallbacks.resize(fallbacks.size());
		}

		auto& face = (glyph.fontIndex ? m_fallbacks[glyph.fontIndex - 1] : m_primary);
		if (not face.atlas)
		{
			if (glyph.fontIndex)
			{
				face.data = m_primary.data->getFallbackFonts()[glyph.fontIndex - 1].data;
			}
			face.atlas = &face.data->getGlyphCache();
		}
		return face.atlas->cache(*face.data, glyph.glyphIndex, Horizontal);
	}

	void DrawableTextDrawing::prepareFace(Face& face)
	{
		// エフェクト内で同じ書体のアトラスが拡張されても、今回の UV と対になる画像を使う。
		auto& region = face.region.emplace(face.atlas->getTexture());
		face.invSize = Vec2{ (1.0 / region.size.x), (1.0 / region.size.y) };
		const auto& info = face.data->getInfo();
		face.scale = (m_size / info.baseSize);
		face.height = (info.height() * face.scale);
		face.ascender = (info.ascender * face.scale);
		face.snap = ((info.renderingMethod == FontMethod::Bitmap) && (m_size == info.baseSize));
		face.color = info.properties.hasColor;
		face.verticalCOLRv1 = ((m_direction == ReadingDirection::TopToBottom) && info.properties.isCOLRv1);
		face.shader = TextShaderState::Select(info, m_style);
	}

	bool DrawableTextDrawing::upload()
	{
		const auto prepare = [this](Face& face)
		{
			if (not face.atlas)
			{
				return true;
			}
			if (not face.atlas->updateTexture())
			{
				return false;
			}

			prepareFace(face);
			return true;
		};

		if (not prepare(m_primary))
		{
			return false;
		}
		for (auto& face : m_fallbacks)
		{
			if (not prepare(face))
			{
				return false;
			}
		}
		return true;
	}

	void DrawableTextDrawing::draw(const ResolvedGlyph& glyph, const int32 index, const Vec2 origin, const double baselineY)
	{
		auto& face = (glyph.fontIndex ? m_fallbacks[glyph.fontIndex - 1] : m_primary);
		const double top = (baselineY - face.ascender);
		drawGlyph(face, glyph.glyphIndex, index, glyph.source(), origin, top, (top + face.height));
	}

	void DrawableTextDrawing::drawRun(const std::span<const TextLineGlyph> glyphs, const size_t first, const Vec2 baseline)
	{
		m_primary.atlas = &m_primary.data->getGlyphCache();
		prepareFace(m_primary);
		const auto draw = [&](const size_t i, const double top, const double bottom)
		{
			const auto& glyph = glyphs[i];
			drawGlyph(m_primary, glyph.glyphIndex, static_cast<int32>(first + i), glyph.source,
				(baseline + glyph.pen + glyph.offset), top, bottom);
		};
		if (m_direction == ReadingDirection::TopToBottom)
		{
			VisitVerticalGlyphs(glyphs, baseline.y, draw);
			return;
		}

		const double top = (baseline.y - m_primary.ascender);
		for (size_t i = 0; i < glyphs.size(); ++i)
		{
			draw(i, top, (top + m_primary.height));
		}
	}

	void DrawableTextDrawing::drawVertical(const ResolvedGlyph& glyph, const int32 index, const Vec2 origin,
		const double top, const double bottom)
	{
		auto& face = (glyph.fontIndex ? m_fallbacks[glyph.fontIndex - 1] : m_primary);
		drawGlyph(face, glyph.glyphIndex, index, glyph.source(), origin, top, bottom);
	}

	void DrawableTextDrawing::drawGlyph(Face& face, const GlyphIndex glyphIndex, const int32 index, const TextRange source,
		Vec2 origin, const double top, const double bottom)
	{
		m_shaders.bind(face.shader, m_style);

		const auto& cached = face.atlas->get(glyphIndex, Horizontal);
		auto& region = *face.region;
		region.uvRect = cached.uvRect(face.invSize);
		region.size = Float2{ (cached.textureRegionWidth * face.scale), (cached.textureRegionHeight * face.scale) };
		if (face.verticalCOLRv1)
		{
			origin = VerticalColorOrigin(cached, origin, face.scale, top, bottom);
		}
		const Vec2 pos = GlyphPosition(cached, origin, face.scale, face.snap);
		// 空白のように画像が空の字形もエフェクトに渡す。
		m_effect.draw(region, GlyphContext{
			.pos = pos,
			.index = index,
			.totalGlyphCount = m_totalGlyphCount,
			.top = top,
			.bottom = bottom,
			.readingDirection = m_direction,
			.isColorGlyph = face.color,
			.isEllipsis = (source.begin == source.end),
			.source = source });
	}

	bool CFont::prepareTextRuns(const std::span<const TextLineRun> runs, const std::span<const TextLineGlyph> glyphs)
	{
		DecorationLayers layers;
		return prepareTextRuns(runs, glyphs, layers);
	}

	bool CFont::prepareTextRuns(const std::span<const TextLineRun> runs, const std::span<const TextLineGlyph> glyphs, DecorationLayers& layers)
	{
		auto& fonts = m_runFonts;
		fonts.clear();
		fonts.reserve(runs.size());
		const Font* currentFont = nullptr;
		FontData* data = nullptr;
		// 同じ書体が離れた区間にも現れる。全区間の字形を揃えてからアトラスを転送する。
		for (const auto& run : runs)
		{
			layers.background |= (run.backgroundColor.a != 0);
			layers.underline |= static_cast<bool>(run.underline);
			layers.strikethrough |= static_cast<bool>(run.strikethrough);
			if (run.glyphCount == 0)
			{
				fonts.push_back({});
				continue;
			}

			if ((not currentFont) || (currentFont->id() != run.font.id()))
			{
				currentFont = &run.font;
				data = m_fonts[run.font.id()];
			}
			const auto& info = data->getInfo();
			auto& atlas = data->getGlyphCache();
			fonts.push_back({ &info, &atlas });
			for (const auto& glyph : VisibleGlyphs(glyphs, run))
			{
				if (not atlas.cache(*data, glyph.glyphIndex, Horizontal))
				{
					return false;
				}
			}
		}

		// 更新済みのアトラスは再転送されない。失敗時は行の一部だけを描画しない。
		for (const auto& font : fonts)
		{
			if (font.atlas && (not font.atlas->updateTexture()))
			{
				return false;
			}
		}

		return true;
	}

	bool CFont::drawStyledText(const TextLayout& layout, const Vec2 pos, const TextStyle& style, const ITextEffect& effect)
	{
		const auto& runs = layout.runs();
		const auto& glyphs = layout.glyphs();
		if (not prepareTextRuns(runs, glyphs))
		{
			return false;
		}

		// エフェクトから別の段落を描くと m_runFonts が更新される。各区間の書体は保持した配置から取得する。
		const auto direction = layout.readingDirection();
		for (const auto& line : layout.lines())
		{
			const Vec2 baseline = (pos + line.baseline);
			for (const auto& run : runs.subspan(line.firstRun, line.runCount))
			{
				if (not run.glyphCount)
				{
					continue;
				}
				DrawableTextDrawing drawing{ *m_fonts[run.font.id()], style, run.size, effect, direction, static_cast<int32>(glyphs.size()) };
				drawing.drawRun(glyphs.subspan(run.firstGlyph, run.glyphCount), run.firstGlyph, baseline);
			}
		}
		return true;
	}

	// 行ごとに背景と線の範囲を確定する。半透明の背景は書式の境界をまたいでまとめる。
	void CFont::drawDecorationEffects(const std::span<const TextLineRun> runs,
		const std::span<const TextLayoutLine> lines, const Vec2 pos, const ColorF& color, const bool vertical,
		const double visibleEnd, const TextStyle& baseStyle, const DecorationLayers& layers)
	{
		auto* renderer = SIV3D_ENGINE(Renderer2D);
		auto& strokes = m_decorationLines;
		strokes.clear();
		bool shadow = false, outline = false;
		const auto axis = (vertical ? &Vec2::y : &Vec2::x);
		const size_t firstRun = (lines.empty() ? 0 : lines.front().firstRun);
		for (const auto& line : lines)
		{
			if (runs.size() <= line.firstRun)
			{
				break;
			}

			const Vec2 baseline = (pos + line.baseline);
			const size_t end = Min((line.firstRun + line.runCount), runs.size());
			const auto stop = [&](const size_t i)
			{
				const auto& last = runs[i - 1];
				return (baseline.*axis + ((i == runs.size()) ? visibleEnd : (last.pen.*axis + last.advance.*axis)));
			};
			if (layers.background)
			{
				const double low = (vertical ? (baseline.x - line.descender) : (baseline.y - line.ascender));
				const double high = (vertical ? (baseline.x + line.ascender) : (baseline.y + line.descender));
				for (size_t i = line.firstRun; i < end;)
				{
					const auto& run = runs[i++];
					const Color bg = run.backgroundColor;
					if ((bg.a == 0) || (color.a == 0))
					{
						continue;
					}
					while ((i < end) && (runs[i].backgroundColor == bg))
					{
						++i;
					}
					const double begin = (baseline.*axis + run.pen.*axis);
					const double last = stop(i);
					if (begin < last)
					{
						const FloatRect rect = (vertical ? FloatRect{ low, begin, high, last } : FloatRect{ begin, low, last, high });
						renderer->addRect(rect, ColorF{ bg, ((bg.a / 255.0) * color.a) }.toFloat4());
					}
				}
			}

			const auto collect = [&](const bool underline)
			{
				bool previous = false;
				size_t start = line.firstRun;
				for (size_t i = line.firstRun; i < end; ++i)
				{
					const auto& run = runs[i];
					const auto& decoration = (underline ? run.underline : run.strikethrough);
					const double begin = (baseline.*axis + run.pen.*axis);
					const double last = stop(i + 1);
					if (last <= begin)
					{
						continue;
					}
					const auto fill = decoration.resolve(RunColor(run, color), color.a);
					if (fill.a == 0)
					{
						previous = false;
						continue;
					}

					// 下線は行にそろえ、取り消し線は各区間の文字の中央を通す。
					const double size = (underline ? (line.ascender * (vertical ? 1.5 : 1.0)) : run.size);
					const double half = Max(0.5, (size * 0.04));
					const double center = (vertical
						? (baseline.x + (underline ? (line.ascender * 0.87) : 0.0))
						: (baseline.y + (underline ? (size * 0.14) : (-size * 0.35))));
					const bool joined = (previous && (strokes.back().center == center) && (strokes.back().half == half));
					// 混植でも同じ下線の影に段差を作らず、文字送りの途中で基準を変えない。
					if (not joined)
					{
						start = i;
					}
					auto& stroke = strokes.emplace_back(begin, last, center, half, fill.toFloat4(), joined);
					const auto& style = (run.textStyle ? *run.textStyle : baseStyle);
					if (style.type != TextStyle::Type::Default)
					{
						const auto* info = m_runFonts[start - firstRun].info;
						SetLineEffects(stroke, style, runs[start].size, (info ? info->baseSize : runs[start].font.baseSize()));
						shadow |= (stroke.shadow.w != 0);
						outline |= (stroke.outline.w != 0);
					}
					previous = true;
				}
			};
			if (layers.underline)
			{
				collect(true);
			}
			if (layers.strikethrough)
			{
				collect(false);
			}
		}
		if (shadow)
		{
			DrawLineShadows(strokes, vertical);
		}
		if (outline)
		{
			DrawLineOutlines(strokes, vertical);
		}
	}

	bool CFont::drawTextLines(const std::span<const TextLineRun> allRuns, const std::span<const TextLineGlyph> allGlyphs,
		const std::span<const TextLayoutLine> lines, const Vec2 pos, const ColorF& color, const TextLineDrawOptions& options)
	{
		// Print は画面に残った行だけを渡す。区間と字形の添字は元の段落のまま参照する。
		const size_t firstRun = (lines.empty() ? 0 : lines.front().firstRun);
		const auto runs = allRuns.subspan(firstRun);
		const auto glyphs = allGlyphs.first(Min(options.visibleGlyphCount, allGlyphs.size()));
		DecorationLayers layers;
		if (not prepareTextRuns(runs, glyphs, layers))
		{
			return false;
		}

		const bool vertical = (options.direction == ReadingDirection::TopToBottom);
		Optional<PixelShader> previousPS;
		const ScopeExit restore{ [&]
		{
			if (previousPS)
			{
				Graphics2D::Internal::SetCustomPixelShader(previousPS);
			}
		} };
		static constexpr TextStyle DefaultStyle{};
		const auto& baseStyle = (options.style ? *options.style : DefaultStyle);
		const bool hasLines = (layers.underline || layers.strikethrough);
		if (layers.background || hasLines)
		{
			// 背景と線は標準の図形シェーダーを使う。
			previousPS = Graphics2D::GetCustomPixelShader();
			if (previousPS)
			{
				Graphics2D::Internal::SetCustomPixelShader(none);
			}
			// 最後の区間内で止まるときは、縦書きでも字間を含む次のクラスタの位置まで塗る。
			const auto& last = runs.back();
			const auto end = ((glyphs.size() < (last.firstGlyph + last.glyphCount))
				? allGlyphs[glyphs.size()].pen : (last.pen + last.advance));
			drawDecorationEffects(allRuns, lines, pos, color, vertical, (vertical ? end.y : end.x), baseStyle, layers);
		}

		TextShaderState shaders;
		Vec2 baseline = pos;
		size_t nextLine = 0;
		for (size_t i = 0; i < runs.size(); ++i)
		{
			// 空行が続く場合は同じ firstRun の最後の行が描画対象。
			while ((nextLine < lines.size()) && (lines[nextLine].firstRun == (firstRun + i)))
			{
				baseline = (pos + lines[nextLine++].baseline);
			}
			const auto& run = runs[i];
			const auto& font = m_runFonts[i];
			if ((not font.info) && (not run.icon))
			{
				continue;
			}

			const auto& style = (run.textStyle ? *run.textStyle : baseStyle);
			GlyphShader shader;
			if (font.info && (style.type != TextStyle::Type::Default))
			{
				shader = TextShaderState::Select(*font.info, style);
				// 装飾用に解除していた呼び出し側のシェーダーは、指定した種類の文字だけに適用する。
				if ((not shader.ps) && previousPS)
				{
					shader.ps = &*previousPS;
				}
			}
			else
			{
				const FontMethod method = (font.info ? font.info->renderingMethod : FontMethod::Bitmap);
				shader.ps = ((options.msdfShader && (method == FontMethod::MSDF)) ? options.msdfShader
					: &m_shader->getFontShader(method, TextStyle::Type::Default));
			}
			shaders.bind(shader, style);

			// RGB は区間の指定を優先し、描画時のアルファで本文と強調部分を一緒にフェードする。
			const ColorF runColor = RunColor(run, color);
			if (run.icon)
			{
				Vec2 origin = (baseline + run.pen);
				if (vertical)
				{
					// 字間を除いた送りの中央に、横書き用のベースライン設定によらず置く。
					origin.y += (run.icon.verticalAdvance(run.size) * 0.5);
					origin -= run.icon.regionBase(run.size).center();
				}
				run.icon.drawBase(run.size, origin, runColor);
			}
			else
			{
				DrawGlyphs(*font.info, *font.atlas, VisibleGlyphs(glyphs, run), baseline, run.size, runColor, vertical);
			}
		}

		shaders.reset();
		if (hasLines)
		{
			DrawLineFills(m_decorationLines, vertical);
		}
		return true;
	}
}

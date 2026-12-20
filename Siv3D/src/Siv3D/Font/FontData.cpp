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

# include <algorithm>
# include <array>
# include <limits>
# include "FontData.hpp"
# include "FontUtility.hpp"
# include <Siv3D/Font/IFont.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/Unicode/TextBoundaryData.hpp>
# include "GlyphRenderer/BitmapGlyphRenderer.hpp"
# include "GlyphRenderer/MSDFGlyphRenderer.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	FontData::FontData(Null)
	{
		m_face = std::make_unique<FontFace>();

		m_initialized = true;
	}

	FontData::FontData(const FontMethod fontMethod, const int32 baseSize, const FilePathView path, const FontOptions& options)
		: m_source{ std::in_place_type<ReadOnlyMemoryMappedFile>, path }
	{
		const auto mapped = std::get<ReadOnlyMemoryMappedFile>(m_source).mapAll();
		init(mapped.asSpan(), fontMethod, baseSize, options);
	}

	FontData::FontData(const FontMethod fontMethod, const int32 baseSize, std::unique_ptr<IReader> reader, const FontOptions& options)
		: m_source{ std::in_place_type<Blob>, std::move(reader) }
	{
		init(std::get<Blob>(m_source).subspan(0), fontMethod, baseSize, options);
	}

	////////////////////////////////////////////////////////////////
	//
	//	init
	//
	////////////////////////////////////////////////////////////////

	void FontData::init(const std::span<const Byte> memory, const FontMethod fontMethod, const int32 baseSize, const FontOptions& options)
	{
		if (memory.empty())
		{
			return;
		}

		FT_Face baseFace = nullptr;

		if (not SIV3D_ENGINE(Font)->newFace(memory.data(), memory.size_bytes(), options.faceIndex, baseFace))
		{
			return;
		}

		m_face = std::make_unique<FontFace>();

		if (not m_face->init(memory, baseFace, fontMethod, baseSize, options))
		{
			return;
		}

		if (m_face->getInfo().renderingMethod == FontMethod::MSDF)
		{
			m_glyphCache.setBufferThickness(2);
		}
		m_initialized = true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	FontData::~FontData() = default;

	////////////////////////////////////////////////////////////////
	//
	//	isInitialized
	//
	////////////////////////////////////////////////////////////////

	bool FontData::isInitialized() const noexcept
	{
		return m_initialized;
	}

	////////////////////////////////////////////////////////////////
	//
	//	toString
	//
	////////////////////////////////////////////////////////////////

	String FontData::toString() const
	{
		const auto& info = m_face->getInfo();
		return U"({0}, {1}, baseSize = {2}, bold = {3}, italic = {4}, preferEmbeddedBitmap = {5})"_fmt(info.properties.postscriptName, info.renderingMethod, info.baseSize, info.options.bold, info.options.italic, info.options.preferEmbeddedBitmap);
	}

	////////////////////////////////////////////////////////////////
	//
	//	addFallbackFont
	//
	////////////////////////////////////////////////////////////////

	void FontData::addFallbackFont(const Font::IDType handleID, FontData& font)
	{
		m_fallbackFonts.push_back({ handleID, &font });
		m_period.reset();
	}

	////////////////////////////////////////////////////////////////
	//
	//	getFallbackFonts
	//
	////////////////////////////////////////////////////////////////

	const Array<FontData::FallbackFont>& FontData::getFallbackFonts() const noexcept
	{
		return m_fallbackFonts;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getFallbackFontID
	//
	////////////////////////////////////////////////////////////////

	Font::IDType FontData::getFallbackFontID(const size_t index) const noexcept
	{
		return m_fallbackFonts[index].id;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getFace
	//
	////////////////////////////////////////////////////////////////

	::FT_Face FontData::getFace() noexcept
	{
		return m_face->getFace();
	}

	////////////////////////////////////////////////////////////////
	//
	//	getInfo
	//
	////////////////////////////////////////////////////////////////

	const FontFaceInfo& FontData::getInfo() const noexcept
	{
		return m_face->getInfo();
	}

	////////////////////////////////////////////////////////////////
	//
	//	setTabSize
	//
	////////////////////////////////////////////////////////////////

	void FontData::setTabSize(const int32 tabSize) noexcept
	{
		m_face->setTabSize(tabSize);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getGlyphIndex
	//
	////////////////////////////////////////////////////////////////

	GlyphIndex FontData::getGlyphIndex(const char32 codePoint)
	{
		return m_face->getGlyphIndex(codePoint);
	}

	GlyphIndex FontData::getGlyphIndex(const StringView ch, const ReadingDirection readingDirection)
	{
		return m_face->getGlyphIndex(ch, readingDirection);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getGlyphNameByGlyphIndex
	//
	////////////////////////////////////////////////////////////////

	String FontData::getGlyphNameByGlyphIndex(const GlyphIndex glyphIndex)
	{
		return m_face->getGlyphNameByGlyphIndex(glyphIndex);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getXAdvanceByGlyphIndex
	//
	////////////////////////////////////////////////////////////////

	double FontData::getXAdvanceByGlyphIndex(const GlyphIndex glyphIndex)
	{
		return m_face->getXAdvanceByGlyphIndex(glyphIndex, getInfo().hinting).value_or(0.0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getYAdvanceByGlyphIndex
	//
	////////////////////////////////////////////////////////////////

	double FontData::getYAdvanceByGlyphIndex(const GlyphIndex glyphIndex)
	{
		return m_face->getYAdvanceByGlyphIndex(glyphIndex).value_or(0.0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getYAdvance
	//
	////////////////////////////////////////////////////////////////

	double FontData::getYAdvance(const StringView ch)
	{
		return m_face->getYAdvance(ch);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getResolvedGlyphs
	//
	////////////////////////////////////////////////////////////////

	namespace
	{
		struct GlyphCluster
		{
			size_t end;
			bool missing;
		};

		// 基底文字を出力する前に、同じクラスタの結合文字も確認する。
		[[nodiscard]]
		GlyphCluster ReadCluster(const HarfBuzzGlyphs glyphs, const size_t first)
		{
			size_t end = (first + 1);
			bool missing = (glyphs[first].codepoint == GlyphIndexNotdef);
			while ((end < glyphs.size()) && (glyphs[end].cluster == glyphs[first].cluster))
			{
				missing |= (glyphs[end].codepoint == GlyphIndexNotdef);
				++end;
			}
			return{ end, missing };
		}

		// 代替先で合字の数が変わっても、主書体のクラスタ境界でのみ範囲を分割する。
		// 欠字の前後はまとめて再処理し、描画順に取り出せるよう終端を逆順で積む。
		[[nodiscard]]
		bool SplitFallbackRun(const HarfBuzzGlyphs primary, const size_t first, const size_t last,
			const HarfBuzzGlyphs glyphs, const bool rtl, Array<size_t>& pending)
		{
			const size_t base = pending.size();
			size_t g = 0;
			bool previousMissing = false;
			for (size_t i = first; i < last;)
			{
				const size_t next = ReadCluster(primary, i).end;
				bool missing = false;
				while ((g < glyphs.size()) && (rtl ? (primary[i].cluster <= glyphs[g].cluster)
					: ((next == last) || (glyphs[g].cluster < primary[next].cluster))))
				{
					missing |= (glyphs[g].codepoint == GlyphIndexNotdef);
					++g;
				}
				if ((i != first) && (previousMissing != missing))
				{
					pending.push_back(i);
				}
				previousMissing = missing;
				i = next;
			}

			if (pending.size() == base)
			{
				return false;
			}
			pending.push_back(last);
			std::reverse(pending.begin() + base, pending.end());
			return true;
		}

		// HarfBuzz の既定のクラスタ順は RTL のときだけ降順。上限は原文順で次のクラスタの先頭。
		[[nodiscard]]
		uint32 ClusterRangeEnd(const HarfBuzzGlyphs glyphs, const size_t first, const size_t last, const bool rtl, const uint32 runEnd)
		{
			return rtl ? (first ? glyphs[first - 1].cluster : runEnd)
				: ((last < glyphs.size()) ? glyphs[last].cluster : runEnd);
		}

		// 主書体と代替書体のバッファは独立。採用した区間は次の shape で上書きされる前に append で消費する。
		bool ResolveClusters(const HarfBuzzGlyphs primary, const size_t first, const size_t limit, const uint32 runEnd, const bool rtl,
			const Array<FontData::FallbackFont>& fallbacks, const auto& shape, const auto& append, const bool followsPart = false)
		{
			Array<size_t> pending;
			for (size_t i = first; i < limit;)
			{
				size_t last;
				if (pending.isEmpty())
				{
					// 正常な区間と連続する欠字をそれぞれまとめ、代替先により結果が混在するときだけ分割する。
					const auto cluster = ReadCluster(primary, i);
					last = cluster.end;
					while (last < limit)
					{
						const auto next = ReadCluster(primary, last);
						if (next.missing != cluster.missing)
						{
							break;
						}
						last = next.end;
					}
					if (not cluster.missing)
					{
						append(primary, i, last, 0, runEnd);
						i = last;
						continue;
					}
				}
				else
				{
					last = pending.back();
					pending.pop_back();
				}

				const uint32 begin = primary[rtl ? (last - 1) : i].cluster;
				const uint32 end = ClusterRangeEnd(primary, i, last, rtl, runEnd);
				uint32 fontIndex = 0;
				bool usePrimary = true;
				for (const auto& fallback : fallbacks)
				{
					++fontIndex;
					HarfBuzzGlyphs glyphs;
					if (not shape(*fallback.data, begin, end, glyphs))
					{
						return false;
					}
					if (glyphs.empty())
					{
						continue;
					}

					const auto missing = [](const auto& glyph) { return (glyph.codepoint == GlyphIndexNotdef); };
					if (std::none_of(glyphs.begin(), glyphs.end(), missing))
					{
						// 合字の直後から形成し直した場合も、元の境界での分割フラグを維持する。
						const bool unsafeBegin = (followsPart && (last == limit)
							&& ((hb_glyph_info_get_glyph_flags(&primary[last - 1]) & HB_GLYPH_FLAG_UNSAFE_TO_BREAK) != 0));
						append(glyphs, 0, glyphs.size(), fontIndex, end, unsafeBegin);
						i = last;
						usePrimary = false;
						break;
					}

					// 一部だけ描ける候補を後続の書体で上書きせず、範囲ごとに登録順を再評価する。
					if ((primary[i].cluster != primary[last - 1].cluster)
						&& (not std::all_of(glyphs.begin(), glyphs.end(), missing))
						&& SplitFallbackRun(primary, i, last, glyphs, rtl, pending))
					{
						usePrimary = false;
						break;
					}
				}

				if (usePrimary)
				{
					append(primary, i, last, 0, runEnd);
					i = last;
				}
			}
			return true;
		}

		// RTL の出力を左から走査する。原文で先行する文字は右側にあり、左へ接続できる必要がある。
		// 欠字によって主書体で接続が切れると、HarfBuzz の分割フラグだけでは連結範囲を復元できない。
		[[nodiscard]]
		GlyphCluster ReadJoiningGroup(const StringView text, const HarfBuzzGlyphs primary, const size_t first, const uint32 runEnd)
		{
			using TextBoundaryData::GetJoiningType;
			using TextBoundaryData::JoiningType;

			auto group = ReadCluster(primary, first);
			uint32 begin = primary[first].cluster;
			uint32 end = (first ? primary[first - 1].cluster : runEnd);
			while (group.end < primary.size())
			{
				// クラスタ内の先頭の基底文字と、原文でその直前の基底文字を調べる。
				uint32 current = begin;
				while ((current < end) && (GetJoiningType(text[current]) == JoiningType::Transparent))
				{
					++current;
				}
				if (current == end)
				{
					break;
				}
				const auto left = GetJoiningType(text[current]);
				if ((left != JoiningType::Right) && (left != JoiningType::Dual) && (left != JoiningType::Causing))
				{
					break;
				}

				uint32 previous = begin;
				while ((primary.back().cluster < previous) && (GetJoiningType(text[previous - 1]) == JoiningType::Transparent))
				{
					--previous;
				}
				if (previous == primary.back().cluster)
				{
					break;
				}
				const auto right = GetJoiningType(text[previous - 1]);
				if ((right != JoiningType::Left) && (right != JoiningType::Dual) && (right != JoiningType::Causing))
				{
					break;
				}

				// 透過文字が独立したクラスタでもまとめて取り込む。合字の途中では切らない。
				do
				{
					end = begin;
					begin = primary[group.end].cluster;
					const auto next = ReadCluster(primary, group.end);
					group.missing |= next.missing;
					group.end = next.end;
				} while (previous <= begin);
			}
			return group;
		}

		// アラビア文字の代替だけを対象に、同じ形成区間の中で直近の結果を使い回す。
		// 空白で接続が切れるまでの両側の文脈を含めて比較し、語全体と語中の再試行を区別する。
		class JoiningCache
		{
		public:

			static constexpr uint32 MaxLength = 8;

			bool shape(const StringView text, FontData& font, const uint32 begin, const uint32 end,
				const auto& form, HarfBuzzGlyphs& glyphs, HarfBuzzPositions* positions)
			{
				// 異なる語が続くときは検索と複製を抑える。途中で反復が始まれば再び利用できる。
				if ((m_attempts++ % 128) >= 16)
				{
					return form(font, begin, end, glyphs);
				}

				uint32 first = begin, last = end;
				while (first && (text[first - 1] != U' ') && ((last - first) < MaxLength))
				{
					--first;
				}
				while ((last < text.size()) && (text[last] != U' ') && ((last - first) < MaxLength))
				{
					++last;
				}
				if ((not first) || (last == text.size()) || (MaxLength < (last - first))
					|| (text[first - 1] != U' ') || (text[last] != U' '))
				{
					return form(font, begin, end, glyphs);
				}

				const StringView word = text.substr(first, (last - first));
				for (size_t i = 0; i < m_count; ++i)
				{
					auto& item = m_items[i];
					if ((item.font != &font) || (item.offset != (begin - first))
						|| (item.length != (end - begin)) || (item.word != word))
					{
						continue;
					}
					m_attempts = 0;
					for (size_t j = 0; j < item.count; ++j)
					{
						auto& cluster = item.glyphs[j].cluster;
						cluster = (begin + (cluster - item.begin));
					}
					item.begin = begin;
					glyphs = { item.glyphs.data(), item.count };
					if (positions)
					{
						*positions = { item.positions.data(), item.count };
					}
					return true;
				}

				if (not form(font, begin, end, glyphs))
				{
					return false;
				}
				// 欠字も含めて保存する。借りた HarfBuzz のバッファは次の形成で上書きされる。
				if ((not glyphs.empty()) && (glyphs.size() <= MaxLength))
				{
					auto& item = m_items[m_next];
					item.font = &font;
					item.word = word;
					item.offset = (begin - first);
					item.length = (end - begin);
					item.begin = begin;
					item.count = glyphs.size();
					std::copy(glyphs.begin(), glyphs.end(), item.glyphs.begin());
					if (positions)
					{
						std::copy(positions->begin(), positions->end(), item.positions.begin());
					}
					m_next = ((m_next + 1) % m_items.size());
					m_count = Min((m_count + 1), m_items.size());
				}
				return true;
			}

		private:

			struct Entry
			{
				const FontData* font;
				StringView word;
				uint32 offset, length, begin;
				size_t count;
				std::array<hb_glyph_info_t, MaxLength> glyphs;
				std::array<hb_glyph_position_t, MaxLength> positions;
			};

			std::array<Entry, 8> m_items;
			size_t m_attempts = 0;
			size_t m_count = 0;
			size_t m_next = 0;
		};

		// RTL の代替クラスタに収まる主書体の字形を調べる。両書体のクラスタ数は異なることがある。
		[[nodiscard]]
		GlyphCluster ReadPrimaryRange(const HarfBuzzGlyphs primary, const size_t first, const size_t last, const uint32 begin)
		{
			size_t p = first;
			bool missing = false;
			while ((p < last) && (begin <= primary[p].cluster))
			{
				missing |= (primary[p++].codepoint == GlyphIndexNotdef);
			}
			return{ p, missing };
		}

		// 代替先が 1 書体で、主書体のクラスタを分断せずにすべての欠字を補える場合。
		// 先に両端と欠字を確認してから同じ順に出力し、字形列の退避や部分ごとの再形成を省く。
		bool ResolveJoiningPair(const HarfBuzzGlyphs primary, const size_t first, const size_t last, const uint32 runEnd,
			const HarfBuzzGlyphs candidate, const uint32 end, const auto& append)
		{
			const auto walk = [&](const bool emit)
			{
				size_t p = first;
				for (size_t i = 0; i < candidate.size();)
				{
					const auto cluster = ReadCluster(candidate, i);
					const uint32 begin = candidate[i].cluster;
					const auto source = ReadPrimaryRange(primary, p, last, begin);
					if ((p == source.end) || (primary[source.end - 1].cluster != begin) || (source.missing && cluster.missing))
					{
						return false;
					}
					// 連結の手前まで欠字が続くときは、外側の基底文字と結合記号を一緒に再形成する。
					if (source.missing && (source.end == last) && (last < primary.size()) && ReadCluster(primary, last).missing)
					{
						return false;
					}
					if (emit)
					{
						if (source.missing)
						{
							append(candidate, i, cluster.end, 1, end);
						}
						else
						{
							append(primary, p, source.end, 0, runEnd);
						}
					}
					p = source.end;
					i = cluster.end;
				}
				return (p == last);
			};
			return (walk(false) && walk(true));
		}

		// 連結全体を描けない候補でも、合字とその隣の文字の位置調整は残す。
		// 主書体の字形を添字として、クラスタごとに最初の候補を記録する。
		struct JoiningParts
		{
			struct Part
			{
				uint32 begin, end;
				uint32 fontIndex;
				bool merged;
			};

			struct Candidate
			{
				const FontData* owner;
				HarfBuzzGlyphs glyphs;
				HarfBuzzPositions positions;
				Array<hb_glyph_info_t> savedGlyphs;
				Array<hb_glyph_position_t> savedPositions;

				void save()
				{
					savedGlyphs.assign(glyphs.begin(), glyphs.end());
					savedPositions.assign(positions.begin(), positions.end());
					glyphs = savedGlyphs;
					positions = savedPositions;
					owner = nullptr;
				}
			};

			Array<Part> parts;
			Array<Candidate> candidates;
			size_t count = 0;

			void clear()
			{
				parts.clear();
				count = 0;
			}

			// 書体ごとに独立したバッファを借りる。同じ書体を再度使う場合だけ先に退避する。
			void beforeShape(const FontData& font)
			{
				for (size_t i = 0; i < count; ++i)
				{
					if (candidates[i].owner == &font)
					{
						candidates[i].save();
					}
				}
			}

			void collect(const HarfBuzzGlyphs primary, const size_t first, const size_t last, const uint32 runEnd,
				const HarfBuzzGlyphs candidate, const HarfBuzzPositions* pos, const FontData& font)
			{
				if (count == candidates.size())
				{
					candidates.emplace_back();
				}
				auto& face = candidates[count++];
				face.owner = &font;
				face.glyphs = candidate;
				face.positions = (pos ? *pos : HarfBuzzPositions{});
				// 短い語のキャッシュは別の書体の形成でも入れ替わる。
				if (candidate.size() <= JoiningCache::MaxLength)
				{
					face.save();
				}
				const uint32 fontIndex = static_cast<uint32>(count);
				size_t p = first;
				for (size_t i = 0; i < candidate.size();)
				{
					const size_t g = i;
					const auto cluster = ReadCluster(candidate, g);
					i = cluster.end;
					if (cluster.missing)
					{
						continue;
					}

					// RTL の両方の字形列を同じ向きにたどる。主クラスタを途中で切らない。
					const uint32 begin = candidate[g].cluster;
					const uint32 end = (g ? candidate[g - 1].cluster : runEnd);
					while ((p < last) && (end <= primary[p].cluster))
					{
						++p;
					}
					if ((p == last) || (primary[p].cluster < begin) || ((p == first ? runEnd : primary[p - 1].cluster) != end))
					{
						continue;
					}
					const size_t start = p;
					const auto source = ReadPrimaryRange(primary, p, last, begin);
					p = source.end;
					if ((not source.missing) || (primary[p - 1].cluster != begin))
					{
						continue;
					}

					// 連結の外まで欠字が続くときは、手前の基底文字と結合記号を一緒に再形成する。
					const bool merged = (primary[start].cluster != begin);
					if ((not merged) && (p == last) && (last < primary.size()) && ReadCluster(primary, last).missing)
					{
						continue;
					}

					// 複数クラスタをまとめた候補は、先に見つけた単独の文字より優先する。
					if (parts.isEmpty())
					{
						parts.resize(last - first);
					}
					const auto slots = parts.subspan((start - first), (p - start));
					if (merged ? std::any_of(slots.begin(), slots.end(), [](const Part& part) { return part.merged; })
						: (slots.front().fontIndex != 0))
					{
						continue;
					}

					std::fill(slots.begin(), slots.end(), Part{ static_cast<uint32>(g), static_cast<uint32>(i), fontIndex, merged });
				}
			}

			// 同じ書体で隣り合う採用区間は、合字とその前後の GPOS を含めてまとめて使う。
			// 隣の合字だけが別の書体になった場合は、採用しなかった合字との位置調整を持ち込まない。
			bool emit(const size_t first, const uint32 runEnd, size_t& pending, HarfBuzzPositions* positions,
				const auto& resolve, const auto& append) const
			{
				for (size_t i = 0; i < parts.size();)
				{
					if (not parts[i].fontIndex)
					{
						++i;
						continue;
					}
					const size_t start = i;
					auto part = parts[i++];
					while ((i < parts.size()) && (parts[i].fontIndex == part.fontIndex)
						&& (parts[i].begin <= part.end))
					{
						part.end = parts[i].end;
						part.merged |= parts[i].merged;
						++i;
					}
					if ((not part.merged) && ((start && parts[start - 1].merged) || ((i < parts.size()) && parts[i].merged)))
					{
						continue;
					}
					const size_t index = (first + start);
					if ((pending < index) && (not resolve(pending, index, true)))
					{
						return false;
					}
					const auto& face = candidates[part.fontIndex - 1];
					if (positions)
					{
						*positions = face.positions;
					}
					append(face.glyphs, part.begin, part.end, part.fontIndex, runEnd);
					pending = (first + i);
				}
				return true;
			}
		};

		bool ResolveFallbacks(const StringView text, const HarfBuzzGlyphs primary, const uint32 runEnd, const bool rtl,
			const Array<FontData::FallbackFont>& fallbacks, const auto& form, const auto& append,
			const hb_script_t script, HarfBuzzPositions* positions)
		{
			if (not rtl)
			{
				return ResolveClusters(primary, 0, primary.size(), runEnd, false, fallbacks, form, append);
			}

			const auto missing = [](const auto& glyph) { return (glyph.codepoint == GlyphIndexNotdef); };
			if (std::none_of(primary.begin(), primary.end(), missing))
			{
				append(primary, 0, primary.size(), 0, runEnd);
				return true;
			}

			JoiningCache cache;
			JoiningParts joined;
			const auto shape = [&](FontData& font, const uint32 begin, const uint32 end, HarfBuzzGlyphs& glyphs)
			{
				joined.beforeShape(font);
				return ((script == HB_SCRIPT_ARABIC) ? cache.shape(text, font, begin, end, form, glyphs, positions)
					: form(font, begin, end, glyphs));
			};
			const auto resolve = [&](const size_t first, const size_t limit, const bool followsPart = false)
			{
				return ResolveClusters(primary, first, limit, runEnd, true, fallbacks, shape, append, followsPart);
			};

			// 連結全体を描ける最初の書体を優先する。見つからない場合だけ部分的な合字を使う。
			size_t pending = 0;
			for (size_t i = 0; i < primary.size();)
			{
				const auto group = ReadJoiningGroup(text, primary, i, runEnd);
				const uint32 begin = primary[group.end - 1].cluster;
				if (group.missing && (begin != primary[i].cluster))
				{
					if (not resolve(pending, i))
					{
						return false;
					}
					pending = i;
					const uint32 end = (i ? primary[i - 1].cluster : runEnd);
					uint32 fontIndex = 0;
					for (const auto& fallback : fallbacks)
					{
						++fontIndex;
						HarfBuzzGlyphs glyphs;
						if (not shape(*fallback.data, begin, end, glyphs))
						{
							return false;
						}
						if ((not glyphs.empty()) && std::none_of(glyphs.begin(), glyphs.end(), missing))
						{
							append(glyphs, 0, glyphs.size(), fontIndex, end);
							pending = group.end;
							break;
						}
						if ((fallbacks.size() == 1) && ResolveJoiningPair(primary, i, group.end, runEnd, glyphs, end, append))
						{
							pending = group.end;
							break;
						}
						joined.collect(primary, i, group.end, end, glyphs, positions, *fallback.data);
					}
					if ((pending == i) && (not joined.emit(i, end, pending, positions, resolve, append)))
					{
						return false;
					}
					joined.clear();
				}
				i = group.end;
			}
			return resolve(pending, primary.size());
		}
	}

	Array<ResolvedGlyph> FontData::getResolvedGlyphs(const StringView s, const ReadingDirection readingDirection, const EnableFontFallback enableFontFallback, const EnableLigatures enableLigatures)
	{
		const auto primary = m_face->getHarfBuzzGlyphInfo(s, enableLigatures, readingDirection);
		if ((not enableFontFallback) || m_fallbackFonts.isEmpty())
		{
			Array<ResolvedGlyph> result(primary.size());
			for (size_t i = 0; i < primary.size(); ++i)
			{
				result[i] = { 0, primary[i].codepoint, primary[i].cluster };
			}
			return result;
		}

		Array<ResolvedGlyph> result(Arg::reserve = primary.size());
		const auto shape = [&](FontData& fallback, const uint32 begin, const uint32 end, HarfBuzzGlyphs& glyphs)
		{
			glyphs = fallback.m_face->getHarfBuzzGlyphInfo(s, enableLigatures, readingDirection, begin, static_cast<int32>(end - begin));
			return true;
		};
		const auto append = [&](const HarfBuzzGlyphs glyphs, const size_t first, const size_t last, const uint32 fontIndex, uint32, bool = false)
		{
			for (const auto& glyph : glyphs.subspan(first, last - first))
			{
				result.push_back({ fontIndex, glyph.codepoint, glyph.cluster });
			}
		};
		ResolveFallbacks(s, primary, static_cast<uint32>(s.size()), (readingDirection == ReadingDirection::RightToLeft),
			m_fallbackFonts, shape, append, HB_SCRIPT_ARABIC, nullptr);
		return result;
	}

	////////////////////////////////////////////////////////////////
	//
	//	shapeRun
	//
	////////////////////////////////////////////////////////////////

	bool FontData::shapeRun(const StringView text, const TextRange range, const hb_script_t script, const hb_language_t language,
		const ReadingDirection direction, const EnableLigatures ligatures, const double size, Array<ShapedGlyph>& dst,
		const EnableFontFallback enableFontFallback)
	{
		if ((range.end < range.begin) || (text.size() < range.end) || (static_cast<size_t>(std::numeric_limits<int32>::max()) < text.size()))
		{
			return false;
		}
		if (range.begin == range.end)
		{
			return true;
		}

		HarfBuzzGlyphs primary;
		HarfBuzzPositions primaryPositions, fallbackPositions;
		if ((not m_face) || (not m_face->shapeRun(text, range, script, language, direction, ligatures, primary, primaryPositions)))
		{
			return false;
		}

		const bool rtl = (direction == ReadingDirection::RightToLeft);
		const uint32 runEnd = static_cast<uint32>(range.end);
		const auto shape = [&](FontData& fallback, const uint32 begin, const uint32 end, HarfBuzzGlyphs& glyphs)
		{
			return fallback.m_face->shapeRun(text, { begin, end }, script, language, direction, ligatures, glyphs, fallbackPositions);
		};

		const auto append = [&](const HarfBuzzGlyphs glyphs, const size_t first, const size_t last,
			const uint32 fontIndex, const uint32 end, const bool unsafeBegin = false)
		{
			const auto positions = (fontIndex ? fallbackPositions : primaryPositions);
			auto& face = *(fontIndex ? m_fallbackFonts[fontIndex - 1].data->m_face : m_face);
			const auto& info = face.getInfo();
			const double scale = (size / info.baseSize);
			const bool adjust = (direction != ReadingDirection::TopToBottom) && (not info.properties.hasColor)
				&& (info.options.bold || info.properties.availableBitmapSizes);

			for (size_t i = first; i < last;)
			{
				// 1 クラスタが複数の字形になっても原文の範囲と分割時の再形成の要否を共有する。
				size_t next = i;
				bool unsafe = false;
				do
				{
					unsafe |= ((hb_glyph_info_get_glyph_flags(&glyphs[next]) & HB_GLYPH_FLAG_UNSAFE_TO_BREAK) != 0);
					++next;
				} while ((next < last) && (glyphs[next].cluster == glyphs[i].cluster));

				unsafe |= (unsafeBegin && (next == last));
				const TextRange source{ glyphs[i].cluster, ClusterRangeEnd(glyphs, i, next, rtl, end) };
				for (; i < next; ++i)
				{
					const auto id = glyphs[i].codepoint;
					const auto& pos = positions[i];
					double xAdvance = (pos.x_advance / 64.0);
					// 結合記号や不可視文字のゼロ送りを維持する。
					if (adjust && pos.x_advance)
					{
						xAdvance += face.getXAdvanceAdjustment(id);
					}
					dst.push_back({ source, fontIndex, id,
						{ xAdvance * scale, (pos.y_advance / -64.0) * scale },
						{ (pos.x_offset / 64.0) * scale, (pos.y_offset / -64.0) * scale }, unsafe });
				}
			}
		};

		if ((not enableFontFallback) || m_fallbackFonts.isEmpty())
		{
			append(primary, 0, primary.size(), 0, runEnd);
			return true;
		}

		const size_t initialSize = dst.size();
		if (not ResolveFallbacks(text, primary, runEnd, rtl, m_fallbackFonts, shape, append, script, &fallbackPositions))
		{
			dst.resize(initialSize);
			return false;
		}
		return true;
	}

	const ShapedGlyph* FontData::getPeriod()
	{
		if (not m_period)
		{
			Array<ShapedGlyph> result;
			if (not shapeRun(U".", { 0, 1 }, HB_SCRIPT_COMMON, HB_LANGUAGE_INVALID, ReadingDirection::LeftToRight,
				EnableLigatures::Yes, getInfo().baseSize, result) || (result.size() != 1) || (result.front().glyphIndex == 0))
			{
				return nullptr;
			}
			m_period = result.front();
		}
		return &*m_period;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getLigatureCarets
	//
	////////////////////////////////////////////////////////////////

	bool FontData::getLigatureCarets(const GlyphIndex glyphIndex, const double size, const std::span<double> positions) const
	{
		return (m_face && m_face->getLigatureCarets(glyphIndex, size, positions));
	}

	////////////////////////////////////////////////////////////////
	//
	//	getGlyphCache
	//
	////////////////////////////////////////////////////////////////

	GlyphCacheManager& FontData::getGlyphCache() noexcept
	{
		return m_glyphCache;
	}

	////////////////////////////////////////////////////////////////
	//
	//	generateBitmapGlyphByGlyphIndex
	//
	////////////////////////////////////////////////////////////////

	BitmapGlyph FontData::generateBitmapGlyphByGlyphIndex(const GlyphIndex glyphIndex, const ReadingDirection readingDirection)
	{
		return RenderBitmapGlyph(m_face->getFace(), glyphIndex, m_face->getInfo(), readingDirection, m_face->getSkFont());
	}

	////////////////////////////////////////////////////////////////
	//
	//	generateMSDFGlyphByGlyphIndex
	//
	////////////////////////////////////////////////////////////////
	
	MSDFGlyph FontData::generateMSDFGlyphByGlyphIndex(const GlyphIndex glyphIndex, const int32 bufferThickness, const ReadingDirection readingDirection)
	{
		return RenderMSDFGlyph(m_face->getFace(), glyphIndex, m_face->getInfo(), bufferThickness, readingDirection);
	}
}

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
# include <Siv3D/Array.hpp>
# include <Siv3D/IReader.hpp>
# include <Siv3D/Result.hpp>
# include <Siv3D/XMLNodeType.hpp>
# include <Siv3D/XMLParseErrorReason.hpp>
# include <Siv3D/XMLReadOptions.hpp>

namespace s3d::detail
{
	// Indices and byte offsets survive growth of all three buffers during parsing.
	struct XMLDocument
	{
		struct Span
		{
			uint32 start = 0;
			uint32 size = 0;
		};

		struct Node
		{
			uint32 parent = 0;
			uint32 first = 0;
			uint32 last = 0;
			uint32 next = 0;
			XMLNodeType type = XMLNodeType::Invalid;
			Span name;
			Span body; // Attribute range for an element, UTF-8 range otherwise.
		};

		struct Attribute
		{
			Span name;
			Span value;
		};

		static constexpr uint32 Document = 1;

		uint32 root = 0;
		std::string declaration;
		std::string bytes;
		Array<Node> nodes{ 2, Node{} };
		Array<Attribute> attributes{ 1, Attribute{} };

		[[nodiscard]]
		std::string formatUTF8() const;

		[[nodiscard]]
		Span stash(const std::string_view text)
		{
			const auto start = static_cast<uint32>(bytes.size());
			bytes.append(text);
			return { start, static_cast<uint32>(text.size()) };
		}

		[[nodiscard]]
		std::string_view view(const Span span) const noexcept
		{
			return { (bytes.data() + span.start), span.size };
		}

		uint32 append(const uint32 parent, const XMLNodeType type, const Span name, const Span body)
		{
			const auto id = static_cast<uint32>(nodes.size());
			nodes.push_back({ parent, 0, 0, 0, type, name, body });
			auto& p = nodes[parent];
			if (p.last)
			{
				nodes[p.last].next = id;
			}
			else
			{
				p.first = id;
			}

			p.last = id;
			return id;
		}
	};

	[[nodiscard]]
	Result<std::shared_ptr<XMLDocument>, XMLParseErrorReason> ParseXML(std::string_view bytes, const XMLReadOptions& options, FilePathView pathHint);

	[[nodiscard]]
	Result<std::shared_ptr<XMLDocument>, XMLParseErrorReason> ReadXML(IReader& reader, const XMLReadOptions& options, FilePathView pathHint);
}

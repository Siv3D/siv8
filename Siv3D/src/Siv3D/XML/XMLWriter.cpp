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

# include "XMLDocument.hpp"

namespace s3d::detail
{
	namespace
	{
		// Literal CR in text and literal whitespace in attributes would be
		// normalized by the next parse. Character references preserve them.
		static void AppendEscaped(std::string& out, const std::string_view text, const bool attribute)
		{
			size_t begin = 0;
			for (size_t i = 0; i < text.size(); ++i)
			{
				std::string_view reference;
				switch (text[i])
				{
				case '&':
					reference = "&amp;";
					break;
				case '<':
					reference = "&lt;";
					break;
				case '>':
					reference = "&gt;";
					break;
				case '\r':
					reference = "&#13;";
					break;
				case '\n':
					if (not attribute)
					{
						continue;
					}
					reference = "&#10;";
					break;
				case '\t':
					if (not attribute)
					{
						continue;
					}
					reference = "&#9;";
					break;
				case '"':
					if (not attribute)
					{
						continue;
					}
					reference = "&quot;";
					break;
				default:
					continue;
				}

				out += text.substr(begin, (i - begin));
				out += reference;
				begin = (i + 1);
			}

			out += text.substr(begin);
		}
	}

	std::string XMLDocument::formatUTF8() const
	{
		if (not root)
		{
			return {};
		}

		std::string out;
		out.reserve(declaration.size() + bytes.size() + (nodes.size() * 3) + (attributes.size() * 4));
		out += declaration;

		uint32 id = nodes[Document].first;
		while (id)
		{
			const Node& node = nodes[id];
			const Span body = node.body;
			switch (node.type)
			{
			case XMLNodeType::Element:
				out += '<';
				out += view(node.name);
				for (uint32 i = body.start; i < (body.start + body.size); ++i)
				{
					const Attribute& attribute = attributes[i];
					out += ' ';
					out += view(attribute.name);
					out += "=\"";
					AppendEscaped(out, view(attribute.value), true);
					out += '"';
				}

				if (node.first)
				{
					out += '>';
					id = node.first;
					continue;
				}

				out += "/>";
				break;
			case XMLNodeType::Text:
				AppendEscaped(out, view(body), false);
				break;
			case XMLNodeType::CData:
				out += "<![CDATA[";
				out += view(body);
				out += "]]>";
				break;
			case XMLNodeType::Comment:
				out += "<!--";
				out += view(body);
				out += "-->";
				break;
			case XMLNodeType::ProcessingInstruction:
				out += "<?";
				out += view(node.name);
				if (body.size)
				{
					out += ' ';
					out += view(body);
				}
				out += "?>";
				break;
			case XMLNodeType::Invalid:
				break;
			}

			// Close each completed ancestor using the existing parent links.
			while (not nodes[id].next)
			{
				id = nodes[id].parent;
				if (id == Document)
				{
					return out;
				}

				out += "</";
				out += view(nodes[id].name);
				out += '>';
			}

			id = nodes[id].next;
		}

		return out;
	}
}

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

namespace s3d
{
	namespace detail
	{
		template <class Type>
		void FormatTupleElement(FormatData& formatData, const Type& value, const bool isFirst)
		{
			if (not isFirst)
			{
				formatData.string.append(U", "_sv);
			}

			DebugFormatter(formatData, value);
		}

		template <class... Ts>
		void FormatTupleElements(FormatData& formatData, const Ts&... args)
		{
			formatData.string.push_back(U'(');
			bool isFirst = true;
			(detail::FormatTupleElement(formatData, args, std::exchange(isFirst, false)), ...);
			formatData.string.push_back(U')');
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	Formatter
	//
	////////////////////////////////////////////////////////////////

	template <class... Ts>
	void Formatter(FormatData& formatData, const std::tuple<Ts...>& tuple)
	{
		std::apply([&formatData](const auto&... args)
			{
				detail::FormatTupleElements(formatData, args...);
			}, tuple);
	}

	template <class First, class Second>
	void Formatter(FormatData& formatData, const std::pair<First, Second>& pair)
	{
		detail::FormatTupleElements(formatData, pair.first, pair.second);
	}

	inline void Formatter(FormatData& formatData, const String::SplitResult& result)
	{
		detail::FormatTupleElements(formatData, result.prefix, result.suffix);
	}

	inline void Formatter(FormatData& formatData, const StringView::SplitResult& result)
	{
		detail::FormatTupleElements(formatData, result.prefix, result.suffix);
	}

	template <Concept::FloatingPoint Float>
	void Formatter(FormatData& formatData, const SinCosResult<Float>& result)
	{
		detail::FormatTupleElements(formatData, result.sin, result.cos);
	}
}

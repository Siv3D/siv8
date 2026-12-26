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
# include "Common.hpp"
# include "String.hpp"
# include "PrintBuffer.hpp"
# include "Formatter.hpp"
# include "Format.hpp"

namespace s3d
{
	namespace detail
	{
		struct Print_impl
		{
			////////////////////////////////////////////////////////////////
			//
			//	write
			//
			////////////////////////////////////////////////////////////////

			void write(const char32* s) const;

			void write(StringView s) const;

			void write(const String& s) const;

			template <Concept::Formattable... Args>
			void write(const Args&... args) const;

			// Format できない値を Print.write() に渡すとコンパイルエラーになります。
			template <class... Args>
			void write(const Args&... args) const = delete;

			////////////////////////////////////////////////////////////////
			//
			//	writeln
			//
			////////////////////////////////////////////////////////////////

			void writeln(const char32* s) const;

			void writeln(StringView s) const;

			void writeln(const String& s) const;

			template <Concept::Formattable... Args>
			void writeln(const Args&... args) const;

			// Format できない値を Print.writeln() に渡すとコンパイルエラーになります。
			template <class... Args>
			void writeln(const Args&... args) const = delete;

			////////////////////////////////////////////////////////////////
			//
			//	operator ()
			//
			////////////////////////////////////////////////////////////////

			void operator ()(const char32* s) const;

			void operator ()(StringView s) const;

			void operator ()(const String& s) const;

			template <Concept::Formattable... Args>
			void operator ()(const Args&... args) const;

			////////////////////////////////////////////////////////////////
			//
			//	operator <<
			//
			////////////////////////////////////////////////////////////////

			PrintBuffer operator <<(const Concept::Formattable auto& value) const;

			/// @brief Format できない値を Print に渡すとコンパイルエラーになります。
			template <class Type>
			PrintBuffer operator <<(const Type& value) const = delete;

			PrintBuffer operator <<(const char32* s) const;

			PrintBuffer operator <<(StringView s) const;

			PrintBuffer operator <<(const String& s) const;

			PrintBuffer operator <<(String&& s) const;
		};
	}

	/// @brief `Print` に書き込んだ内容をすべて消去します。
	/// @remark 最新の値だけを表示するには、毎フレーム最初の `Print` の前に呼びます。
	/// 任意のスレッドから呼べます。消去と次の出力の間に、別のスレッドから出力されることがあります。
	/// @code
	/// # include <Siv3D.hpp>
	///
	/// void Main()
	/// {
	/// 	while (System::Update())
	/// 	{
	/// 		ClearPrint();
	/// 		Print << U"経過時間 {:.2f} 秒"_fmt(Scene::Time());
	/// 	}
	/// }
	/// @endcode
	void ClearPrint();

	inline namespace cpo
	{
		////////////////////////////////////////////////////////////////
		//
		//	Print
		//
		////////////////////////////////////////////////////////////////

		/// @brief シーンの左上に文字列や値を表示します。
		/// @remark `Print << value;` や `Print(value);` は出力の後に改行します。改行せずに出力するには `Print.write(value);` を使います。
		/// 空文字列だけの出力では改行しません。表示は次のフレームにも残り、表示範囲を超えると古い行から消えます。
		/// 任意のスレッドから出力できます。`Print << a << b;` はバッファの破棄時にまとめて出力されます。
		/// フレーム末の描画用に出力を受け取った後の書き込みは、次のフレームに反映されます。
		/// @see ClearPrint()
		inline constexpr detail::Print_impl Print;
	}
}

# include "detail/Print.ipp"

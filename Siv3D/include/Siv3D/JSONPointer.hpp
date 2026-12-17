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
# include "Array.hpp"
# include "Result.hpp"
# include "String.hpp"
# include <string>

namespace s3d
{
	/// @brief JSON Pointer を解析できなかった理由
	enum class JSONPointerErrorCode : uint8
	{
		/// @brief 空でないパスの先頭が / でない
		ExpectedSlash,

		/// @brief ~ の後に 0 または 1 がない
		InvalidEscape,

		/// @brief 不正な Unicode コードポイントがある
		InvalidUnicode,
	};

	/// @brief JSON Pointer の解析に失敗した理由と位置
	struct JSONPointerError
	{
		/// @brief 失敗の種類
		JSONPointerErrorCode code = JSONPointerErrorCode::ExpectedSlash;

		/// @brief 問題のある文字の位置（0 から）。不正なエスケープの場合は ~ の位置
		size_t position = 0;

		/// @brief 失敗理由と位置をまとめた表示用の文字列を返します。
		[[nodiscard]]
		String message() const;

		friend void Formatter(FormatData& formatData, const JSONPointerError& error);
	};

	////////////////////////////////////////////////////////////////
	//
	//	JSONPointer
	//
	////////////////////////////////////////////////////////////////

	/// @brief JSON 文書内の位置を表すパス（RFC 6901）
	/// @remark JSON の値や参照を保持せず、複数の文書や再読み込み後の文書に使えます。
	/// @remark 空文字列はルート、U"/" は空のキーを指します。キーの ~ は ~0、/ は ~1 で表します。
	/// @code
	/// const auto path = U"/enemies"_jsonPointer / 3 / U"hp";
	/// if (const auto hp = stage.find(path))
	/// {
	///     Print << path << U" = " << *hp;
	/// }
	/// @endcode
	class JSONPointer
	{
	public:

		/// @brief ルートを指すパスを作成します。
		[[nodiscard]]
		JSONPointer() = default;

		/// @brief JSON Pointer の文字列を解析してパスを作成します。
		/// @param path 空文字列または / から始まるパス
		/// @throws Error 文字列が不正な場合
		/// @see Parse()
		[[nodiscard]]
		explicit JSONPointer(StringView path);

		/// @brief JSON Pointer の文字列を解析します。
		/// @param path 空文字列または / から始まるパス。URI フラグメント形式は受け付けません。
		/// @return 解析したパス。失敗時は理由と文字位置を含むエラー
		/// @remark トークンを配列の添字として扱えるかは、実際に JSON を探索するときに判定します。
		[[nodiscard]]
		static Result<JSONPointer, JSONPointerError> Parse(StringView path);

		/// @brief ルートを指しているかを返します。
		[[nodiscard]]
		bool isRoot() const noexcept;

		/// @brief パスを構成するトークンの数を返します。
		[[nodiscard]]
		size_t size() const noexcept;

		/// @brief 最後のトークンを除いたパスを返します。
		/// @throws Error ルートを指している場合
		[[nodiscard]]
		JSONPointer parent() const;

		/// @brief 最後のトークンをエスケープ前の文字列として返します。
		/// @throws Error ルートを指している場合
		[[nodiscard]]
		String back() const;

		/// @brief パスを JSON Pointer 形式の文字列に変換します。
		/// @return 各トークンをエスケープしたパス。ルートは空文字列
		[[nodiscard]]
		String format() const;

		////////////////////////////////////////////////////////////////
		//
		//	operator /, operator /=
		//
		////////////////////////////////////////////////////////////////

		/// @brief キーを 1 つ追加します。例えば U"a/b" は U"/a~1b" として追加されます。
		/// @param token エスケープ前のキー
		/// @return *this
		/// @throws Error キーに不正な Unicode コードポイントがある場合
		JSONPointer& operator /=(StringView token);

		/// @brief 添字を 10 進数のトークンとして追加します。
		/// @param index 添字
		/// @return *this
		JSONPointer& operator /=(size_t index);

		/// @brief 別のパスのトークンをすべて追加します。
		/// @param suffix 追加するパス
		/// @return *this
		JSONPointer& operator /=(const JSONPointer& suffix);

		/// @brief エスケープ前のキーを 1 つ追加したパスを返します。
		/// @see operator /=(StringView)
		[[nodiscard]]
		friend JSONPointer operator /(JSONPointer path, StringView token)
		{
			path /= token;
			return path;
		}

		/// @brief 添字を追加したパスを返します。
		[[nodiscard]]
		friend JSONPointer operator /(JSONPointer path, size_t index)
		{
			path /= index;
			return path;
		}

		/// @brief 2 つのパスを連結したパスを返します。
		[[nodiscard]]
		friend JSONPointer operator /(JSONPointer path, const JSONPointer& suffix)
		{
			path /= suffix;
			return path;
		}

		/// @brief 2 つのパスのトークン列が等しいかを返します。
		[[nodiscard]]
		friend bool operator ==(const JSONPointer&, const JSONPointer&) noexcept = default;

		friend void Formatter(FormatData& formatData, const JSONPointer& path);

	private:

		friend class JSON;

		Array<std::string> m_tokens;
	};

	inline namespace Literals
	{
		inline namespace JSONLiterals
		{
			/// @brief JSON Pointer の文字列リテラルからパスを作成します。
			/// @throws Error 文字列が不正な場合
			[[nodiscard]]
			JSONPointer operator ""_jsonPointer(const char32_t* str, size_t length);
		}
	}
}

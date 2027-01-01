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
# include "String.hpp"
# include "TextBoundary.hpp"
# include <ThirdParty/EnumBitmask/EnumBitmask.hpp>

namespace s3d
{
	struct RectF;

	////////////////////////////////////////////////////////////////
	//
	//	TextInputMode
	//
	////////////////////////////////////////////////////////////////

	/// @brief TextInput::UpdateText() で受け付ける編集操作。複数の値を `|` で組み合わせられます。
	enum class TextInputMode : uint8
	{
		/// @brief 改行とタブを除く確定文字だけを挿入します。
		DenyControl = 0,

		/// @brief Enter や確定文字列に含まれる改行を受け付けます。
		/// @remark CR・LF・CRLF は LF として、行区切り（U+2028）と段落区切り（U+2029）はそのまま挿入します。
		/// このフラグがない場合は、いずれも挿入しません。
		AllowEnter = (1 << 0),

		/// @brief Tab でタブを挿入します。
		AllowTab = (1 << 1),

		/// @brief Backspace で直前の書記素を削除します。
		AllowBackSpace = (1 << 2),

		/// @brief Delete で直後の書記素を削除します。
		AllowDelete = (1 << 3),

		/// @brief 改行とタブを挿入せず、削除を受け付けます。
		SingleLine = (AllowBackSpace | AllowDelete),

		/// @brief 改行、タブ、削除を受け付けます。
		Default = (AllowEnter | AllowTab | AllowBackSpace | AllowDelete),
	};
	DEFINE_BITMASK_OPERATORS(TextInputMode);

	namespace TextInput
	{
		////////////////////////////////////////////////////////////////
		//
		//	Start, Stop, IsActive
		//
		////////////////////////////////////////////////////////////////

		/// @brief ウィンドウで文字入力を受け付け始めます。起動時は停止しています。
		/// @return 開始できたか、すでに受け付けている場合は true
		/// @remark 入力を受け付けたい区間の先頭で一度呼びます。入力言語は変更しません。
		/// キーの状態は引き続き取得できます。入力中のキー操作ではアプリケーションを自動終了しません。
		/// @code
		/// String text;
		/// if (not TextInput::Start()) { return; }
		/// while (System::Update())
		/// {
		///     TextInput::UpdateText(text);
		///     font(text, TextInput::GetEditingText()).draw(40, 40);
		/// }
		/// @endcode
		bool Start();

		/// @brief 文字入力を停止し、未確定文字列とまだ取り込んでいない入力を破棄します。
		/// @return 停止できたか、すでに停止している場合は true
		bool Stop();

		/// @brief 文字入力の受け付けを開始しているかを返します。
		/// @return Start() から Stop() までの間は、ウィンドウがフォーカスを失っている間も true
		[[nodiscard]]
		bool IsActive() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	GetRawInput, GetEditingText, GetEditingSelection
		//
		////////////////////////////////////////////////////////////////

		/// @brief 今フレームの確定文字と編集操作を発生順に返します。
		/// @return 文字列中では Enter は `U'\r'`、Tab は `U'\t'`、Backspace は `U'\b'`、
		/// Delete は `U'\x7F'`、Esc は `U'\x1B'` です。IME が処理したキー操作は含みません。
		/// @remark UpdateText() の後も同じ内容を取得できます。内容は次の System::Update() または Stop() まで有効です。
		[[nodiscard]]
		const String& GetRawInput() noexcept;

		/// @brief IME で変換中の未確定文字列を返します。
		/// @return 未確定文字列。変換中でなければ空の文字列。内容は次の System::Update() または Stop() まで有効です。
		[[nodiscard]]
		const String& GetEditingText() noexcept;

		/// @brief 未確定文字列内の選択範囲を返します。
		/// @return GetEditingText() 内の UTF-32 要素単位の範囲。選択がなければカーソル位置の空範囲。位置が不明な場合は {0, 0}
		[[nodiscard]]
		TextRange GetEditingSelection() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	UpdateText
		//
		////////////////////////////////////////////////////////////////

		/// @brief 今フレームの入力を文字列の指定位置に反映します。
		/// @param text 編集する文字列
		/// @param cursorPos 挿入位置（UTF-32 要素単位の書記素境界）。末尾を超えた場合は末尾に合わせます。
		/// @param mode 受け付ける編集操作
		/// @return 編集後の挿入位置
		/// @remark 未確定文字列は挿入しません。どちらのオーバーロードを使っても、入力を反映するのは 1 フレームに 1 回です。
		/// @code
		/// cursor = TextInput::UpdateText(text, cursor, TextInputMode::SingleLine);
		/// @endcode
		[[nodiscard]]
		size_t UpdateText(String& text, size_t cursorPos, TextInputMode mode = TextInputMode::Default);

		/// @brief 今フレームの入力を文字列の末尾に反映します。
		/// @param text 編集する文字列
		/// @param mode 受け付ける編集操作
		/// @see UpdateText(String&, size_t, TextInputMode)
		void UpdateText(String& text, TextInputMode mode = TextInputMode::Default);

		////////////////////////////////////////////////////////////////
		//
		//	SetCaretRect
		//
		////////////////////////////////////////////////////////////////

		/// @brief IME に変換候補の表示位置の目安を伝えます。
		/// @param rect シーン座標でのキャレットの矩形。高さには行の高さを指定します。
		/// @remark 文字入力中に位置が変わるたびに呼びます。未指定の場合はシーン左上付近を使います。
		/// 描画時のローカル変換やカメラ変換は適用されません。候補の最終位置は IME が決定します。
		void SetCaretRect(const RectF& rect);
	}
}

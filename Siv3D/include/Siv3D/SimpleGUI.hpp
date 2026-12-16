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
# include "SimpleGUI/ISimpleGUIElement.hpp"
# include "SimpleGUI/SimpleProgressBar.hpp"

namespace s3d
{
	class Font;

	namespace SimpleGUI
	{
		////////////////////////////////////////////////////////////////
		//
		//	DefaultFontSize
		//
		////////////////////////////////////////////////////////////////

		/// @brief SimpleGUI の既定フォントの基準サイズ
		inline constexpr double DefaultFontSize = 20;

		////////////////////////////////////////////////////////////////
		//
		//	GetFont
		//
		////////////////////////////////////////////////////////////////

		/// @brief SimpleGUI の既定フォントを取得します。
		/// @remark `Typeface::CJK_Regular_JP` を使い、利用可能な場合はアイコンとカラー絵文字のフォントをフォールバックに追加します。
		/// @return SimpleGUI が保持するフォントへの参照
		[[nodiscard]]
		const Font& GetFont() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	GetHueTexture
		//
		////////////////////////////////////////////////////////////////

		/// @brief 左から右へ色相が 0° から 360° まで変化するテクスチャを返します。
		/// @return SimpleGUI が保持する 256×1 ピクセルのテクスチャへの参照
		const Texture& GetHueTexture() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Button
		//
		////////////////////////////////////////////////////////////////

		/// @brief ボタンを更新して描画します。
		/// @anchor simple_gui_button
		/// @param text ボタンに表示するラベル
		/// @param pos ボタンの左上の位置
		/// @param theme 表示に使うテーマ
		/// @return ボタンの領域内でマウスの左ボタンを押したフレームだけ `true`
		/// @par ボタンとチェックボックスに共通の指定
		/// 毎フレーム呼び出します。`anchor` で左上や中心など、`pos` に合わせる点を選べます。
		/// 幅を省略するか `none` を指定すると、ラベルと余白を含めて幅を決めます。明示する幅は 0 以上にしてください。
		/// 幅を指定しても文字は縮小されません。はみ出した部分はクリック判定に含まれません。
		/// @remark `enabled` が `false` なら無効な状態で描画し、入力には反応しません。幅を省略するとき、`false` は無効、数値の `0` は幅 0 の指定になります。
		/// @remark 有効な要素にカーソルを重ねるとカーソルをキャプチャします。領域が重なるときは、先に呼び出した要素が優先されます。
		[[nodiscard]]
		bool Button(StringView text, const Vec2& pos, Theme theme = Theme::Light);

		/// @brief 有効状態を指定して、ボタンを更新して描画します。
		/// @see @ref simple_gui_button "ボタンの操作と戻り値"
		[[nodiscard]]
		bool Button(StringView text, const Vec2& pos, Concept::ExactlyBool auto enabled, Theme theme = Theme::Light);

		/// @brief 幅を指定して、ボタンを更新して描画します。
		/// @param text 表示するラベル
		/// @param pos ボタンの左上の位置
		/// @param width ボタンの幅。`none` で自動調整
		/// @param theme 表示に使うテーマ
		/// @return ボタンの領域内でマウスの左ボタンを押したフレームだけ `true`
		/// @see @ref simple_gui_button "ボタンの操作と戻り値"
		[[nodiscard]]
		bool Button(StringView text, const Vec2& pos, const Optional<double>& width, Theme theme = Theme::Light);

		/// @brief 幅と有効状態を指定して、ボタンを更新して描画します。
		/// @see @ref simple_gui_button "ボタンの操作と戻り値"
		[[nodiscard]]
		bool Button(StringView text, const Vec2& pos, const Optional<double>& width, bool enabled, Theme theme = Theme::Light);

		/// @brief アンカーを指定して、ボタンを更新して描画します。
		/// @see @ref simple_gui_button "ボタンの操作と戻り値"
		[[nodiscard]]
		bool Button(StringView text, const Vec2& pos, Anchor anchor, Theme theme = Theme::Light);

		/// @brief アンカーと有効状態を指定して、ボタンを更新して描画します。
		/// @see @ref simple_gui_button "ボタンの操作と戻り値"
		[[nodiscard]]
		bool Button(StringView text, const Vec2& pos, Anchor anchor, Concept::ExactlyBool auto enabled, Theme theme = Theme::Light);

		/// @brief アンカーと幅を指定して、ボタンを更新して描画します。
		/// @see @ref simple_gui_button "ボタンの操作と戻り値"
		[[nodiscard]]
		bool Button(StringView text, const Vec2& pos, Anchor anchor, const Optional<double>& width, Theme theme = Theme::Light);

		/// @brief アンカー、幅、有効状態を指定して、ボタンを更新して描画します。
		/// @see @ref simple_gui_button "ボタンの操作と戻り値"
		[[nodiscard]]
		bool Button(StringView text, const Vec2& pos, Anchor anchor, const Optional<double>& width, bool enabled, Theme theme = Theme::Light);

		////////////////////////////////////////////////////////////////
		//
		//	CheckBox
		//
		////////////////////////////////////////////////////////////////

		/// @brief チェックボックスを更新して描画します。
		/// @anchor simple_gui_checkbox
		/// @param[in,out] checked チェック状態。操作でオンとオフが切り替わります。
		/// @param text チェックボックスの右側に表示するラベル
		/// @param pos チェックボックスの左上の位置
		/// @param theme 表示に使うテーマ
		/// @return この呼び出しで状態が変わったときだけ `true`。チェックを外したときも `true` です。
		/// @remark ラベルを含む領域でマウスの左ボタンを押したフレームに切り替わります。現在の状態は `checked` から取得します。
		/// @see @ref simple_gui_button "ボタンとチェックボックスに共通の指定"
		/// @par チェックを切り替えるたびにカウントをリセットする例
		/// @code
		/// # include <Siv3D.hpp>
		///
		/// void Main()
		/// {
		/// 	Scene::SetBackground(ColorF{ 0.94, 0.96, 0.98 });
		/// 	bool enabled = true;
		/// 	int32 count = 3;
		///
		/// 	while (System::Update())
		/// 	{
		/// 		if (SimpleGUI::CheckBox(enabled, U"入力を許可", { 320, 230 }))
		/// 		{
		/// 			count = 0;
		/// 		}
		/// 		if (SimpleGUI::Button(U"加算", { 320, 280 }, 160, enabled))
		/// 		{
		/// 			count = Min(count + 1, 10);
		/// 		}
		/// 		SimpleGUI::ProgressBar(count, 10, { 320, 330 }, 160);
		/// 	}
		/// }
		/// @endcode
		bool CheckBox(bool& checked, StringView text, const Vec2& pos, Theme theme = Theme::Light);

		/// @brief 有効状態を指定して、チェックボックスを更新して描画します。
		/// @see @ref simple_gui_checkbox "チェックボックスの操作と戻り値"
		bool CheckBox(bool& checked, StringView text, const Vec2& pos, Concept::ExactlyBool auto enabled, Theme theme = Theme::Light);

		/// @brief 幅を指定して、チェックボックスを更新して描画します。
		/// @param[in,out] checked チェック状態
		/// @param text 表示するラベル
		/// @param pos チェックボックスの左上の位置
		/// @param width チェック欄とラベルを含む全体の幅。`none` で自動調整
		/// @param theme 表示に使うテーマ
		/// @return チェック状態が変わったときだけ `true`
		/// @see @ref simple_gui_checkbox "チェックボックスの操作と戻り値"
		bool CheckBox(bool& checked, StringView text, const Vec2& pos, const Optional<double>& width, Theme theme = Theme::Light);

		/// @brief 幅と有効状態を指定して、チェックボックスを更新して描画します。
		/// @see @ref simple_gui_checkbox "チェックボックスの操作と戻り値"
		bool CheckBox(bool& checked, StringView text, const Vec2& pos, const Optional<double>& width, bool enabled, Theme theme = Theme::Light);

		/// @brief アンカーを指定して、チェックボックスを更新して描画します。
		/// @see @ref simple_gui_checkbox "チェックボックスの操作と戻り値"
		bool CheckBox(bool& checked, StringView text, const Vec2& pos, Anchor anchor, Theme theme = Theme::Light);

		/// @brief アンカーと有効状態を指定して、チェックボックスを更新して描画します。
		/// @see @ref simple_gui_checkbox "チェックボックスの操作と戻り値"
		bool CheckBox(bool& checked, StringView text, const Vec2& pos, Anchor anchor, Concept::ExactlyBool auto enabled, Theme theme = Theme::Light);

		/// @brief アンカーと幅を指定して、チェックボックスを更新して描画します。
		/// @see @ref simple_gui_checkbox "チェックボックスの操作と戻り値"
		bool CheckBox(bool& checked, StringView text, const Vec2& pos, Anchor anchor, const Optional<double>& width, Theme theme = Theme::Light);

		/// @brief アンカー、幅、有効状態を指定して、チェックボックスを更新して描画します。
		/// @see @ref simple_gui_checkbox "チェックボックスの操作と戻り値"
		bool CheckBox(bool& checked, StringView text, const Vec2& pos, Anchor anchor, const Optional<double>& width, bool enabled, Theme theme = Theme::Light);

		////////////////////////////////////////////////////////////////
		//
		//	ProgressBar
		//
		////////////////////////////////////////////////////////////////

		/// @brief 進捗率からプログレスバーを描画します。
		/// @anchor simple_gui_progress
		/// @param progress 進捗率。0.0 で空、1.0 で満杯です。範囲外の値は 0.0～1.0 に収めます。
		/// @param pos プログレスバーの左上の位置
		/// @param theme 表示に使うテーマ
		/// @remark 幅の既定値は `SimpleProgressBar::DefaultWidth` です。入力を受け付けず、`enabled` は表示だけに影響します。
		void ProgressBar(double progress, const Vec2& pos, Theme theme = Theme::Light);

		/// @brief 有効状態を指定して、プログレスバーを描画します。
		/// @see @ref simple_gui_progress "プログレスバーの進捗率と表示"
		void ProgressBar(double progress, const Vec2& pos, Concept::ExactlyBool auto enabled, Theme theme = Theme::Light);

		/// @brief 幅を指定して、プログレスバーを描画します。
		/// @remark `width` は左右の余白を含む全体の幅です。
		/// @see @ref simple_gui_progress "プログレスバーの進捗率と表示"
		void ProgressBar(double progress, const Vec2& pos, double width, Theme theme = Theme::Light);

		/// @brief 幅と有効状態を指定して、プログレスバーを描画します。
		/// @see @ref simple_gui_progress "プログレスバーの進捗率と表示"
		void ProgressBar(double progress, const Vec2& pos, double width, bool enabled, Theme theme = Theme::Light);

		/// @brief アンカーを指定して、プログレスバーを描画します。
		/// @see @ref simple_gui_progress "プログレスバーの進捗率と表示"
		void ProgressBar(double progress, const Vec2& pos, Anchor anchor, Theme theme = Theme::Light);

		/// @brief アンカーと有効状態を指定して、プログレスバーを描画します。
		/// @see @ref simple_gui_progress "プログレスバーの進捗率と表示"
		void ProgressBar(double progress, const Vec2& pos, Anchor anchor, Concept::ExactlyBool auto enabled, Theme theme = Theme::Light);

		/// @brief アンカーと幅を指定して、プログレスバーを描画します。
		/// @see @ref simple_gui_progress "プログレスバーの進捗率と表示"
		void ProgressBar(double progress, const Vec2& pos, Anchor anchor, double width, Theme theme = Theme::Light);

		/// @brief アンカー、幅、有効状態を指定して、プログレスバーを描画します。
		/// @see @ref simple_gui_progress "プログレスバーの進捗率と表示"
		void ProgressBar(double progress, const Vec2& pos, Anchor anchor, double width, bool enabled, Theme theme = Theme::Light);

		/// @brief 現在値と合計から進捗率を計算し、プログレスバーを描画します。
		/// @remark 例えば `SimpleGUI::ProgressBar(3, 4, pos)` は進捗率 75% を表示します。
		/// @see @ref simple_progress_ratio "現在値と合計の指定"
		void ProgressBar(Concept::Number auto current, Concept::Number auto total, const Vec2& pos, Theme theme = Theme::Light);

		/// @brief 有効状態を指定して、現在値と合計からプログレスバーを描画します。
		/// @see @ref simple_progress_ratio "現在値と合計の指定"
		void ProgressBar(Concept::Number auto current, Concept::Number auto total, const Vec2& pos, Concept::ExactlyBool auto enabled, Theme theme = Theme::Light);

		/// @brief 幅を指定して、現在値と合計からプログレスバーを描画します。
		/// @see @ref simple_progress_ratio "現在値と合計の指定"
		void ProgressBar(Concept::Number auto current, Concept::Number auto total, const Vec2& pos, double width, Theme theme = Theme::Light);

		/// @brief 幅と有効状態を指定して、現在値と合計からプログレスバーを描画します。
		/// @see @ref simple_progress_ratio "現在値と合計の指定"
		void ProgressBar(Concept::Number auto current, Concept::Number auto total, const Vec2& pos, double width, bool enabled, Theme theme = Theme::Light);

		/// @brief アンカーを指定して、現在値と合計からプログレスバーを描画します。
		/// @see @ref simple_progress_ratio "現在値と合計の指定"
		void ProgressBar(Concept::Number auto current, Concept::Number auto total, const Vec2& pos, Anchor anchor, Theme theme = Theme::Light);

		/// @brief アンカーと有効状態を指定して、現在値と合計からプログレスバーを描画します。
		/// @see @ref simple_progress_ratio "現在値と合計の指定"
		void ProgressBar(Concept::Number auto current, Concept::Number auto total, const Vec2& pos, Anchor anchor, Concept::ExactlyBool auto enabled, Theme theme = Theme::Light);

		/// @brief アンカーと幅を指定して、現在値と合計からプログレスバーを描画します。
		/// @see @ref simple_progress_ratio "現在値と合計の指定"
		void ProgressBar(Concept::Number auto current, Concept::Number auto total, const Vec2& pos, Anchor anchor, double width, Theme theme = Theme::Light);

		/// @brief アンカー、幅、有効状態を指定して、現在値と合計からプログレスバーを描画します。
		/// @see @ref simple_progress_ratio "現在値と合計の指定"
		void ProgressBar(Concept::Number auto current, Concept::Number auto total, const Vec2& pos, Anchor anchor, double width, bool enabled, Theme theme = Theme::Light);
	}
}

# include "detail/SimpleGUI.ipp"

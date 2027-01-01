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
# include "PointsAndVectors.hpp"
# include "Colors.hpp"
# include "ReadingDirection.hpp"
# include "Utility.hpp"

namespace s3d
{
	/// @brief テキストのスタイル
	/// @remark MSDF フォントの輪郭の太さ、影の移動量、ぼかしと外光の半径は、描画するフォントサイズに対する百分率 (%) で指定します。
	/// 例えば `TextStyle::Outline(0, 4)` の外幅は、サイズ 50 で 2、サイズ 100 で 4 になります。太さ 0 で輪郭が消えます。
	/// @remark 太い輪郭や影、外光には、フォント作成時に `bufferThickness` で余白を確保してください。
	/// 基本サイズで等倍描画するときの外幅の目安は、通常の輪郭で最大約 7.5 ピクセル、丸い輪郭で最大約 15.5 ピクセルです。
	/// 丸い輪郭では字形の塗りと内縁を保ち、外縁の角を丸くします。
	struct TextStyle
	{
		/// @brief 字形の内側に描く輪郭の太さ (%)
		float innerThickness = 0.0f;

		/// @brief 字形の外側に描く輪郭の太さ (%)
		float outerThickness = 0.0f;

		/// @brief 影の移動量 (%)。右と下が正の方向です。
		Float2 shadowOffset{ 0.0f, 0.0f };

		/// @brief 輪郭または外光の色（乗算済みアルファ）
		Float4 outlineColor{ 0.0f, 0.0f, 0.0f, 1.0f };

		/// @brief 影の色（乗算済みアルファ）
		Float4 shadowColor{ 0.0f, 0.0f, 0.0f, 0.5f };

		/// @brief グローの強さ
		float glow = 0.0f;

		/// @brief SoftShadow のぼかし半径または OuterGlow の外光の半径 (%)
		float radius = 0.0f;

		enum class Type : uint8
		{
			Default,
			Outline,
			Shadow,
			OutlineShadow,
			Glow,
			CustomTextFontShader,
			CustomColorFontShader,
			RoundOutline,
			RoundOutlineShadow,
			SoftShadow,
			OuterGlow,
		} type = Type::Default;

		/// @brief 行の高さに掛ける倍率。矩形内の配置には正の値を指定します。縦書きでは列幅に掛けます。
		double lineHeightScale = 1.0;

		/// @brief 隣接するクラスタの間に加える字間（ピクセル）。行末や同じクラスタの内部には加えません。
		double characterSpacing = 0.0;

		[[nodiscard]]
		constexpr Float4 getShaderParams(int32 fontBaseSize) const noexcept;

		/// @brief デフォルトのスタイルを返します。
		/// @return デフォルトのスタイル
		[[nodiscard]]
		static constexpr TextStyle Default() noexcept;

		/// @brief カスタムテキストフォントシェーダ用のスタイルを返します。
		/// @return カスタムテキストフォントシェーダ用のスタイル
		[[nodiscard]]
		static constexpr TextStyle CustomTextFontShader() noexcept;

		/// @brief カスタムカラーフォントシェーダ用のスタイルを返します。
		/// @return カスタムカラーフォントシェーダ用のスタイル
		[[nodiscard]]
		static constexpr TextStyle CustomColorFontShader() noexcept;

		/// @brief 輪郭の太さを字形の内外に等分します。
		/// @param thickness 輪郭の合計の太さ (%)。例えば 4 なら内側と外側に 2% ずつ描きます。
		/// @param color 輪郭の色
		/// @return 輪郭付きのスタイル
		[[nodiscard]]
		static constexpr TextStyle Outline(double thickness, const ColorF& color = Palette::Black) noexcept;

		/// @brief 輪郭の太さを字形の内外に分けて指定します。
		/// @param inner 内側の太さ (%)。0 で文字の塗りを保ちます。
		/// @param outer 外側の太さ (%)
		/// @param color 輪郭の色
		/// @return 輪郭付きのスタイル
		[[nodiscard]]
		static constexpr TextStyle Outline(double inner, double outer, const ColorF& color = Palette::Black) noexcept;

		/// @brief 外縁の角を丸くし、輪郭の太さを字形の内外に等分します。
		/// @param thickness 輪郭の合計の太さ (%)
		/// @param color 輪郭の色
		/// @return 丸い輪郭付きのスタイル
		[[nodiscard]]
		static constexpr TextStyle RoundOutline(double thickness, const ColorF& color = Palette::Black) noexcept;

		/// @brief 外縁の角を丸くし、輪郭の太さを内外に分けて指定します。
		/// @param inner 内側の太さ (%)。0 で文字の塗りを保ちます。
		/// @param outer 外側の太さ (%)
		/// @param color 輪郭の色
		/// @return 丸い輪郭付きのスタイル
		[[nodiscard]]
		static constexpr TextStyle RoundOutline(double inner, double outer, const ColorF& color = Palette::Black) noexcept;

		/// @brief 文字に影を付けます。
		/// @param offset 影の移動量 (%)。例えば `{ 0, 5 }` なら文字サイズの 5% だけ下にずらします。
		/// @param color 影の色
		/// @return 影付きのスタイル
		[[nodiscard]]
		static constexpr TextStyle Shadow(const Vec2& offset, const ColorF& color = Palette::Black) noexcept;

		/// @brief 字形の境界からの距離に応じて濃さが変わる柔らかい影を付けます。
		/// @param offset 影の移動量 (%)
		/// @param radius ぼかし半径 (%)。0 で Shadow と同じ影になります。基本サイズで最大 8 ピクセルです。
		/// @param color 影の色
		/// @return 柔らかい影付きのスタイル
		[[nodiscard]]
		static constexpr TextStyle SoftShadow(const Vec2& offset, double radius, const ColorF& color = Palette::Black) noexcept;

		/// @brief 輪郭の太さを内外に等分し、輪郭を含む文字に影を付けます。
		/// @param thickness 輪郭の合計の太さ (%)
		/// @param outlineColor 輪郭の色
		/// @param offset 影の移動量 (%)
		/// @param shadowColor 影の色
		/// @return 輪郭と影付きのスタイル
		[[nodiscard]]
		static constexpr TextStyle OutlineShadow(double thickness, const ColorF& outlineColor, const Vec2& offset, const ColorF& shadowColor) noexcept;

		/// @brief 輪郭の太さを内外に分けて指定し、輪郭を含む文字に影を付けます。
		/// @param inner 内側の太さ (%)
		/// @param outer 外側の太さ (%)
		/// @param outlineColor 輪郭の色
		/// @param offset 影の移動量 (%)
		/// @param shadowColor 影の色
		/// @return 輪郭と影付きのスタイル
		[[nodiscard]]
		static constexpr TextStyle OutlineShadow(double inner, double outer, const ColorF& outlineColor, const Vec2& offset, const ColorF& shadowColor) noexcept;

		/// @brief 輪郭の太さを内外に等分し、輪郭を含む文字に影を付けます。
		/// @param thickness 輪郭の合計の太さ (%)
		/// @param offset 影の移動量 (%)
		/// @param outlineColor 輪郭の色
		/// @param shadowColor 影の色
		/// @return 輪郭と影付きのスタイル
		[[nodiscard]]
		static constexpr TextStyle OutlineShadow(double thickness, const Vec2& offset, const ColorF& outlineColor = Palette::Black, const ColorF& shadowColor = Palette::Black) noexcept;

		/// @brief 輪郭の太さを内外に分けて指定し、輪郭を含む文字に影を付けます。
		/// @param inner 内側の太さ (%)
		/// @param outer 外側の太さ (%)
		/// @param offset 影の移動量 (%)
		/// @param outlineColor 輪郭の色
		/// @param shadowColor 影の色
		/// @return 輪郭と影付きのスタイル
		[[nodiscard]]
		static constexpr TextStyle OutlineShadow(double inner, double outer, const Vec2& offset, const ColorF& outlineColor = Palette::Black, const ColorF& shadowColor = Palette::Black) noexcept;

		/// @brief 輪郭の太さを内外に等分し、丸い輪郭を含む文字に影を付けます。
		/// @param thickness 輪郭の合計の太さ (%)
		/// @param outlineColor 輪郭の色
		/// @param offset 影の移動量 (%)
		/// @param shadowColor 影の色
		/// @return 丸い輪郭と影付きのスタイル
		[[nodiscard]]
		static constexpr TextStyle RoundOutlineShadow(double thickness, const ColorF& outlineColor, const Vec2& offset, const ColorF& shadowColor) noexcept;

		/// @brief 輪郭の太さを内外に分けて指定し、丸い輪郭を含む文字に影を付けます。
		/// @param inner 内側の太さ (%)
		/// @param outer 外側の太さ (%)
		/// @param outlineColor 輪郭の色
		/// @param offset 影の移動量 (%)
		/// @param shadowColor 影の色
		/// @return 丸い輪郭と影付きのスタイル
		[[nodiscard]]
		static constexpr TextStyle RoundOutlineShadow(double inner, double outer, const ColorF& outlineColor, const Vec2& offset, const ColorF& shadowColor) noexcept;

		/// @brief 輪郭の太さを内外に等分し、丸い輪郭を含む文字に影を付けます。
		/// @param thickness 輪郭の合計の太さ (%)
		/// @param offset 影の移動量 (%)
		/// @param outlineColor 輪郭の色
		/// @param shadowColor 影の色
		/// @return 丸い輪郭と影付きのスタイル
		[[nodiscard]]
		static constexpr TextStyle RoundOutlineShadow(double thickness, const Vec2& offset, const ColorF& outlineColor = Palette::Black, const ColorF& shadowColor = Palette::Black) noexcept;

		/// @brief 輪郭の太さを内外に分けて指定し、丸い輪郭を含む文字に影を付けます。
		/// @param inner 内側の太さ (%)
		/// @param outer 外側の太さ (%)
		/// @param offset 影の移動量 (%)
		/// @param outlineColor 輪郭の色
		/// @param shadowColor 影の色
		/// @return 丸い輪郭と影付きのスタイル
		[[nodiscard]]
		static constexpr TextStyle RoundOutlineShadow(double inner, double outer, const Vec2& offset, const ColorF& outlineColor = Palette::Black, const ColorF& shadowColor = Palette::Black) noexcept;

		/// @brief 文字全体を描画色で発光させます。
		/// @param p グローの強さ。0 でデフォルトのスタイルになります。
		/// @return グロー付きのスタイル
		[[nodiscard]]
		static constexpr TextStyle Glow(double p) noexcept;

		/// @brief 文字の塗りを保ち、字形の外側を指定色で発光させます。
		/// @param radius 外光の半径 (%)。0 で外光が消えます。基本サイズで最大 16 ピクセルです。
		/// @param color 外光の色
		/// @return 外光付きのスタイル
		[[nodiscard]]
		static constexpr TextStyle OuterGlow(double radius, const ColorF& color = Palette::White) noexcept;
	};
}

# include "detail/TextStyle.ipp"

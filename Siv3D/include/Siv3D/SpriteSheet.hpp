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
# include "Hertz.hpp"
# include "SpriteSheetLayout.hpp"
# include "TextureRegion.hpp"

namespace s3d
{
	/// @brief 等寸のスプライトシート全体または連続したコマの範囲
	/// @remark テクスチャを保持するため、空のシートも Main() の開始後に作成してください。
	/// @remark 左上から行ごとに左から右へ数え、範囲の先頭を 0 とします。各コマは透明部分を含む同じ寸法で、外側の余白は描画しません。
	/// @remark 再生位置は保持しません。経過時間を止めて同じコマを描いたり、別々の時刻で何度も描いたりできます。
	/// @code
	/// const SpriteSheet sheet{ texture, { { 160, 160 }, 4, 4, 16 } };
	/// const auto flame = sheet.clip(4, 12);
	/// sheet[0].drawAt(120, 200);
	/// flame.loopedAt(Scene::Time(), 12_Hz).drawAt(320, 200);
	/// flame.atProgress(0.5).drawAt(520, 200);
	/// @endcode
	class SpriteSheet
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 空のシートを作成します。
		[[nodiscard]]
		SpriteSheet() = default;

		/// @brief 既存のテクスチャを共有してシートを作成します。
		/// @param texture シート全体のテクスチャ。ミップマップはそのまま使います。
		/// @param layout 各コマの配置
		/// @remark テクスチャが空、配置が無効、または寸法が layout.size() と異なる場合は空のシートになります。
		[[nodiscard]]
		SpriteSheet(const Texture& texture, const SpriteSheetLayout& layout);

		/// @brief 画像からシートを作成し、コマごとに独立したミップマップを生成します。
		/// @param image アルファ乗算済みのシート全体の画像。コマの外の余白は透明な黒で用意してください。
		/// @param layout 各コマの配置
		/// @remark 寸法不一致、無効な配置、テクスチャ作成失敗時は空になります。余白が 0 または 1 なら元の段だけを使います。
		/// @remark 160×160 のコマを 10 ピクセル程度まで縮小するには、四辺に 16 ピクセルずつ余白を取ります。
		/// 余白を 4 に減らすとメモリを節約できますが、40 ピクセルより小さい描画では細部がちらつきやすくなります。
		/// @see ImageProcessing::GenerateMipmaps
		[[nodiscard]]
		SpriteSheet(const Image& image, const SpriteSheetLayout& layout);

		////////////////////////////////////////////////////////////////
		//
		//	isEmpty / operator bool / frameCount / cellSize
		//
		////////////////////////////////////////////////////////////////

		/// @brief コマがなければ true を返します。
		[[nodiscard]]
		bool isEmpty() const noexcept;

		/// @brief コマがあれば true を返します。
		[[nodiscard]]
		explicit operator bool() const noexcept;

		/// @brief 範囲内のコマ数を返します。
		[[nodiscard]]
		int32 frameCount() const noexcept;

		/// @brief 余白を除いた 1 コマの寸法（ピクセル）を返します。空なら { 0, 0 } です。
		[[nodiscard]]
		Size cellSize() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	clip / operator []
		//
		////////////////////////////////////////////////////////////////

		/// @brief 行をまたいで連続するコマを切り出し、元のテクスチャを共有します。
		/// @param first 先頭にするコマ番号
		/// @param count 切り出すコマ数
		/// @return 切り出した範囲を 0 から数え直すシート。範囲外のコマを含む場合や count が 0 以下の場合は空
		[[nodiscard]]
		SpriteSheet clip(int32 first, int32 count) const;

		/// @brief 指定したコマを取り出します。
		/// @param index 範囲の先頭を 0 とするコマ番号
		/// @return 元のテクスチャを共有する部分テクスチャ。範囲外なら空
		[[nodiscard]]
		TextureRegion operator [](int32 index) const;

		////////////////////////////////////////////////////////////////
		//
		//	loopedAt / atProgress
		//
		////////////////////////////////////////////////////////////////

		/// @brief 経過時間に合わせて繰り返し再生したときのコマを返します。
		/// @anchor sprite_sheet_loop
		/// @param elapsed 開始からの経過時間
		/// @param frameRate 1 秒あたりのコマ数
		/// @pre 経過秒数と frameRate の積が有限になるようにしてください。
		/// @return 経過秒数 × frameRate の整数部分で選んだコマ。末尾の次は先頭に戻ります。時間か速度が 0 以下なら先頭、空のシートなら空の部分テクスチャ
		[[nodiscard]]
		TextureRegion loopedAt(Duration elapsed, Hertz frameRate) const;

		/// @brief 経過秒数で繰り返し再生します。
		/// @param elapsedSec 開始からの経過時間（秒）
		/// @param frameRate 1 秒あたりのコマ数
		/// @see @ref sprite_sheet_loop
		[[nodiscard]]
		TextureRegion loopedAt(Concept::FloatingPoint auto elapsedSec, Hertz frameRate) const;

		/// @brief 進行度に合わせて一度だけ再生したときのコマを返します。
		/// @param progress 有限の進行度。0～1 の範囲で、進行度 × コマ数の整数部分をコマ番号とします。
		/// @return 0 以下なら先頭、1 以上なら末尾のコマ。空のシートなら空の部分テクスチャ
		[[nodiscard]]
		TextureRegion atProgress(double progress) const;

		////////////////////////////////////////////////////////////////
		//
		//	texture / uvRect / loopedIndexAt / indexAtProgress
		//
		////////////////////////////////////////////////////////////////

		/// @brief シート全体のテクスチャを参照します。
		[[nodiscard]]
		const Texture& texture() const& noexcept SIV3D_LIFETIMEBOUND;

		/// @brief 一時シートからシート全体のテクスチャを値で返します。
		[[nodiscard]]
		Texture texture() const&&;

		/// @brief 指定したコマの UV 座標を返します。
		/// @param index 範囲の先頭を 0 とするコマ番号
		/// @return 左・上・右・下の UV 座標。範囲外ならすべて 0
		/// @remark 多数の粒子で同じテクスチャを使うときは、部分テクスチャを 1 つ用意し、uvRect だけを差し替えるとハンドルのコピーを省けます。
		[[nodiscard]]
		FloatRect uvRect(int32 index) const noexcept;

		/// @brief loopedAt() と同じコマの番号を返します。空なら -1 です。
		/// @param elapsed 開始からの経過時間
		/// @param frameRate 1 秒あたりのコマ数
		/// @see @ref sprite_sheet_loop
		[[nodiscard]]
		int32 loopedIndexAt(Duration elapsed, Hertz frameRate) const noexcept;

		/// @brief loopedAt() と同じコマの番号を秒指定で返します。空なら -1 です。
		/// @param elapsedSec 開始からの経過時間（秒）
		/// @param frameRate 1 秒あたりのコマ数
		/// @see @ref sprite_sheet_loop
		[[nodiscard]]
		int32 loopedIndexAt(Concept::FloatingPoint auto elapsedSec, Hertz frameRate) const noexcept;

		/// @brief atProgress() と同じコマの番号を返します。空なら -1 です。
		/// @param progress 有限の進行度
		/// @see atProgress()
		[[nodiscard]]
		int32 indexAtProgress(double progress) const noexcept;

	private:

		Texture m_texture;

		SpriteSheetLayout m_layout;

		Vec2 m_invSize{ 0, 0 };

		int32 m_first = 0;

		int32 m_count = 0;

		[[nodiscard]]
		FloatRect uvRectUnchecked(int32 index) const noexcept;
	};
}

# include "detail/SpriteSheet.ipp"

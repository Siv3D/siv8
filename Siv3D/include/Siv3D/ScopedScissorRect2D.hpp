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
# include "Optional.hpp"
# include "2DShapes.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	ScopedScissorRect2D
	//
	////////////////////////////////////////////////////////////////

	/// @brief スコープ内の 2D 描画を、描画先のピクセル座標で指定した矩形内に制限します。
	/// @remark 描画原点は変わりません。ビューポートや描画変換にかかわらず、描画先の左上が矩形の座標の基準です。
	/// 高解像度のシーンでは、描画先のピクセル数を Graphics2D::GetRenderTargetSize() で取得できます。
	/// @remark 入れ子では内側の矩形だけがシザーに使われ、破棄時に直前の設定に戻ります。
	/// ScopedRenderTarget2D で描画先を切り替えてもシザー矩形は引き継がれます。
	/// @remark スクロールする一覧では、表示枠に一度設定すると、枠をまたぐ項目をまとめて切り抜けます。
	/// 枠の外にある項目の描画呼び出しも省くには、表示される行に絞ってループします。
	/// @remark テクスチャ 1 枚を描画変換前の座標で切り抜く場合は Texture::drawClipped() が使えます。
	/// @see ScopedViewport2D の作例、Graphics2D::GetScissorRect()
	class ScopedScissorRect2D
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 描画状態を変更しないスコープを作成します。
		[[nodiscard]]
		ScopedScissorRect2D() = default;

		/// @brief シザーによる切り抜きを一時的に解除します。
		[[nodiscard]]
		explicit ScopedScissorRect2D(None_t);

		/// @brief シザー矩形を設定します。
		/// @param scissorRect 描画先のピクセル座標での矩形。`none` はシザーによる切り抜きを解除します。
		[[nodiscard]]
		explicit ScopedScissorRect2D(const Optional<Rect>& scissorRect);

		/// @brief 描画先の左上から指定した大きさのシザー矩形を設定します。
		/// @param w 幅（ピクセル）
		/// @param h 高さ（ピクセル）
		[[nodiscard]]
		ScopedScissorRect2D(int32 w, int32 h);

		/// @brief 描画先の左上から指定した大きさのシザー矩形を設定します。
		/// @param size 大きさ（ピクセル）
		[[nodiscard]]
		ScopedScissorRect2D(Size size);

		/// @brief 左上の位置と大きさでシザー矩形を設定します。
		/// @param x 左端の X 座標（ピクセル）
		/// @param y 上端の Y 座標（ピクセル）
		/// @param w 幅（ピクセル）
		/// @param h 高さ（ピクセル）
		[[nodiscard]]
		ScopedScissorRect2D(int32 x, int32 y, int32 w, int32 h);

		/// @brief 左上の位置と大きさでシザー矩形を設定します。
		/// @param pos 左上の位置（ピクセル）
		/// @param w 幅（ピクセル）
		/// @param h 高さ（ピクセル）
		[[nodiscard]]
		ScopedScissorRect2D(Point pos, int32 w, int32 h);

		/// @brief 左上の位置と大きさでシザー矩形を設定します。
		/// @param x 左端の X 座標（ピクセル）
		/// @param y 上端の Y 座標（ピクセル）
		/// @param size 大きさ（ピクセル）
		[[nodiscard]]
		ScopedScissorRect2D(int32 x, int32 y, Size size);

		/// @brief 左上の位置と大きさでシザー矩形を設定します。
		/// @param pos 左上の位置（ピクセル）
		/// @param size 大きさ（ピクセル）
		[[nodiscard]]
		ScopedScissorRect2D(Point pos, Size size);

		/// @brief シザー矩形の復元を引き継ぎます。
		/// @param other ムーブ元。以後は破棄しても描画状態を変更しません。
		[[nodiscard]]
		ScopedScissorRect2D(ScopedScissorRect2D&& other) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	(destructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief このスコープで変更したシザー矩形を元に戻します。
		~ScopedScissorRect2D();

		////////////////////////////////////////////////////////////////
		//
		//	(deleted)
		//
		////////////////////////////////////////////////////////////////

		ScopedScissorRect2D(const ScopedScissorRect2D&) = delete;

		ScopedScissorRect2D& operator =(const ScopedScissorRect2D&) = delete;

	private:

		Optional<Optional<Rect>> m_oldScissorRect;

		void clear() noexcept;
	};
}

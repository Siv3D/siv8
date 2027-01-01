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
# include "Optional.hpp"
# include "2DShapes.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	ScopedCullingRect2D
	//
	////////////////////////////////////////////////////////////////

	/// @brief スコープ内で範囲外の描画を省くための矩形を設定し、破棄時に以前の設定を復元します。
	/// @remark 矩形はビューポート左上を原点とするローカル・カメラ変換後の描画座標で指定します。
	/// 高解像度のシーンでも通常は `Scene::Rect()` を使います。後でぼかす場合はその分だけ範囲を広げます。
	/// @remark Trail や TrailMotion の描画と Graphics2D::IsCulled() で使われます。
	/// 対応しない描画には影響しません。範囲外の画素を切り抜くには ScopedScissorRect2D を使います。
	/// @remark 入れ子では内側の設定を使います。ScopedViewport2D や ScopedRenderTarget2D で
	/// ビューポートや描画先を設定すると一時的に解除されるため、必要に応じて内側で指定します。
	/// @code
	/// const ScopedCullingRect2D culling{ Scene::Rect() };
	/// const auto transform = camera.createTransformer();
	/// trail.draw(12, Palette::Cyan);
	/// if (not Graphics2D::IsCulled(bounds))
	/// {
	///     mesh.draw();
	/// }
	/// @endcode
	/// @see Graphics2D::GetCullingRect(), Graphics2D::IsCulled()
	class ScopedCullingRect2D
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 描画状態を変更しないスコープを作成します。
		[[nodiscard]]
		ScopedCullingRect2D() = default;

		/// @brief カリングを一時的に解除します。
		[[nodiscard]]
		explicit ScopedCullingRect2D(None_t);

		/// @brief カリング矩形を設定します。
		/// @param rect 判定に使う矩形。幅または高さが 0 以下なら空範囲、`none` ならカリングを解除します。
		[[nodiscard]]
		explicit ScopedCullingRect2D(const Optional<RectF>& rect);

		/// @brief 復元の責任を引き継ぎます。移動元の破棄では設定を変更しません。
		[[nodiscard]]
		ScopedCullingRect2D(ScopedCullingRect2D&& other) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	(destructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 以前のカリング設定を復元します。
		~ScopedCullingRect2D();

		////////////////////////////////////////////////////////////////
		//
		//	(deleted)
		//
		////////////////////////////////////////////////////////////////

		ScopedCullingRect2D(const ScopedCullingRect2D&) = delete;

		ScopedCullingRect2D& operator =(const ScopedCullingRect2D&) = delete;

	private:

		Optional<Optional<RectF>> m_oldCullingRect;
	};
}

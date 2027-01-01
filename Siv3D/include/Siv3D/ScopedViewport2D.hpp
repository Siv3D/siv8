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
# include "ScopedCullingRect2D.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	ScopedViewport2D
	//
	////////////////////////////////////////////////////////////////

	/// @brief スコープ内の 2D 描画の原点と描画範囲をビューポートで設定します。
	/// @remark 描画先の左上を基準に、位置と正の幅・高さをピクセル単位で指定します。
	/// 高解像度のシーンでは、描画先のピクセル数を Graphics2D::GetRenderTargetSize() で取得できます。
	/// @remark 描画変換がなければビューポートの左上が描画座標 (0, 0) です。シーン全体が矩形に合わせて縮小されることはありません。
	/// @remark 入れ子では内側の設定が優先され、破棄時に直前の設定に戻ります。ScopedRenderTarget2D の開始時は新しい描画先全体になります。
	/// @remark ビューポートを設定すると、スコープ内ではカリング矩形が一時的に解除されます。
	/// @par 円の左半分だけを塗り、枠は全周に描く例
	/// @code
	/// # include <Siv3D.hpp>
	///
	/// void Main()
	/// {
	/// 	Scene::Configure(SceneConfig::Fixed({ 800, 600 }));
	///
	/// 	while (System::Update())
	/// 	{
	/// 		const ScopedViewport2D viewport{ 200, 150, 400, 300 };
	/// 		Rect{ 400, 300 }.draw(ColorF{ 0.2 });
	/// 		const Circle circle{ 200, 150, 100 }; // 描画先では中心が (400, 300)
	/// 		{
	/// 			const ScopedScissorRect2D clip{ 200, 150, 200, 300 };
	/// 			circle.draw(Palette::Skyblue);
	/// 		}
	/// 		circle.drawFrame(3, Palette::Orange);
	/// 	}
	/// }
	/// @endcode
	/// @see ScopedScissorRect2D, ScopedCullingRect2D, Graphics2D::GetViewport()
	class ScopedViewport2D
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 描画状態を変更しないスコープを作成します。
		[[nodiscard]]
		ScopedViewport2D() = default;

		/// @brief ビューポートを設定します。
		/// @param viewport 描画先のピクセル座標での矩形。`none` は描画先全体を使います。
		[[nodiscard]]
		explicit ScopedViewport2D(const Optional<Rect>& viewport);

		/// @brief 描画先の左上から指定した大きさのビューポートを設定します。
		/// @param w 幅（ピクセル）
		/// @param h 高さ（ピクセル）
		[[nodiscard]]
		ScopedViewport2D(int32 w, int32 h);

		/// @brief 描画先の左上から指定した大きさのビューポートを設定します。
		/// @param size 大きさ（ピクセル）
		[[nodiscard]]
		ScopedViewport2D(Size size);

		/// @brief 左上の位置と大きさでビューポートを設定します。
		/// @param x 左端の X 座標（ピクセル）
		/// @param y 上端の Y 座標（ピクセル）
		/// @param w 幅（ピクセル）
		/// @param h 高さ（ピクセル）
		[[nodiscard]]
		ScopedViewport2D(int32 x, int32 y, int32 w, int32 h);

		/// @brief 左上の位置と大きさでビューポートを設定します。
		/// @param pos 左上の位置（ピクセル）
		/// @param w 幅（ピクセル）
		/// @param h 高さ（ピクセル）
		[[nodiscard]]
		ScopedViewport2D(Point pos, int32 w, int32 h);

		/// @brief 左上の位置と大きさでビューポートを設定します。
		/// @param x 左端の X 座標（ピクセル）
		/// @param y 上端の Y 座標（ピクセル）
		/// @param size 大きさ（ピクセル）
		[[nodiscard]]
		ScopedViewport2D(int32 x, int32 y, Size size);

		/// @brief 左上の位置と大きさでビューポートを設定します。
		/// @param pos 左上の位置（ピクセル）
		/// @param size 大きさ（ピクセル）
		[[nodiscard]]
		ScopedViewport2D(Point pos, Size size);

		/// @brief ビューポートの復元を引き継ぎます。
		/// @param other ムーブ元。以後は破棄しても描画状態を変更しません。
		[[nodiscard]]
		ScopedViewport2D(ScopedViewport2D&& other) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	(destructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief このスコープで変更したビューポートを元に戻します。
		~ScopedViewport2D();

		////////////////////////////////////////////////////////////////
		//
		//	(deleted)
		//
		////////////////////////////////////////////////////////////////

		ScopedViewport2D(const ScopedViewport2D&) = delete;

		ScopedViewport2D& operator =(const ScopedViewport2D&) = delete;

	private:

		Optional<Optional<Rect>> m_oldViewport;

		ScopedCullingRect2D m_culling;
	};
}

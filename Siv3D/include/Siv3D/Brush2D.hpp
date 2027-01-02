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
# include <concepts>
# include <memory>
# include <type_traits>
# include <utility>
# include <variant>
# include "Array.hpp"
# include "Pattern/PatternParameters.hpp"

namespace s3d
{
	enum class ColorInterpolation : uint8;

	/// @brief 図形の塗りや枠、線に使う模様または多色グラデーションです。
	/// @remark 模様は作成時の値を保持し、多色グラデーションは配色を共有します。作成元を破棄した後も使えます。
	/// @remark 位置は図形の移動量を含む描画座標で指定します。ローカル・カメラ変換は図形と一緒に受けます。
	/// Mesh2D::draw() では map を指定して、UV に対応する座標で塗ることもできます。
	/// @remark 模様を繰り返し描くときは Brush2D を一度作って再利用すると、変換やパラメータのコピーを省けます。
	/// @remark 多色グラデーションは専用シェーダーを使うため、ScopedCustomShader2D の指定はその描画に適用されません。
	/// @code
	/// const Brush2D dots = Pattern::PolkaDot{};
	/// Circle{ 100, 100, 60 }.draw(dots);
	/// RectF{ 200, 40, 120, 120 }.drawFrame(12, dots);
	/// @endcode
	/// @see PatternParameters, GradientRamp
	class Brush2D
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 組み込みの模様や変換済みの描画パラメータからブラシを作成します。
		/// @param pattern PatternParameters またはそれに暗黙変換できる模様
		template <class P> requires std::convertible_to<P, PatternParameters>
		[[nodiscard]]
		Brush2D(P&& pattern) noexcept(std::is_nothrow_convertible_v<P, PatternParameters>);

		// 移動元も有効なブラシとして使えるよう、配色の共有を維持する。
		Brush2D(const Brush2D&) noexcept = default;

		Brush2D& operator =(const Brush2D&) noexcept = default;

	private:

		friend class GradientRamp;

		template <class Renderer>
		friend class Renderer2DDrawing;

		struct Gradient
		{
			Float4 placement;
			std::shared_ptr<const Array<Float4>> data;
			ColorInterpolation interpolation;
		};

		std::variant<PatternParameters, Gradient> m_data;

		Brush2D(const std::shared_ptr<const Array<Float4>>& data, ColorInterpolation interpolation, const Float4& placement) noexcept;

		[[nodiscard]]
		const Float4& vertexData() const noexcept;
	};
}

# include "detail/Brush2D.ipp"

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
# include <array>
# include <cmath>
# include "../Common.hpp"
# include "../PointsAndVectors.hpp"
# include "../Colors.hpp"
# include "../Mat3x2.hpp"
# include "PatternType.hpp"

namespace s3d
{
	namespace detail
	{
		// Rotate and scale about a drawing-space origin, rounding only the final coefficients.
		[[nodiscard]]
		inline Mat3x2 MakePatternUVTransform(const Vec2 origin, const double angle, const double invX, const double invY, const Vec2 offset = { 0, 0 }) noexcept
		{
			const double c = std::cos(angle);
			const double s = std::sin(angle);
			return{
				static_cast<float>(c * invX), static_cast<float>(-s * invY),
				static_cast<float>(s * invX), static_cast<float>(c * invY),
				static_cast<float>(-(origin.x * c + origin.y * s) * invX - offset.x),
				static_cast<float>(-(-origin.x * s + origin.y * c) * invY - offset.y) };
		}

		[[nodiscard]]
		inline Mat3x2 MakePatternUVTransform(const Vec2 origin, const double angle, const double invPitch, const Vec2 offset = { 0, 0 }) noexcept
		{
			return MakePatternUVTransform(origin, angle, invPitch, invPitch, offset);
		}

		// Keep every seed bit in finite, exactly representable floats.
		[[nodiscard]]
		inline constexpr Float2 PackPatternSeed(const uint32 seed) noexcept
		{
			return{ static_cast<float>(seed & 0xFFFFu), static_cast<float>(seed >> 16) };
		}
	}

	/// @brief 図形の塗りつぶしや枠に使用する模様の描画パラメータです。
	/// @pre 組み込みの模様には、各項目の範囲を満たす有限値を指定してください。
	/// @remark ローカル・カメラ変換前の共通の描画座標を基準とし、模様も図形と同じ変換を受けます。
	/// 図形ごとの原点は設定されません。図形の座標自体を変更する操作は、模様の原点を移動しません。
	/// @remark `origin` と `offset` を併用できる模様では、`origin` を描画座標で指定し、
	/// そこから模様の軸に沿って `offset` だけずらします。`offset` の 1 は `scale` と同じ長さです。
	/// @remark 組み込みの模様は、背景色を透明にしても図形全体で計算されます。
	/// 例えば円周上に目盛りを描くには、`Circle::drawFrame()` に `Pattern::Burst` を渡すと、枠の内側の計算を省けます。
	/// @remark 同じ模様を多くの図形に使う場合は、Brush2D に一度変換して再利用すると、
	/// 図形ごとの変換処理やパラメータのコピーを省けます。
	/// @remark 組み込み Pattern ピクセルシェーダとカスタム頂点シェーダを組み合わせる場合、
	/// 出力の float2 uv にローカル・カメラ変換前の描画座標を渡します。
	/// Mesh2D::draw() に map を指定した場合は、代わりに頂点の UV をそのまま渡します。
	/// ピクセルシェーダだけを置き換えた場合も、uv には同じ規則で座標が渡されます。
	struct PatternParameters
	{
		Float4 primaryColor{ 1.0f, 1.0f, 1.0f, 1.0f };

		Float4 backgroundColor{ 0.0f, 0.0f, 0.0f, 0.0f };

		/// @brief 模様の基準座標を、模様を評価する UV 座標に変換する行列です。
		Mat3x2 uvTransform = Mat3x2::Identity();

		float param0 = 0.0f;

		float param1 = 0.0f;

		PatternType type = PatternType::PolkaDot;

		/// @brief 模様固有の追加パラメータです。
		/// @remark 組み込みの模様では Halftone, Wave, Truchet, DashedGrid, Brick, PixelTile, Motif, Scales, PolarGrid が使用します。
		Float4 extraParams{ 0.0f, 0.0f, 0.0f, 0.0f };

		/// @brief UV 変換・模様固有のパラメータ・背景色をシェーダ定数用に格納します。
		/// @return { m11, m12, m31, m32 }, { m21, m22, param0, param1 }, backgroundColor, extraParams の 4 要素。primaryColor と type は含みません。
		[[nodiscard]]
		constexpr std::array<Float4, 4> toFloat4Array() const noexcept;

	};
}

# include "PatternParameters.ipp"

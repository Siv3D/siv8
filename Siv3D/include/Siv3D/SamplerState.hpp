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
# include <bit>
# include "Common.hpp"
# include "TextureAddressMode.hpp"
# include "TextureFilter.hpp"
# include "CompareFunction.hpp"
# include "SamplerBorderColor.hpp"
# include "SamplerStateBuilder.hpp"
# include "String.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	SamplerState
	//
	////////////////////////////////////////////////////////////////

	/// @brief テクスチャ座標が範囲外のときの処理や、拡大・縮小時の補間方法をまとめた設定です。
	/// @remark ドット絵をくっきり拡大するには `ClampNearest`、滑らかに拡大するには `ClampLinear`、
	/// UV 座標が 0～1 の範囲外でも画像を繰り返すには `RepeatLinear` などが使えます。
	/// @remark プリセットは SamplerStateBuilder です。例えば `SamplerState::RepeatLinear.magFilter(TextureFilter::Nearest)` で拡大時だけ最近傍補間にできます。
	/// @see ScopedRenderStates2D
	struct SamplerState
	{
		/// @brief U 座標の範囲外の扱い
		TextureAddressMode uAddressMode	: 4 = TextureAddressMode::Clamp;

		/// @brief V 座標の範囲外の扱い
		TextureAddressMode vAddressMode	: 4 = TextureAddressMode::Clamp;

		/// @brief W 座標の範囲外の扱い
		TextureAddressMode wAddressMode	: 4 = TextureAddressMode::Clamp;

		/// @brief 縮小時のフィルタ
		TextureFilter minFilter			: 1 = TextureFilter::Linear;

		/// @brief 拡大時のフィルタ
		TextureFilter magFilter			: 1 = TextureFilter::Linear;

		/// @brief ミップレベル間のフィルタ
		TextureFilter mipFilter			: 2 = TextureFilter::Linear;

		/// @brief 異方性フィルタリングの最大異方性。1 で無効
		/// @remark 異方性フィルタリングを使う場合は、縮小・拡大・ミップレベル間のフィルタをすべて `TextureFilter::Linear` にしてください。
		uint8 maxAnisotropy					= 1;

		/// @brief 比較サンプリング用の比較関数
		CompareFunction compareFunction	: 4 = CompareFunction::Never;

		/// @brief アドレスモードが `TextureAddressMode::BorderColor` のときに範囲外で使う色
		SamplerBorderColor borderColor	: 4	= SamplerBorderColor::TransparentBlack;

		/// @brief 使用するミップレベルの下限。0 は元の解像度
		float minLOD						= 0.0f;

		/// @brief asValue() が返すビット表現の型
		using storage_type = uint64;

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief サンプラーステートを作成します。引数を省略すると `ClampLinear` と同じ設定になります。
		/// @param _uAddressMode U 座標の範囲外の扱い
		/// @param _vAddressMode V 座標の範囲外の扱い
		/// @param _wAddressMode W 座標の範囲外の扱い
		/// @param _minFilter 縮小時のフィルタ
		/// @param _magFilter 拡大時のフィルタ
		/// @param _mipFilter ミップレベル間のフィルタ
		/// @param _maxAnisotropy 異方性フィルタリングの最大異方性
		/// @param _compareFunction 比較サンプリング用の比較関数
		/// @param _borderColor アドレスモードが `TextureAddressMode::BorderColor` のときに範囲外で使う色
		/// @param _minLOD 使用するミップレベルの下限
		[[nodiscard]]
		explicit constexpr SamplerState(
			TextureAddressMode _uAddressMode = TextureAddressMode::Clamp,
			TextureAddressMode _vAddressMode = TextureAddressMode::Clamp,
			TextureAddressMode _wAddressMode = TextureAddressMode::Clamp,
			TextureFilter _minFilter = TextureFilter::Linear,
			TextureFilter _magFilter = TextureFilter::Linear,
			TextureFilter _mipFilter = TextureFilter::Linear,
			uint8 _maxAnisotropy = 1,
			CompareFunction _compareFunction = CompareFunction::Never,
			SamplerBorderColor _borderColor = SamplerBorderColor::TransparentBlack,
			float _minLOD = 0.0f
		) noexcept;

		/// @brief ビルダーの全設定を引き継いでサンプラーステートを作成します。
		/// @param builder `SamplerState::ClampNearest` などのプリセット、または設定を変更したビルダー
		/// @remark `SamplerState` を受け取る関数にはビルダーをそのまま渡せます。
		[[nodiscard]]
		constexpr SamplerState(const SamplerStateBuilder& builder) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	(constant)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 繰り返し、最近傍補間
		static constexpr SamplerStateBuilder RepeatNearest{
			TextureAddressMode::Repeat, TextureAddressMode::Repeat, TextureAddressMode::Repeat,
			TextureFilter::Nearest, TextureFilter::Nearest, TextureFilter::Nearest };

		/// @brief 繰り返し、線形補間
		static constexpr SamplerStateBuilder RepeatLinear{
			TextureAddressMode::Repeat, TextureAddressMode::Repeat, TextureAddressMode::Repeat,
			TextureFilter::Linear, TextureFilter::Linear, TextureFilter::Linear };

		/// @brief 繰り返し、異方性フィルタリング（最大異方性 4）
		static constexpr SamplerStateBuilder RepeatAnisotropic{
			TextureAddressMode::Repeat, TextureAddressMode::Repeat, TextureAddressMode::Repeat,
			TextureFilter::Linear, TextureFilter::Linear, TextureFilter::Linear, 4 };

		/// @brief 反転を交互に繰り返し、最近傍補間
		static constexpr SamplerStateBuilder MirrorNearest{
			TextureAddressMode::Mirror, TextureAddressMode::Mirror, TextureAddressMode::Mirror,
			TextureFilter::Nearest, TextureFilter::Nearest, TextureFilter::Nearest };

		/// @brief 反転を交互に繰り返し、線形補間
		static constexpr SamplerStateBuilder MirrorLinear{
			TextureAddressMode::Mirror, TextureAddressMode::Mirror, TextureAddressMode::Mirror,
			TextureFilter::Linear, TextureFilter::Linear, TextureFilter::Linear };

		/// @brief 反転を交互に繰り返し、異方性フィルタリング（最大異方性 4）
		static constexpr SamplerStateBuilder MirrorAnisotropic{
			TextureAddressMode::Mirror, TextureAddressMode::Mirror, TextureAddressMode::Mirror,
			TextureFilter::Linear, TextureFilter::Linear, TextureFilter::Linear, 4 };

		/// @brief 端の色を延長、最近傍補間
		static constexpr SamplerStateBuilder ClampNearest{
			TextureAddressMode::Clamp, TextureAddressMode::Clamp, TextureAddressMode::Clamp,
			TextureFilter::Nearest, TextureFilter::Nearest, TextureFilter::Nearest };

		/// @brief 端の色を延長、線形補間
		static constexpr SamplerStateBuilder ClampLinear{
			TextureAddressMode::Clamp, TextureAddressMode::Clamp, TextureAddressMode::Clamp,
			TextureFilter::Linear, TextureFilter::Linear, TextureFilter::Linear };

		/// @brief 端の色を延長、異方性フィルタリング（最大異方性 4）
		static constexpr SamplerStateBuilder ClampAnisotropic{
			TextureAddressMode::Clamp, TextureAddressMode::Clamp, TextureAddressMode::Clamp,
			TextureFilter::Linear, TextureFilter::Linear, TextureFilter::Linear, 4 };

		/// @brief 範囲外に境界色を適用、最近傍補間
		static constexpr SamplerStateBuilder BorderNearest{
			TextureAddressMode::BorderColor, TextureAddressMode::BorderColor, TextureAddressMode::BorderColor,
			TextureFilter::Nearest, TextureFilter::Nearest, TextureFilter::Nearest };

		/// @brief 範囲外に境界色を適用、線形補間
		static constexpr SamplerStateBuilder BorderLinear{
			TextureAddressMode::BorderColor, TextureAddressMode::BorderColor, TextureAddressMode::BorderColor,
			TextureFilter::Linear, TextureFilter::Linear, TextureFilter::Linear };

		/// @brief 範囲外に境界色を適用、異方性フィルタリング（最大異方性 4）
		static constexpr SamplerStateBuilder BorderAnisotropic{
			TextureAddressMode::BorderColor, TextureAddressMode::BorderColor, TextureAddressMode::BorderColor,
			TextureFilter::Linear, TextureFilter::Linear, TextureFilter::Linear, 4 };

		/// @brief 一度反転して端の色を延長、最近傍補間
		static constexpr SamplerStateBuilder MirrorClampNearest{
			TextureAddressMode::MirrorClamp, TextureAddressMode::MirrorClamp, TextureAddressMode::MirrorClamp,
			TextureFilter::Nearest, TextureFilter::Nearest, TextureFilter::Nearest };

		/// @brief 一度反転して端の色を延長、線形補間
		static constexpr SamplerStateBuilder MirrorClampLinear{
			TextureAddressMode::MirrorClamp, TextureAddressMode::MirrorClamp, TextureAddressMode::MirrorClamp,
			TextureFilter::Linear, TextureFilter::Linear, TextureFilter::Linear };

		/// @brief 一度反転して端の色を延長、異方性フィルタリング（最大異方性 4）
		static constexpr SamplerStateBuilder MirrorClampAnisotropic{
			TextureAddressMode::MirrorClamp, TextureAddressMode::MirrorClamp, TextureAddressMode::MirrorClamp,
			TextureFilter::Linear, TextureFilter::Linear, TextureFilter::Linear, 4 };

		/// @brief 2D 描画の既定値（`ClampLinear`）
		static constexpr SamplerStateBuilder Default2D = ClampLinear;

		/// @brief 3D 描画の既定値（`RepeatAnisotropic`）
		static constexpr SamplerStateBuilder Default3D = RepeatAnisotropic;

		////////////////////////////////////////////////////////////////
		//
		//	asValue
		//
		////////////////////////////////////////////////////////////////

		/// @brief サンプラーステートのビット表現を返します。
		/// @return すべての設定を含む 64 ビットの値
		[[nodiscard]]
		constexpr storage_type asValue() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	format
		//
		////////////////////////////////////////////////////////////////

		/// @brief 各設定を文字列にします。
		/// @return 設定名と値を並べた複数行の文字列
		[[nodiscard]]
		String format() const;

		////////////////////////////////////////////////////////////////
		//
		//	operator ==
		//
		////////////////////////////////////////////////////////////////

		/// @brief 2 つのサンプラーステートをビット単位で比較します。
		/// @param lhs 比較する設定
		/// @param rhs 比較するもう一方の設定
		/// @return ビット表現が一致する場合は `true`
		[[nodiscard]]
		friend constexpr bool operator ==(const SamplerState& lhs, const SamplerState& rhs) noexcept
		{
			if consteval
			{
				return ((lhs.uAddressMode == rhs.uAddressMode)
					&& (lhs.vAddressMode == rhs.vAddressMode)
					&& (lhs.wAddressMode == rhs.wAddressMode)
					&& (lhs.minFilter == rhs.minFilter)
					&& (lhs.magFilter == rhs.magFilter)
					&& (lhs.mipFilter == rhs.mipFilter)
					&& (lhs.maxAnisotropy == rhs.maxAnisotropy)
					&& (lhs.compareFunction == rhs.compareFunction)
					&& (lhs.borderColor == rhs.borderColor)
					&& (std::bit_cast<uint32>(lhs.minLOD) == std::bit_cast<uint32>(rhs.minLOD)));
			}

			return (lhs.asValue() == rhs.asValue());
		}

		////////////////////////////////////////////////////////////////
		//
		//	Invalid
		//
		////////////////////////////////////////////////////////////////

		/// @brief 無効なサンプラーステートを返します。
		/// @return 描画には使用できない無効値
		[[nodiscard]]
		static constexpr SamplerState Invalid();

		////////////////////////////////////////////////////////////////
		//
		//	Formatter
		//
		////////////////////////////////////////////////////////////////

		/// @brief 整形用のバッファにサンプラーステートの文字列表現を追加します。
		/// @param formatData 追加先
		/// @param value 文字列に変換する設定
		friend void Formatter(FormatData& formatData, const SamplerState& value);
	};

	static_assert(sizeof(SamplerState) == sizeof(SamplerState::storage_type));
}

////////////////////////////////////////////////////////////////
//
//	std::hash
//
////////////////////////////////////////////////////////////////

template <>
struct std::hash<s3d::SamplerState>
{
	[[nodiscard]]
	size_t operator ()(const s3d::SamplerState& value) const noexcept
	{
		return s3d::BitwiseHash(&value, sizeof(value));
	}
};

# include "detail/SamplerState.ipp"

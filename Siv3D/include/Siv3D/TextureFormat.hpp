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
# include "TexturePixelFormat.hpp"
# include "StringView.hpp"
# include "PointsAndVectors.hpp"

namespace s3d
{
	/// @brief テクスチャの画素形式と、その形式のチャンネル数やデータサイズを調べるための型です。
	/// @remark `TextureFormat::R8G8B8A8_Unorm` などの定数は TexturePixelFormat の列挙値で、TextureFormat に暗黙変換できます。
	/// @remark 各描画 API の形式番号は、使用中の GPU がその形式に対応していることを保証しません。
	class TextureFormat
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画素形式を `Unknown` で初期化します。
		[[nodiscard]]
		TextureFormat() = default;

		/// @brief 列挙値からテクスチャの画素形式を作成します。
		/// @param value TexturePixelFormat に定義された列挙値
		[[nodiscard]]
		constexpr TextureFormat(TexturePixelFormat value) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	value
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画素形式の列挙値を返します。
		/// @return 保持している TexturePixelFormat
		[[nodiscard]]
		constexpr TexturePixelFormat value() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	name
		//
		////////////////////////////////////////////////////////////////

		/// @brief フォーマットの名前を返します。
		/// @return `TexturePixelFormat` の列挙名。例えば `R8G8_Unorm` では `U"R8G8_Unorm"`
		[[nodiscard]]
		StringView name() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	DXGIFormat
		//
		////////////////////////////////////////////////////////////////

		/// @brief Direct3D での画素形式を返します。
		/// @return `DXGI_FORMAT` の値。`Unknown` の場合は 0
		[[nodiscard]]
		int32 DXGIFormat() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	MTLPixelFormat
		//
		////////////////////////////////////////////////////////////////

		/// @brief Metal での画素形式を返します。
		/// @return `MTLPixelFormat` の値。`Unknown` の場合は 0
		[[nodiscard]]
		uint32 MTLPixelFormat() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	GLInternalFormat
		//
		////////////////////////////////////////////////////////////////

		/// @brief OpenGL での内部形式を返します。
		/// @return `internalformat` の値。`Unknown` の場合は 0
		[[nodiscard]]
		int32 GLInternalFormat() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	GLFormat
		//
		////////////////////////////////////////////////////////////////

		/// @brief OpenGL での画素データの形式を返します。
		/// @return `format` の値。`Unknown` の場合は 0
		[[nodiscard]]
		int32 GLFormat() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	GLType
		//
		////////////////////////////////////////////////////////////////

		/// @brief OpenGL での画素データの型を返します。
		/// @return `type` の値。`Unknown` の場合は 0
		[[nodiscard]]
		int32 GLType() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	WGPUFormat
		//
		////////////////////////////////////////////////////////////////

		/// @brief WebGPU での画素形式を返します。
		/// @return テクスチャ形式の値。`Unknown` の場合は 0
		[[nodiscard]]
		int32 WGPUFormat() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	pixelSize
		//
		////////////////////////////////////////////////////////////////

		/// @brief 1 ピクセル当たりのサイズ（バイト）を返します。
		/// @return 非圧縮形式の 1 ピクセル当たりのバイト数。BCn または `Unknown` の場合は 0
		/// @see blockSize(), packedDataSize()
		[[nodiscard]]
		uint32 pixelSize() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	channelCount
		//
		////////////////////////////////////////////////////////////////

		/// @brief チャンネル数を返します。
		/// @return チャンネル数。`Unknown` の場合は 0
		[[nodiscard]]
		uint32 channelCount() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isSRGB
		//
		////////////////////////////////////////////////////////////////

		/// @brief sRGB 形式かを調べます。
		/// @return `R8G8B8A8_Unorm_SRGB` または BC1、BC3、BC7 の sRGB 形式の場合は `true`、それ以外の場合は `false`
		[[nodiscard]]
		bool isSRGB() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isBCn
		//
		////////////////////////////////////////////////////////////////

		/// @brief BCn ブロック圧縮形式かを返します。
		/// @return BC1、BC3、BC4、BC5、BC7 のいずれかの場合は `true`
		[[nodiscard]]
		bool isBCn() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isFloat32
		//
		////////////////////////////////////////////////////////////////

		/// @brief 各成分が 32 ビット浮動小数点数の形式かを返します。
		/// @return `R32_Float`、`R32G32_Float`、`R32G32B32A32_Float` のいずれかの場合は `true`
		[[nodiscard]]
		constexpr bool isFloat32() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	packedRowBytes, packedDataSize
		//
		////////////////////////////////////////////////////////////////

		/// @brief 行パディングを含まない 1 行のバイト数を返します。
		/// @param width 幅（ピクセル）
		/// @return バイト数。幅が 0、不明な形式、size_t で表現できない場合は 0
		/// @remark BCn では幅をブロック単位に切り上げた 1 ブロック行のバイト数です。GPU 転送先のアライメントは含みません。
		[[nodiscard]]
		size_t packedRowBytes(uint32 width) const noexcept;

		/// @brief 行パディングを含まない画像データのバイト数を返します。
		/// @param size サイズ（ピクセル）
		/// @return バイト数。非正サイズ、不明な形式、size_t で表現できない場合は 0
		/// @remark BCn では幅と高さをブロック単位に切り上げます。GPU リソースの確保量ではありません。
		[[nodiscard]]
		size_t packedDataSize(Size size) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	bytesPerRow
		//
		////////////////////////////////////////////////////////////////

		/// @brief 非圧縮形式では 4 バイト境界に揃えた行サイズ、BCn では 1 ブロック行のバイト数を返します。
		/// @param width 幅（ピクセル）
		/// @return 行サイズ（バイト）
		/// @see packedRowBytes()
		[[nodiscard]]
		uint32 bytesPerRow(uint32 width) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	blockSize
		//
		////////////////////////////////////////////////////////////////

		/// @brief 1 ブロックのサイズをバイト単位で返します。
		/// @return BCn では 4×4 ピクセルの圧縮データのバイト数（BC1・BC4 は 8、それ以外は 16）。非圧縮形式と `Unknown` では pixelSize() と同じ値
		[[nodiscard]]
		uint32 blockSize() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator ==
		//
		////////////////////////////////////////////////////////////////

		/// @brief 2 つの画素形式が同じかを調べます。
		/// @param lhs 比較する画素形式
		/// @param rhs 比較するもう一方の画素形式
		/// @return 列挙値が等しい場合は `true`。例えば `R8G8B8A8_Unorm` と `R8G8B8A8_Unorm_SRGB` は異なる形式です。
		[[nodiscard]]
		friend constexpr bool operator ==(TextureFormat lhs, TextureFormat rhs) noexcept
		{
			return (lhs.value() == rhs.value());
		}

		////////////////////////////////////////////////////////////////
		//
		//	operator <=>
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画素形式を列挙値の順に比較します。
		/// @param lhs 比較する画素形式
		/// @param rhs 比較するもう一方の画素形式
		/// @return `lhs.value() <=> rhs.value()` の結果
		[[nodiscard]]
		friend constexpr auto operator <=>(TextureFormat lhs, TextureFormat rhs) noexcept
		{
			return (lhs.value() <=> rhs.value());
		}

		////////////////////////////////////////////////////////////////
		//
		//	(constant)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 不明な画素形式
		static constexpr TexturePixelFormat Unknown				= TexturePixelFormat::Unknown;

		/// @brief R の 8 ビット符号なし正規化整数
		static constexpr TexturePixelFormat R8_Unorm			= TexturePixelFormat::R8_Unorm;

		/// @brief RG 各 8 ビットの符号なし正規化整数
		static constexpr TexturePixelFormat R8G8_Unorm			= TexturePixelFormat::R8G8_Unorm;

		/// @brief R の 16 ビット浮動小数点数
		static constexpr TexturePixelFormat R16_Float			= TexturePixelFormat::R16_Float;

		/// @brief RGBA 各 8 ビットの符号なし正規化整数
		static constexpr TexturePixelFormat R8G8B8A8_Unorm		= TexturePixelFormat::R8G8B8A8_Unorm;

		/// @brief RGBA 各 8 ビットの符号なし正規化整数。RGB は sRGB
		static constexpr TexturePixelFormat R8G8B8A8_Unorm_SRGB = TexturePixelFormat::R8G8B8A8_Unorm_SRGB;

		/// @brief RG 各 16 ビットの符号なし正規化整数
		static constexpr TexturePixelFormat R16G16_Unorm		= TexturePixelFormat::R16G16_Unorm;

		/// @brief RG 各 16 ビットの浮動小数点数
		static constexpr TexturePixelFormat R16G16_Float		= TexturePixelFormat::R16G16_Float;

		/// @brief R の 32 ビット浮動小数点数
		static constexpr TexturePixelFormat R32_Float			= TexturePixelFormat::R32_Float;

		/// @brief RGB 各 10 ビット、A 2 ビットの符号なし正規化整数
		static constexpr TexturePixelFormat R10G10B10A2_Unorm	= TexturePixelFormat::R10G10B10A2_Unorm;

		/// @brief R と G が各 11 ビット、B が 10 ビットの符号なし浮動小数点数
		static constexpr TexturePixelFormat R11G11B10_UFloat	= TexturePixelFormat::R11G11B10_UFloat;

		/// @brief RGBA 各 16 ビットの浮動小数点数
		static constexpr TexturePixelFormat R16G16B16A16_Float	= TexturePixelFormat::R16G16B16A16_Float;

		/// @brief RG 各 32 ビットの浮動小数点数
		static constexpr TexturePixelFormat R32G32_Float		= TexturePixelFormat::R32G32_Float;

		/// @brief RGBA 各 32 ビットの浮動小数点数
		static constexpr TexturePixelFormat R32G32B32A32_Float	= TexturePixelFormat::R32G32B32A32_Float;

		/// @brief RGBA の BC1 圧縮形式
		static constexpr TexturePixelFormat BC1_RGBA_Unorm		= TexturePixelFormat::BC1_RGBA_Unorm;

		/// @brief RGBA の BC1 圧縮形式。RGB は sRGB
		static constexpr TexturePixelFormat BC1_RGBA_Unorm_SRGB	= TexturePixelFormat::BC1_RGBA_Unorm_SRGB;

		/// @brief RGBA の BC3 圧縮形式
		static constexpr TexturePixelFormat BC3_RGBA_Unorm		= TexturePixelFormat::BC3_RGBA_Unorm;

		/// @brief RGBA の BC3 圧縮形式。RGB は sRGB
		static constexpr TexturePixelFormat BC3_RGBA_Unorm_SRGB	= TexturePixelFormat::BC3_RGBA_Unorm_SRGB;

		/// @brief R の BC4 圧縮形式
		static constexpr TexturePixelFormat BC4_R_Unorm			= TexturePixelFormat::BC4_R_Unorm;

		/// @brief RG の BC5 圧縮形式
		static constexpr TexturePixelFormat BC5_RG_Unorm		= TexturePixelFormat::BC5_RG_Unorm;

		/// @brief RGBA の BC7 圧縮形式
		static constexpr TexturePixelFormat BC7_RGBA_Unorm		= TexturePixelFormat::BC7_RGBA_Unorm;

		/// @brief RGBA の BC7 圧縮形式。RGB は sRGB
		static constexpr TexturePixelFormat BC7_RGBA_Unorm_SRGB = TexturePixelFormat::BC7_RGBA_Unorm_SRGB;

		////////////////////////////////////////////////////////////////
		//
		//	Formatter
		//
		////////////////////////////////////////////////////////////////

		/// @brief 整形用のバッファに画素形式の名前を追加します。
		/// @param formatData 追加先
		/// @param value 文字列に変換する画素形式
		friend void Formatter(FormatData& formatData, const TextureFormat& value);

	private:

		TexturePixelFormat m_value = TexturePixelFormat::Unknown;
	};
}

# include "detail/TextureFormat.ipp"

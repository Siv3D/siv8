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
# include "Colors.hpp"

namespace s3d
{
    namespace ImagePixel
    {
        /// @brief Image の画素に対する描画時の合成方式
        /// @remark Source Over では描画色は常に未乗算です。描き込み先のアルファ表現に合わせて合成方式を選びます。
        /// 図形の paint() と ImageDraw の既定は SourceOverPremultipliedDst です。
        /// @remark RGB は格納値の空間で合成し、色空間の変換は行いません。
        enum class BlendMode : uint8
        {
            /// @brief src で dst を置き換えます。
            /// @anchor image_overwrite_alpha
            /// @remark 図形の overwrite()、overwriteFrame() などは、指定した RGBA 値をそのまま書き込みます。
            /// アルファ乗算済みの画像に半透明色を上書きするには `color.premultiplied()` を渡します。
            /// 画素の一部だけを覆う場合は、被覆率に応じて RGBA 各成分を直接補間します。
            /// 例えば未乗算の画像に透明な黒を上書きすると、輪郭では RGB も暗くなります。
            Overwrite,

            /// @brief 未乗算の描画色を未乗算の描き込み先に Source Over 合成し、未乗算で格納します。
            SourceOverStraightDst,

            /// @brief 未乗算の描画色をアルファ乗算済みの描き込み先に Source Over 合成し、乗算済みで格納します。
            /// @remark 被覆率を反映したアルファを 8 ビットに丸め、RGB は描画色と背景の寄与を足してから丸めます。
            SourceOverPremultipliedDst,
        };

        //-------------------------------------------------------------------------
        //
        //  1 pixel operations
        //
        //-------------------------------------------------------------------------

        /// @brief dst を src で完全に置き換えます。
        /// @param src 書き込む色
        /// @param dst 現在の色。この関数では使用されません。
        /// @return src
        [[nodiscard]]
        constexpr Color Overwrite(Color src, Color dst) noexcept;

        /// @brief 未乗算の画素同士を Source Over 合成します。
        /// @param src 未乗算の描画色
        /// @param dst 未乗算の合成先の色
        /// @return 合成後の未乗算の色
        /// @see SourceOverPremultipliedDst(Color, Color)
        [[nodiscard]]
        constexpr Color SourceOverStraightDst(Color src, Color dst) noexcept;

        /// @brief 未乗算の描画色をアルファ乗算済みの画素に Source Over 合成します。
        /// @param src 未乗算の描画色
        /// @param dst アルファ乗算済みの合成先の色
        /// @return 合成後のアルファ乗算済みの色
        /// @code
        /// constexpr Color ink{ 255, 0, 0, 128 };
        /// constexpr Color background{ 0, 0, 128, 128 };
        /// constexpr Color result = ImagePixel::SourceOverPremultipliedDst(ink, background); // (128, 0, 64, 192)
        /// @endcode
        /// @see SourceOverStraightDst(Color, Color)
        [[nodiscard]]
        constexpr Color SourceOverPremultipliedDst(Color src, Color dst) noexcept;

        /// @brief dst が完全不透明であると仮定して、straight alpha の src を dst に Source Over 合成します。
        /// @param src 合成する色。straight alpha として扱われます。
        /// @param dst 合成先の色
        /// @return src を dst に Source Over 合成した色。戻り値の alpha は 255 です。
        /// @pre dst.a は 255 でなければなりません。
        [[nodiscard]]
        constexpr Color SourceOverAssumeOpaqueDst(Color src, Color dst) noexcept;

        /// @brief coverage に応じて dst から src へ線形補間します。
        /// @param src 補間先の色
        /// @param dst 補間元の色
        /// @param coverage 補間係数。0 で dst、255 で src
        /// @return dst と src を coverage で補間した色
        /// @remark alpha compositing ではなく、RGBA 各成分の値を補間します。
        [[nodiscard]]
        constexpr Color OverwriteWithCoverage(Color src, Color dst, uint8 coverage) noexcept;

        /// @brief 被覆率を描画色のアルファに掛けて、未乗算の画素に Source Over 合成します。
        /// @param src 未乗算の描画色
        /// @param dst 未乗算の合成先の色
        /// @param coverage 描画色のアルファに掛ける被覆率。0 で無効、255 で完全に有効
        /// @return 被覆率を反映して合成した未乗算の色
        [[nodiscard]]
        constexpr Color SourceOverStraightDstWithCoverage(Color src, Color dst, uint8 coverage) noexcept;

        /// @brief 被覆率を描画色のアルファに掛けて、アルファ乗算済みの画素に Source Over 合成します。
        /// @param src 未乗算の描画色
        /// @param dst アルファ乗算済みの合成先の色
        /// @param coverage 描画色のアルファに掛ける被覆率。0 で無効、255 で完全に有効
        /// @return 被覆率を反映して合成したアルファ乗算済みの色
        [[nodiscard]]
        constexpr Color SourceOverPremultipliedDstWithCoverage(Color src, Color dst, uint8 coverage) noexcept;

        /// @brief dst が完全不透明であると仮定して、coverage 適用後の src を Source Over 合成します。
        /// @param src 合成する色。straight alpha として扱われます。
        /// @param dst 合成先の色
        /// @param coverage src の alpha に掛ける coverage。0 で無効、255 で完全に有効
        /// @return coverage 適用後の src を dst に Source Over 合成した色。戻り値の alpha は 255 です。
        /// @pre dst.a は 255 でなければなりません。
        [[nodiscard]]
        constexpr Color SourceOverAssumeOpaqueDstWithCoverage(Color src, Color dst, uint8 coverage) noexcept;

        /// @brief 指定した合成方式で src を dst に適用します。
        /// @param blendMode 適用する合成方式
        /// @param src 適用する色
        /// @param dst 現在の色
        /// @return blendMode に従って src を dst に適用した色
        [[nodiscard]]
        constexpr Color Apply(BlendMode blendMode, Color src, Color dst) noexcept;

        /// @brief 指定した合成方式で、coverage を考慮して src を dst に適用します。
        /// @param blendMode 適用する合成方式
        /// @param src 適用する色
        /// @param dst 現在の色
        /// @param coverage 適用する coverage。0 で無効、255 で完全に有効
        /// @return blendMode と coverage に従って src を dst に適用した色
        [[nodiscard]]
        constexpr Color ApplyWithCoverage(BlendMode blendMode, Color src, Color dst, uint8 coverage) noexcept;

        //-------------------------------------------------------------------------
        //
        //  Contiguous pixel operations
        //
        //-------------------------------------------------------------------------

        /// @brief 複数の画素を src で完全に置き換えます。
        /// @param src 書き込む色
        /// @param dst 書き込み先の先頭ポインタ
        /// @param count 書き込む画素数
        /// @remark dst が nullptr または count が 0 の場合、この関数は何もしません。
        void Overwrite(Color src, Color* dst, size_t count) noexcept;

        /// @brief 連続する未乗算の画素に Source Over 合成します。
        /// @param src 未乗算の描画色
        /// @param dst 合成先の先頭ポインタ。結果も未乗算で格納します。
        /// @param count 合成する画素数
        /// @remark dst が nullptr または count が 0 の場合、この関数は何もしません。
        void SourceOverStraightDst(Color src, Color* dst, size_t count) noexcept;

        /// @brief 連続するアルファ乗算済みの画素に Source Over 合成します。
        /// @param src 未乗算の描画色
        /// @param dst 合成先の先頭ポインタ。結果も乗算済みで格納します。
        /// @param count 合成する画素数
        /// @remark dst が nullptr または count が 0 の場合、この関数は何もしません。
        void SourceOverPremultipliedDst(Color src, Color* dst, size_t count) noexcept;

        /// @brief 複数の完全不透明画素に対して、straight alpha の src を Source Over 合成します。
        /// @param src 合成する色。straight alpha として扱われます。
        /// @param dst 合成先の先頭ポインタ
        /// @param count 合成する画素数
        /// @pre 処理対象の各画素の alpha は 255 でなければなりません。
        /// @remark dst が nullptr または count が 0 の場合、この関数は何もしません。
        void SourceOverAssumeOpaqueDst(Color src, Color* dst, size_t count) noexcept;

        /// @brief 複数の画素に対して、coverage に応じて dst から src へ線形補間します。
        /// @param src 補間先の色
        /// @param dst 書き込み先の先頭ポインタ
        /// @param coverage 各画素に適用する coverage 配列。0 で現在値を維持、255 で src に置換
        /// @param count 処理する画素数
        /// @remark dst または coverage が nullptr の場合、この関数は何もしません。
        /// @remark count が 0 の場合、この関数は何もしません。
        /// @remark alpha compositing ではなく、RGBA 各成分の値を補間します。
        void OverwriteWithCoverage(Color src, Color* dst, const uint8* coverage, size_t count) noexcept;

        /// @brief 被覆率を反映し、連続する未乗算の画素に Source Over 合成します。
        /// @param src 未乗算の描画色
        /// @param dst 合成先の先頭ポインタ。結果も未乗算で格納します。
        /// @param coverage 各画素で描画色のアルファに掛ける被覆率の配列。0 で無効、255 で完全に有効
        /// @param count 処理する画素数
        /// @remark dst または coverage が nullptr の場合、この関数は何もしません。
        /// @remark count が 0 の場合、この関数は何もしません。
        void SourceOverStraightDstWithCoverage(Color src, Color* dst, const uint8* coverage, size_t count) noexcept;

        /// @brief 被覆率を反映し、連続するアルファ乗算済みの画素に Source Over 合成します。
        /// @param src 未乗算の描画色
        /// @param dst 合成先の先頭ポインタ。結果も乗算済みで格納します。
        /// @param coverage 各画素で描画色のアルファに掛ける被覆率の配列。0 で無効、255 で完全に有効
        /// @param count 処理する画素数
        /// @remark dst または coverage が nullptr、または count が 0 の場合、この関数は何もしません。
        void SourceOverPremultipliedDstWithCoverage(Color src, Color* dst, const uint8* coverage, size_t count) noexcept;

        /// @brief 複数の完全不透明画素に対して、coverage 適用後の src を Source Over 合成します。
        /// @param src 合成する色。straight alpha として扱われます。
        /// @param dst 合成先の先頭ポインタ
        /// @param coverage 各画素に適用する coverage 配列。0 で無効、255 で完全に有効
        /// @param count 処理する画素数
        /// @pre 処理対象の各画素の alpha は 255 でなければなりません。
        /// @remark dst または coverage が nullptr の場合、この関数は何もしません。
        /// @remark count が 0 の場合、この関数は何もしません。
        void SourceOverAssumeOpaqueDstWithCoverage(Color src, Color* dst, const uint8* coverage, size_t count) noexcept;

        /// @brief 指定した合成方式で、複数の画素に src を適用します。
        /// @param blendMode 適用する合成方式
        /// @param src 適用する色
        /// @param dst 書き込み先または合成先の先頭ポインタ
        /// @param count 処理する画素数
        /// @remark dst が nullptr または count が 0 の場合、この関数は何もしません。
        void Apply(BlendMode blendMode, Color src, Color* dst, size_t count) noexcept;

        /// @brief 指定した合成方式で、coverage を考慮して複数の画素に src を適用します。
        /// @param blendMode 適用する合成方式
        /// @param src 適用する色
        /// @param dst 書き込み先または合成先の先頭ポインタ
        /// @param coverage 各画素に適用する coverage 配列。0 で無効、255 で完全に有効
        /// @param count 処理する画素数
        /// @remark dst または coverage が nullptr の場合、この関数は何もしません。
        /// @remark count が 0 の場合、この関数は何もしません。
        void ApplyWithCoverage(BlendMode blendMode, Color src, Color* dst, const uint8* coverage, size_t count) noexcept;

        //-------------------------------------------------------------------------
        //
        //  Row / stride pixel operations
        //
        //-------------------------------------------------------------------------

        /// @brief 複数行の画素を src で完全に置き換えます。
        /// @param src 書き込む色
        /// @param dst 書き込み先の左上画素へのポインタ
        /// @param width 1 行あたりの処理画素数
        /// @param height 処理する行数
        /// @param dstStride 次の行へ進むための要素数。byte 数ではなく Color の個数です。
        /// @pre dst が nullptr ではなく width と height が 0 より大きい場合、dstStride は width 以上でなければなりません。
        /// @remark dst が nullptr、width が 0、または height が 0 の場合、この関数は何もしません。
        void OverwriteRows(Color src, Color* dst, size_t width, size_t height, size_t dstStride) noexcept;

        /// @brief 複数行の未乗算の画素に Source Over 合成します。
        /// @param src 未乗算の描画色
        /// @param dst 合成先の左上画素へのポインタ。結果も未乗算で格納します。
        /// @param width 1 行あたりの処理画素数
        /// @param height 処理する行数
        /// @param dstStride 次の行へ進むための要素数。byte 数ではなく Color の個数です。
        /// @pre dst が nullptr ではなく width と height が 0 より大きい場合、dstStride は width 以上でなければなりません。
        /// @remark dst が nullptr、width が 0、または height が 0 の場合、この関数は何もしません。
        void SourceOverStraightDstRows(Color src, Color* dst, size_t width, size_t height, size_t dstStride) noexcept;

        /// @brief 複数行のアルファ乗算済みの画素に Source Over 合成します。
        /// @param src 未乗算の描画色
        /// @param dst 合成先の左上画素へのポインタ。結果も乗算済みで格納します。
        /// @param width 1 行あたりの処理画素数
        /// @param height 処理する行数
        /// @param dstStride 次の行へ進むための要素数。byte 数ではなく Color の個数です。
        /// @pre dst が nullptr ではなく width と height が 0 より大きい場合、dstStride は width 以上でなければなりません。
        /// @remark dst が nullptr、width が 0、または height が 0 の場合、この関数は何もしません。
        void SourceOverPremultipliedDstRows(Color src, Color* dst, size_t width, size_t height, size_t dstStride) noexcept;

        /// @brief 複数行の完全不透明画素に対して、straight alpha の src を Source Over 合成します。
        /// @param src 合成する色。straight alpha として扱われます。
        /// @param dst 合成先の左上画素へのポインタ
        /// @param width 1 行あたりの処理画素数
        /// @param height 処理する行数
        /// @param dstStride 次の行へ進むための要素数。byte 数ではなく Color の個数です。
        /// @pre dst が nullptr ではなく width と height が 0 より大きい場合、dstStride は width 以上でなければなりません。
        /// @pre 処理対象の各画素の alpha は 255 でなければなりません。
        /// @remark dst が nullptr、width が 0、または height が 0 の場合、この関数は何もしません。
        void SourceOverAssumeOpaqueDstRows(Color src, Color* dst, size_t width, size_t height, size_t dstStride) noexcept;

        /// @brief 複数行の画素に対して、coverage に応じて dst から src へ線形補間します。
        /// @param src 補間先の色
        /// @param dst 書き込み先の左上画素へのポインタ
        /// @param coverage 各画素に適用する coverage 配列の左上要素へのポインタ
        /// @param width 1 行あたりの処理画素数
        /// @param height 処理する行数
        /// @param dstStride 次の行へ進むための要素数。byte 数ではなく Color の個数です。
        /// @param coverageStride 次の行へ進むための要素数。byte 数ではなく uint8 の個数です。
        /// @pre dst と coverage が nullptr ではなく width と height が 0 より大きい場合、dstStride と coverageStride は width 以上でなければなりません。
        /// @remark dst または coverage が nullptr、width が 0、または height が 0 の場合、この関数は何もしません。
        /// @remark alpha compositing ではなく、RGBA 各成分の値を補間します。
        void OverwriteWithCoverageRows(Color src, Color* dst, const uint8* coverage, size_t width, size_t height, size_t dstStride, size_t coverageStride) noexcept;

        /// @brief 被覆率を反映し、複数行の未乗算の画素に Source Over 合成します。
        /// @param src 未乗算の描画色
        /// @param dst 合成先の左上画素へのポインタ。結果も未乗算で格納します。
        /// @param coverage 各画素で描画色のアルファに掛ける被覆率の配列の左上要素へのポインタ
        /// @param width 1 行あたりの処理画素数
        /// @param height 処理する行数
        /// @param dstStride 次の行へ進むための要素数。byte 数ではなく Color の個数です。
        /// @param coverageStride 次の行へ進むための要素数。byte 数ではなく uint8 の個数です。
        /// @pre dst と coverage が nullptr ではなく width と height が 0 より大きい場合、dstStride と coverageStride は width 以上でなければなりません。
        /// @remark dst または coverage が nullptr、width が 0、または height が 0 の場合、この関数は何もしません。
        void SourceOverStraightDstWithCoverageRows(Color src, Color* dst, const uint8* coverage, size_t width, size_t height, size_t dstStride, size_t coverageStride) noexcept;

        /// @brief 被覆率を反映し、複数行のアルファ乗算済みの画素に Source Over 合成します。
        /// @param src 未乗算の描画色
        /// @param dst 合成先の左上画素へのポインタ。結果も乗算済みで格納します。
        /// @param coverage 各画素で描画色のアルファに掛ける被覆率の配列の左上要素へのポインタ
        /// @param width 1 行あたりの処理画素数
        /// @param height 処理する行数
        /// @param dstStride 次の行へ進むための要素数。byte 数ではなく Color の個数です。
        /// @param coverageStride 次の行へ進むための要素数。byte 数ではなく uint8 の個数です。
        /// @pre dst と coverage が nullptr ではなく width と height が 0 より大きい場合、dstStride と coverageStride は width 以上でなければなりません。
        /// @remark dst または coverage が nullptr、width が 0、または height が 0 の場合、この関数は何もしません。
        void SourceOverPremultipliedDstWithCoverageRows(Color src, Color* dst, const uint8* coverage, size_t width, size_t height, size_t dstStride, size_t coverageStride) noexcept;

        /// @brief 複数行の完全不透明画素に対して、coverage 適用後の src を Source Over 合成します。
        /// @param src 合成する色。straight alpha として扱われます。
        /// @param dst 合成先の左上画素へのポインタ
        /// @param coverage 各画素に適用する coverage 配列の左上要素へのポインタ
        /// @param width 1 行あたりの処理画素数
        /// @param height 処理する行数
        /// @param dstStride 次の行へ進むための要素数。byte 数ではなく Color の個数です。
        /// @param coverageStride 次の行へ進むための要素数。byte 数ではなく uint8 の個数です。
        /// @pre dst と coverage が nullptr ではなく width と height が 0 より大きい場合、dstStride と coverageStride は width 以上でなければなりません。
        /// @pre 処理対象の各画素の alpha は 255 でなければなりません。
        /// @remark dst または coverage が nullptr、width が 0、または height が 0 の場合、この関数は何もしません。
        void SourceOverAssumeOpaqueDstWithCoverageRows(Color src, Color* dst, const uint8* coverage, size_t width, size_t height, size_t dstStride, size_t coverageStride) noexcept;

        /// @brief 指定した合成方式で、複数行の画素に src を適用します。
        /// @param blendMode 適用する合成方式
        /// @param src 適用する色
        /// @param dst 書き込み先または合成先の左上画素へのポインタ
        /// @param width 1 行あたりの処理画素数
        /// @param height 処理する行数
        /// @param dstStride 次の行へ進むための要素数。byte 数ではなく Color の個数です。
        /// @pre dst が nullptr ではなく width と height が 0 より大きい場合、dstStride は width 以上でなければなりません。
        /// @remark dst が nullptr、width が 0、または height が 0 の場合、この関数は何もしません。
        void ApplyRows(BlendMode blendMode, Color src, Color* dst, size_t width, size_t height, size_t dstStride) noexcept;

        /// @brief 指定した合成方式で、coverage を考慮して複数行の画素に src を適用します。
        /// @param blendMode 適用する合成方式
        /// @param src 適用する色
        /// @param dst 書き込み先または合成先の左上画素へのポインタ
        /// @param coverage 各画素に適用する coverage 配列の左上要素へのポインタ
        /// @param width 1 行あたりの処理画素数
        /// @param height 処理する行数
        /// @param dstStride 次の行へ進むための要素数。byte 数ではなく Color の個数です。
        /// @param coverageStride 次の行へ進むための要素数。byte 数ではなく uint8 の個数です。
        /// @pre dst と coverage が nullptr ではなく width と height が 0 より大きい場合、dstStride と coverageStride は width 以上でなければなりません。
        /// @remark dst または coverage が nullptr、width が 0、または height が 0 の場合、この関数は何もしません。
        void ApplyWithCoverageRows(BlendMode blendMode, Color src, Color* dst, const uint8* coverage, size_t width, size_t height, size_t dstStride, size_t coverageStride) noexcept;
    }
}

#include "detail/ImagePixel.ipp"

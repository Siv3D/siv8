//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# pragma once
# include "BezierCurves.hpp"
# include "LineString.hpp"
# include "LineStyle.hpp"
# include "LineCap.hpp"
# include "ImagePaintTarget.hpp"
# include "Optional.hpp"
# include "CatmullRomParameterization.hpp"
# include "SplineClosestPoint2D.hpp"

namespace s3d
{
	/// @brief 複数の三次ベジェ曲線をつないだ 2D の経路です。
	/// 通過させたい点列や、端点がつながった Bezier3 の列から作成できます。直線やベジェ曲線を順に足すには Spline2DBuilder を使います。
	/// @remark 距離に従って物体を移動させる場合は、この曲線から Spline2DMeasure を作成してください。
	/// @remark 作成後に元の点列や区間の列を変更・破棄しても、経路には影響しません。
	/// @remark 区間の接続は保証しますが、接線や曲率の連続性は生成方法によります。
	/// @pre 座標、`targetError`、線幅や矢じりの寸法には有限の値を使い、計算途中の値も double の範囲に収めてください。
	/// draw 系の関数では変換も有限で、描画座標と線幅が float の範囲に収まる必要があります。
	class Spline2D
	{
	public:

		/// @brief 区間を持たない空の経路を作成します。
		[[nodiscard]]
		Spline2D() = default;

		/// @brief 順番にすべての点を通る曲線を作成します。
		/// @param points 通過点の列
		/// @param closeRing 最後の点から最初の点へ曲線をつなぐ場合は Yes
		/// @param parameterization 点の間隔に応じた曲げ方
		/// @return 作成した曲線。開いた経路で、連続する同一点を除いた点が 2 個未満なら空です。
		/// @throws std::invalid_argument 閉じた経路で、重複を整理した通過点が 3 個未満の場合
		/// @remark 連続する同一点を 1 点にまとめます。閉じた経路では、末尾に重複して置いた始点も取り除きます。
		/// @remark 開いた経路の両端は、隣の点へ向かう片側の接線を使います。2 点の場合は直線になります。
		/// @remark 閉じた経路では、先頭と末尾も隣り合う通過点として接線を求めます。
		[[nodiscard]]
		static Spline2D FromCatmullRom(std::span<const Vec2> points, CloseRing closeRing = CloseRing::No,
			CatmullRomParameterization parameterization = CatmullRomParameterization::Centripetal);

		/// @brief 端点がつながった三次ベジェ曲線の列から経路を作成します。
		/// @param segments コピーしてつなぐ区間の列
		/// @param closeRing 始点と終点がつながる閉じた経路として扱う場合は Yes
		/// @return 作成した経路。区間がなければ空です。
		/// @throws std::invalid_argument 隣り合う区間の p3 と p0 が一致しない場合。または閉じた経路の終点と始点が一致しない場合。
		/// @remark 接続点で折れ曲がる（接線が不連続な）経路も作成できます。
		[[nodiscard]]
		static Spline2D FromBezierSegments(std::span<const Bezier3> segments, CloseRing closeRing = CloseRing::No);

		/// @brief 区間数を返します。通過点の数ではありません。
		[[nodiscard]]
		size_t segmentCount() const noexcept;

		/// @brief 区間がない場合に true を返します。
		[[nodiscard]]
		bool isEmpty() const noexcept;

		/// @brief 閉じた経路として作成され、区間がある場合に true を返します。
		/// @remark 始点と終点の座標が同じだけでは、閉じた経路とはみなしません。
		[[nodiscard]]
		bool isClosed() const noexcept;

		/// @brief 指定した区間を参照します。
		/// @param index 0 から始まる区間番号
		/// @return 指定区間の三次ベジェ曲線。接線・曲率・区間の分割などに利用できます。
		/// @throws std::out_of_range index が segmentCount() 以上の場合
		/// @remark 参照は経路の破棄・代入・clear()・反転まで有効です。
		[[nodiscard]]
		const Bezier3& segment(size_t index) const&;
		const Bezier3& segment(size_t index) const&& = delete;

		/// @brief 全区間を読み取り専用の span で参照します。
		/// @return 区間の列。経路の破棄・代入・clear()・反転まで有効です。
		[[nodiscard]]
		std::span<const Bezier3> segments() const& noexcept;
		std::span<const Bezier3> segments() const&& = delete;

		/// @brief 区間番号とパラメータから曲線上の座標を求めます。
		/// @param location 有効な区間番号と、0～1 のパラメータ
		/// @return 曲線上の座標
		/// @throws std::out_of_range 区間番号が segmentCount() 以上の場合
		[[nodiscard]]
		Vec2 pointAt(SplineLocation location) const;

		/// @brief 指定した点に最も近い曲線上の位置を求めます。
		/// @param point 検索の基準となる点
		/// @return 区間・パラメータ・座標・距離の二乗。空の経路なら none。
		/// @remark 計算結果の距離が等しい候補がある場合は、区間番号が小さいものを選びます。
		[[nodiscard]]
		Optional<SplineClosestPoint2D> computeClosestPoint(Vec2 point) const;

		/// @brief 経路全体を囲む軸平行の長方形を求めます。
		/// @return 曲線を囲む長方形。空の経路なら none。
		[[nodiscard]]
		Optional<RectF> computeBoundingRect() const;

		/// @brief 各区間のパラメータを等分し、折れ線に変換します。
		/// @param subdivisionsPerSegment 区間ごとの分割数。1 未満は 1 として扱います。
		/// @return 折れ線。空の経路なら空です。
		/// @remark 閉じた経路では末尾に始点を重複させません。描画には drawClosed() を使います。
		[[nodiscard]]
		LineString toLineString(int32 subdivisionsPerSegment = 24) const;

		/// @brief 各区間のパラメータを等分し、既存の折れ線へ書き込みます。
		/// @param destination 結果で置き換える折れ線。確保済みの領域を再利用します。
		/// @param subdivisionsPerSegment 区間ごとの分割数。1 未満は 1 として扱います。
		/// @remark 空の経路なら destination を空にします。閉じた経路では末尾に始点を重複させません。
		void toLineString(LineString& destination, int32 subdivisionsPerSegment = 24) const;

		/// @brief 各区間を適応分割した折れ線を作成します。
		/// @param targetError 中心線と折れ線のずれの目標値。座標と同じ単位の正の値
		/// @param maxSegmentsPerCurve 各 Bezier3 区間の分割数の上限。1～4096
		/// @return 折れ線。空の経路なら空です。閉じた経路では末尾に始点を重複させません。
		/// @throws std::invalid_argument targetError が 0 以下、または maxSegmentsPerCurve が 1～4096 の範囲外の場合
		/// @remark 区間の接続点を保持し、連続する同一点はまとめます。上限 1 は各区間の両端だけを使います。
		/// @remark 描画時の拡大・縮小は分割に反映しません。targetError は目安で、分割数の上限に達すると目標より粗くなります。
		[[nodiscard]]
		LineString toLineStringAdaptive(double targetError = 0.5, int32 maxSegmentsPerCurve = 256) const;

		/// @brief 適応分割した折れ線を、既存の領域へ書き込みます。
		/// @param destination 結果で置き換える折れ線。確保済みの領域を再利用します。
		/// @param targetError 中心線と折れ線のずれの目標値。座標と同じ単位の正の値
		/// @param maxSegmentsPerCurve 各 Bezier3 区間の分割数の上限。1～4096
		/// @throws std::invalid_argument targetError が 0 以下、または maxSegmentsPerCurve が 1～4096 の範囲外の場合。destination は変更しません。
		/// @remark 空の経路なら destination を空にします。その他の条件と結果は、値を返す overload と共通です。
		void toLineStringAdaptive(LineString& destination, double targetError = 0.5, int32 maxSegmentsPerCurve = 256) const;

		/// @brief 閉じた経路を適応分割し、内側を塗りつぶせる多角形を作成します。
		/// @param targetError 曲線と折れ線のずれの目標値。経路と同じ単位の正の値
		/// @param maxSegmentsPerCurve 各 Bezier3 区間の分割数の上限。1～4096
		/// @return 始点を保ち外周を時計回りにそろえた多角形。開いた経路や空の経路、分割後の輪郭が自己交差するなど Polygon を作成できない場合は空です。
		/// @throws std::invalid_argument targetError が 0 以下、または maxSegmentsPerCurve が 1～4096 の範囲外の場合
		/// @remark 描画倍率は反映しません。形と必要な精度が変わらない間は、結果を保存すると分割・検証・三角形分割を省けます。
		/// @see toLineStringAdaptive(), Polygon::Validate()
		[[nodiscard]]
		Polygon toPolygon(double targetError = 0.5, int32 maxSegmentsPerCurve = 256) const;

		/// @brief 経路を適応分割して Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @param targetError 中心線と折れ線のずれの目標値。画像ピクセル単位の正の値
		/// @param maxSegmentsPerCurve 各 Bezier3 区間の分割数の上限。1～4096
		/// @return *this
		/// @see @ref spline2d_image_writing "Spline2D の Image 描画の条件と結果"
		/// @remark 開いた経路の線端は Round です。線の太さは 1 です。
		const Spline2D& paint(ImagePaintTarget dst, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes, double targetError = 0.5, int32 maxSegmentsPerCurve = 256) const;

		/// @brief 経路を適応分割して Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param thickness 線の太さ。0 以下では描き込みません。
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @param targetError 中心線と折れ線のずれの目標値。画像ピクセル単位の正の値
		/// @param maxSegmentsPerCurve 各 Bezier3 区間の分割数の上限。1～4096
		/// @return *this
		/// @see @ref spline2d_image_writing "Spline2D の Image 描画の条件と結果"
		/// @remark 開いた経路の線端は Round です。
		const Spline2D& paint(ImagePaintTarget dst, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes, double targetError = 0.5, int32 maxSegmentsPerCurve = 256) const;

		/// @brief 経路を適応分割して Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param lineCap 両端の線端形状。閉じた経路では無視します。
		/// @param thickness 線の太さ。0 以下では描き込みません。
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @param targetError 中心線と折れ線のずれの目標値。画像ピクセル単位の正の値
		/// @param maxSegmentsPerCurve 各 Bezier3 区間の分割数の上限。1～4096
		/// @return *this
		/// @see @ref spline2d_image_writing "Spline2D の Image 描画の条件と結果"
		const Spline2D& paint(ImagePaintTarget dst, LineCap lineCap, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes, double targetError = 0.5, int32 maxSegmentsPerCurve = 256) const;

		/// @brief 経路を適応分割して Image に描き込みます。
		/// @anchor spline2d_image_writing
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param startCap 始点の線端形状。閉じた経路では無視します。
		/// @param endCap 終点の線端形状。閉じた経路では無視します。
		/// @param thickness 線の太さ。0 以下では描き込みません。
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @param targetError 中心線と折れ線のずれの目標値。画像ピクセル単位の正の値
		/// @param maxSegmentsPerCurve 各 Bezier3 区間の分割数の上限。1～4096
		/// @return *this
		/// @throws std::invalid_argument targetError が 0 以下、または maxSegmentsPerCurve が 1～4096 の範囲外の場合。dst は変更しません。
		/// @remark 分割の品質と入力条件は toLineStringAdaptive() と共通です。
		/// @remark 経路の接続部と自己交差をまとめて描き込み、閉じた経路の継ぎ目も接続します。
		/// @remark 分割後の点が開いた経路で 2 個未満、閉じた経路で 3 個未満の場合は何も描きません。
		const Spline2D& paint(ImagePaintTarget dst, LineCap startCap, LineCap endCap, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes, double targetError = 0.5, int32 maxSegmentsPerCurve = 256) const;

		/// @brief 経路を適応分割して Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @param targetError 中心線と折れ線のずれの目標値。画像ピクセル単位の正の値
		/// @param maxSegmentsPerCurve 各 Bezier3 区間の分割数の上限。1～4096
		/// @return *this
		/// @see @ref spline2d_image_writing "Spline2D の Image 描画の条件と結果"
		/// @remark 開いた経路の線端は Round です。線の太さは 1 です。
		const Spline2D& overwrite(MutableImageView dst, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes, double targetError = 0.5, int32 maxSegmentsPerCurve = 256) const;

		/// @brief 経路を適応分割して Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param thickness 線の太さ。0 以下では描き込みません。
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @param targetError 中心線と折れ線のずれの目標値。画像ピクセル単位の正の値
		/// @param maxSegmentsPerCurve 各 Bezier3 区間の分割数の上限。1～4096
		/// @return *this
		/// @see @ref spline2d_image_writing "Spline2D の Image 描画の条件と結果"
		/// @remark 開いた経路の線端は Round です。
		const Spline2D& overwrite(MutableImageView dst, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes, double targetError = 0.5, int32 maxSegmentsPerCurve = 256) const;

		/// @brief 経路を適応分割して Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param lineCap 両端の線端形状。閉じた経路では無視します。
		/// @param thickness 線の太さ。0 以下では描き込みません。
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @param targetError 中心線と折れ線のずれの目標値。画像ピクセル単位の正の値
		/// @param maxSegmentsPerCurve 各 Bezier3 区間の分割数の上限。1～4096
		/// @return *this
		/// @see @ref spline2d_image_writing "Spline2D の Image 描画の条件と結果"
		const Spline2D& overwrite(MutableImageView dst, LineCap lineCap, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes, double targetError = 0.5, int32 maxSegmentsPerCurve = 256) const;

		/// @brief 経路を適応分割して Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param startCap 始点の線端形状。閉じた経路では無視します。
		/// @param endCap 終点の線端形状。閉じた経路では無視します。
		/// @param thickness 線の太さ。0 以下では描き込みません。
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @param targetError 中心線と折れ線のずれの目標値。画像ピクセル単位の正の値
		/// @param maxSegmentsPerCurve 各 Bezier3 区間の分割数の上限。1～4096
		/// @return *this
		/// @see @ref spline2d_image_writing "Spline2D の Image 描画の条件と結果"
		const Spline2D& overwrite(MutableImageView dst, LineCap startCap, LineCap endCap, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes, double targetError = 0.5, int32 maxSegmentsPerCurve = 256) const;

		////////////////////////////////////////////////////////////////
		//
		//	paintArrow
		//
		////////////////////////////////////////////////////////////////

		/// @brief 矢印を画像に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param thickness 軸の太さ。0 以下なら描画しません。
		/// @param headSize 軸幅への追加幅と矢じりの長さ。いずれかが 0 以下なら描画しません。
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアス設定
		/// @param targetError 画像のピクセル単位の中心線の目標誤差（正の値）
		/// @param maxSegmentsPerCurve 分割数の上限（1～4096）、区間ごと
		/// @return *this
		/// @remark 始端は LineCap::Flat です。
		/// @throws std::invalid_argument targetError が 0 以下、または maxSegmentsPerCurve が 1～4096 の範囲外の場合
		const Spline2D& paintArrow(ImagePaintTarget dst, double thickness, const SizeF& headSize, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes, double targetError = 0.5, int32 maxSegmentsPerCurve = 256) const;

		/// @brief 矢印を画像に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param startCap 始点の線端
		/// @param thickness 軸の太さ。0 以下なら描画しません。
		/// @param headSize 軸幅への追加幅と矢じりの長さ。いずれかが 0 以下なら描画しません。
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアス設定
		/// @param targetError 画像のピクセル単位の中心線の目標誤差（正の値）
		/// @param maxSegmentsPerCurve 分割数の上限（1～4096）、区間ごと
		/// @return *this
		/// @remark 矢じりの配置・縮小・省略は drawArrow() と共通です。結合は丸く、軸と矢じりはまとめて一度だけ合成します。
		/// @throws std::invalid_argument targetError が 0 以下、または maxSegmentsPerCurve が 1～4096 の範囲外の場合
		const Spline2D& paintArrow(ImagePaintTarget dst, LineCap startCap, double thickness, const SizeF& headSize, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes, double targetError = 0.5, int32 maxSegmentsPerCurve = 256) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwriteArrow
		//
		////////////////////////////////////////////////////////////////

		/// @brief 矢印を画像に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param thickness 軸の太さ。0 以下なら描画しません。
		/// @param headSize 軸幅への追加幅と矢じりの長さ。いずれかが 0 以下なら描画しません。
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアス設定
		/// @param targetError 画像のピクセル単位の中心線の目標誤差（正の値）
		/// @param maxSegmentsPerCurve 分割数の上限（1～4096）、区間ごと
		/// @return *this
		/// @see paintArrow()
		const Spline2D& overwriteArrow(MutableImageView dst, double thickness, const SizeF& headSize, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes, double targetError = 0.5, int32 maxSegmentsPerCurve = 256) const;

		/// @brief 矢印を画像に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param startCap 始点の線端
		/// @param thickness 軸の太さ。0 以下なら描画しません。
		/// @param headSize 軸幅への追加幅と矢じりの長さ。いずれかが 0 以下なら描画しません。
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアス設定
		/// @param targetError 画像のピクセル単位の中心線の目標誤差（正の値）
		/// @param maxSegmentsPerCurve 分割数の上限（1～4096）、区間ごと
		/// @return *this
		/// @see paintArrow()
		const Spline2D& overwriteArrow(MutableImageView dst, LineCap startCap, double thickness, const SizeF& headSize, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes, double targetError = 0.5, int32 maxSegmentsPerCurve = 256) const;

		////////////////////////////////////////////////////////////////
		//
		//	paintDoubleHeadedArrow
		//
		////////////////////////////////////////////////////////////////

		/// @brief 両端矢印を画像に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param thickness 軸の太さ。0 以下なら描画しません。
		/// @param headSize 軸幅への追加幅と矢じりの長さ。いずれかが 0 以下なら描画しません。
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアス設定
		/// @param targetError 画像のピクセル単位の中心線の目標誤差（正の値）
		/// @param maxSegmentsPerCurve 分割数の上限（1～4096）、区間ごと
		/// @return *this
		/// @remark 矢じりの配置・縮小・省略は drawDoubleHeadedArrow() と共通です。結合は丸く、軸と矢じりはまとめて一度だけ合成します。
		/// @throws std::invalid_argument targetError が 0 以下、または maxSegmentsPerCurve が 1～4096 の範囲外の場合
		const Spline2D& paintDoubleHeadedArrow(ImagePaintTarget dst, double thickness, const SizeF& headSize, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes, double targetError = 0.5, int32 maxSegmentsPerCurve = 256) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwriteDoubleHeadedArrow
		//
		////////////////////////////////////////////////////////////////

		/// @brief 両端矢印を画像に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param thickness 軸の太さ。0 以下なら描画しません。
		/// @param headSize 軸幅への追加幅と矢じりの長さ。いずれかが 0 以下なら描画しません。
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアス設定
		/// @param targetError 画像のピクセル単位の中心線の目標誤差（正の値）
		/// @param maxSegmentsPerCurve 分割数の上限（1～4096）、区間ごと
		/// @return *this
		/// @see paintDoubleHeadedArrow()
		const Spline2D& overwriteDoubleHeadedArrow(MutableImageView dst, double thickness, const SizeF& headSize, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes, double targetError = 0.5, int32 maxSegmentsPerCurve = 256) const;

		////////////////////////////////////////////////////////////////
		//
		//	draw
		//
		////////////////////////////////////////////////////////////////

		/// @brief 曲線を適応分割して描画します。
		/// @param thickness 線の太さ。絶対値を使用します。
		/// @param color 線の色
		/// @param targetError 中心線と折れ線のずれの目標値。描画先のピクセル単位の正の値
		/// @param maxSegmentsPerCurve 各 Bezier3 区間の分割数の上限。1～4096
		/// @return *this
		/// @throws std::invalid_argument targetError が 0 以下、または maxSegmentsPerCurve が 1～4096 の範囲外の場合
		/// @remark 品質評価には Local、Camera とシーンの解像度倍率を反映します。QuadWarp とカスタム VS は含みません。
		/// @remark targetError は厳密な誤差上限ではありません。分割上限に達すると目標より粗くなります。線幅と線端形状の誤差は対象外です。
		/// @remark 区間の接続点を保持し、一つの折れ線として扱います。線端と閉じた経路の扱いは LineString::draw() / drawClosed() と共通です。
		/// @see @ref reuse_curve_polyline "同じ曲線を重ね描きする場合"
		const Spline2D& draw(double thickness = 1.0, const ColorF& color = Palette::White, double targetError = 0.5, int32 maxSegmentsPerCurve = 256) const;

		/// @brief 指定した線のスタイルで経路を描画します。
		/// @param style 線のスタイル。パターンと位相の単位は Line と共通です。
		/// @param thickness 太さ。絶対値を使用します。
		/// @param color 色
		/// @param targetError 中心線と折れ線のずれの目標値。描画先のピクセル単位の正の値
		/// @param maxSegmentsPerCurve 1 曲線あたりの分割数の上限。1～4096
		/// @remark 破線は適応分割した折れ線の距離で配置します。変換や分割設定により配置が変わることがあります。
		/// @remark 閉じた経路の閉じ目は LineString::drawClosed() と同じ扱いです。
		/// @see draw(), @ref styled_path_drawing "破線描画の入力条件と制約"
		/// @throws std::invalid_argument targetError が 0 以下、または maxSegmentsPerCurve が 1～4096 の範囲外の場合
		/// @return *this
		const Spline2D& draw(const LineStyle& style, double thickness, const ColorF& color = Palette::White, double targetError = 0.5, int32 maxSegmentsPerCurve = 256) const;

		/// @brief 経路の終点を先端とする矢印を描きます。始端は LineCap::Flat です。
		/// @param thickness 軸の太さ。0 以下なら描画しません。
		/// @param headSize 軸幅への追加幅と、矢じりの長さ。いずれかが 0 以下なら描画しません。
		/// @param color 色
		/// @param targetError 描画先のピクセル単位の中心線の目標誤差（正の値）
		/// @param maxSegmentsPerCurve 各 Bezier3 区間の分割数の上限。1～4096
		/// @throws std::invalid_argument targetError が 0 以下、または maxSegmentsPerCurve が 1～4096 の範囲外の場合
		/// @see @ref spline2d_draw_arrow
		/// @return *this
		const Spline2D& drawArrow(double thickness, const SizeF& headSize, const ColorF& color = Palette::White, double targetError = 0.5, int32 maxSegmentsPerCurve = 256) const;

		/// @anchor spline2d_draw_arrow
		/// @brief 経路上の根元から終点へ向けた矢印を描きます。
		/// @param startCap 始端の線端形状。閉じた経路にも適用します。
		/// @param thickness 軸の太さ。0 以下なら描画しません。
		/// @param headSize 軸幅への追加幅と、矢じりの長さ。いずれかが 0 以下なら描画しません。
		/// @param color 色
		/// @param targetError 描画先のピクセル単位の中心線の目標誤差（正の値）
		/// @param maxSegmentsPerCurve 各 Bezier3 区間の分割数の上限。1～4096
		/// @throws std::invalid_argument targetError が 0 以下、または maxSegmentsPerCurve が 1～4096 の範囲外の場合
		/// @see @ref bezier2_draw_arrow "矢じりの配置・縮小・省略と半透明描画"
		/// @remark 空の経路、または全区間の制御点が同じ場合は描画しません。
		/// @remark 閉じた経路では一周し、Flat 始端の切り口中央と先端が一致します。
		/// @return *this
		const Spline2D& drawArrow(LineCap startCap, double thickness, const SizeF& headSize, const ColorF& color = Palette::White, double targetError = 0.5, int32 maxSegmentsPerCurve = 256) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawDoubleHeadedArrow
		//
		////////////////////////////////////////////////////////////////

		/// @brief 経路の両端を先端とする矢印を描きます。
		/// @param thickness 軸の太さ。0 以下なら描画しません。
		/// @param headSize 両端に共通の、軸幅への追加幅と矢じりの長さ。いずれかが 0 以下なら描画しません。
		/// @param color 色
		/// @param targetError 描画先のピクセル単位の中心線の目標誤差（正の値）
		/// @param maxSegmentsPerCurve 各 Bezier3 区間の分割数の上限（1～4096）
		/// @see @ref curve_draw_double_headed_arrow "両端矢印の配置・縮小・省略"
		/// @throws std::invalid_argument targetError が 0 以下、または maxSegmentsPerCurve が 1～4096 の範囲外の場合
		/// @remark 空の経路、または全制御点が同じ場合は描画しません。閉じた経路では一周し、両先端が一致します。
		/// @return *this
		const Spline2D& drawDoubleHeadedArrow(double thickness, const SizeF& headSize, const ColorF& color = Palette::White, double targetError = 0.5, int32 maxSegmentsPerCurve = 256) const;

		/// @brief 始点と終点を入れ替え、経路の向きを反転します。
		/// @return *this
		Spline2D& reverse() noexcept;

		/// @brief 向きを反転した経路を返します。
		[[nodiscard]]
		Spline2D reversed() const;

		/// @brief 区間を取り除き、空の経路にします。
		void clear() noexcept;

		/// @brief 別の経路と内容を交換します。
		void swap(Spline2D& other) noexcept;

	private:

		friend class Spline2DBuilder;

		Array<Bezier3> m_segments;
		bool m_closed = false;
	};
}

# include "detail/Spline2D.ipp"

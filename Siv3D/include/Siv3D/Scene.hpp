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
# include "Duration.hpp"
# include "Hertz.hpp"
# include "Optional.hpp"
# include "PointsAndVectors.hpp"
# include "Colors.hpp"
# include "SceneConfig.hpp"
# include "TextureFilter.hpp"
# include "MSAASampleCount.hpp"

namespace s3d
{
	namespace Scene
	{
		/// @brief シーンの幅と高さのデフォルト値です。
		inline constexpr s3d::Size DefaultSceneSize = SceneConfig{}.fixedSceneSize;

		/// @brief シーンの背景色のデフォルト色です。
		inline constexpr ColorF DefaultBackgroundColor = Palette::DefaultBackground;

		/// @brief ウィンドウのクライアント領域がシーンよりも大きい場合に余白となるスペース「レターボックス」のデフォルト色です。
		inline constexpr ColorF DefaultLetterboxColor = Palette::DefaultLetterbox;

		/// @brief 時間倍率を掛ける前のフレーム間隔の上限（秒）のデフォルト値です。
		inline constexpr double DefaultMaxDeltaTime = 0.1;

		/// @brief シーンのマルチサンプリングのデフォルト値です。
		inline constexpr MSAASampleCount DefaultMSAASampleCount = MSAASampleCount::X4MSAA;
	}

	namespace Scene
	{
		////////////////////////////////////////////////////////////////
		//
		//	Configure
		//
		////////////////////////////////////////////////////////////////

		/// @brief シーンの表示設定を置き換えます。
		/// @param config 新しい表示設定。既定の設定は SceneConfig{} です。
		/// @remark 現在のウィンドウ状態に合わせて即座に反映します。ウィンドウの状態、背景色、レターボックス色は変更しません。
		/// @remark `FullscreenSceneMode::KeepSize` の全画面中は、`SceneSizeMode::Fixed` 以外の設定では現在のシーンサイズを維持します。ウィンドウ復帰後はその時点の設定に従います。
		/// @remark シーンサイズまたは描画解像度が変わると、実行済みの描画内容をクリアします。未実行の描画は保持され、実行時の描画解像度で描かれます。記録済みの座標や図形の分割数は再計算しません。
		/// @remark 寸法が変わらない設定変更では、描画済み内容を維持します。
		/// @throws Error 設定値が不正な場合、シーンサイズまたは描画解像度が各軸 1～16384 の範囲外の場合、または描画バッファを確保できない場合。以前の設定とシーンを維持します。
		void Configure(const SceneConfig& config);

		////////////////////////////////////////////////////////////////
		//
		//	GetConfig
		//
		////////////////////////////////////////////////////////////////

		/// @brief 適用済みの表示設定を返します。
		/// @return 設定のコピー。追従によって変化した寸法は含みません。
		[[nodiscard]]
		SceneConfig GetConfig() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	RenderResolution
		//
		////////////////////////////////////////////////////////////////

		/// @brief シーンの描画解像度を返します。
		/// @return 描画バッファのピクセル数
		[[nodiscard]]
		s3d::Size RenderResolution() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Size
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在のシーンの幅と高さを返します。
		/// @return シーンの幅と高さ
		[[nodiscard]]
		s3d::Size Size() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Width
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在のシーンの幅を返します。
		/// @return シーンの幅
		[[nodiscard]]
		int32 Width() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Height
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在のシーンの高さを返します。
		/// @return シーンの高さ
		[[nodiscard]]
		int32 Height() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Center, CenterF
		//
		////////////////////////////////////////////////////////////////

		/// @brief シーンの中心の座標を `Point` 型で返します。
		/// @return シーンの中心の座標
		[[nodiscard]]
		Point Center() noexcept;

		/// @brief シーンの中心の座標を `Vec2` 型で返します。
		/// @return シーンの中心の座標
		[[nodiscard]]
		Vec2 CenterF() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Rect
		//
		////////////////////////////////////////////////////////////////

		/// @brief 左上が (0, 0) で現在のシーンと同じ大きさの `Rect` を返します。
		/// @return シーンと同じ大きさの `Rect`
		[[nodiscard]]
		s3d::Rect Rect() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	HorizontalAspectRatio
		//
		////////////////////////////////////////////////////////////////

		/// @brief シーンのアスペクト比（幅 / 高さ）を返します。
		/// @tparam Float アスペクト比の型
		/// @return シーンのアスペクト比（幅 / 高さ）
		template <Concept::FloatingPoint Float = double>
		[[nodiscard]]
		Float HorizontalAspectRatio() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	SetBackground
		//
		////////////////////////////////////////////////////////////////

		/// @brief シーンの背景色を設定します。
		/// @param color 背景色。アルファ成分は無視されます。
		/// @remark 次の `System::Update()` が開始するフレームから反映されます。それまでに複数回設定した場合は、最後の色を使います。描画中のフレームの背景は変わりません。
		/// @remark フレームの途中で `Graphics2D::Flush()` を呼んだり、シーンサイズ、描画解像度、MSAA サンプル数を変更したりしても、そのフレームの背景には開始時の色を使います。
		/// @remark デフォルトは `Scene::DefaultBackgroundColor` です。
		void SetBackground(const ColorF& color);

		////////////////////////////////////////////////////////////////
		//
		//	GetBackground
		//
		////////////////////////////////////////////////////////////////

		/// @brief シーンの背景色の設定を取得します。
		/// @remark `SetBackground()` の変更はすぐに取得できます。描画中のフレームの背景色とは異なる場合があります。
		/// @return 背景色の設定値
		[[nodiscard]]
		const ColorF& GetBackground() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	SetLetterbox
		//
		////////////////////////////////////////////////////////////////

		/// @brief シーンとウィンドウのアスペクト比が異なる際に、余白となるスペース「レターボックス」の色を設定します。
		/// @remark デフォルトは `Scene::DefaultLetterboxColor` です。
		/// @param color レターボックスの色
		void SetLetterbox(const ColorF& color);

		////////////////////////////////////////////////////////////////
		//
		//	GetLetterbox
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在のレターボックスの色を返します。
		/// @return レターボックスの色
		[[nodiscard]]
		const ColorF& GetLetterbox() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	SetMSAASampleCount
		//
		////////////////////////////////////////////////////////////////

		/// @brief デフォルト描画先であるシーンの MSAA サンプル数を設定します。
		/// @param sampleCount サンプル数。デフォルトは Scene::DefaultMSAASampleCount です。
		/// @remark 即座に反映します。シーン以外の描画先には影響しません。
		/// @remark 値が変わると実行済みの描画内容をクリアします。未実行の描画は保持され、実行時のサンプル数で描かれます。同じ値の設定では描画内容を維持します。
		/// @throws Error 値が不正、GPU が非対応、または描画バッファを確保できない場合。以前の設定とシーンを維持します。
		void SetMSAASampleCount(MSAASampleCount sampleCount);

		////////////////////////////////////////////////////////////////
		//
		//	GetMSAASampleCount
		//
		////////////////////////////////////////////////////////////////

		/// @brief シーンに適用済みの MSAA サンプル数を返します。
		/// @return シーンの MSAA サンプル数
		[[nodiscard]]
		MSAASampleCount GetMSAASampleCount() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	SetMaxDeltaTime
		//
		////////////////////////////////////////////////////////////////

		/// @brief アプリのフレーム間隔の上限を設定します。
		/// @param timeSec 上限（秒）。負の値を指定すると 0 に設定されます。
		/// @remark 次のフレームから、実測・固定刻みのどちらでも時間倍率を掛ける前に適用します。
		void SetMaxDeltaTime(double timeSec);

		////////////////////////////////////////////////////////////////
		//
		//	GetMaxDeltaTime
		//
		////////////////////////////////////////////////////////////////

		/// @brief アプリのフレーム間隔の上限を返します。
		/// @return 現在設定されている上限（秒）
		[[nodiscard]]
		double GetMaxDeltaTime() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	SetFixedDeltaTime, GetFixedDeltaTime
		//
		////////////////////////////////////////////////////////////////

		/// @brief 1 フレームごとにアプリの時間を進める固定の刻み幅を設定します。
		/// @param step `20ms` などの刻み幅。`none` で実測に戻します。
		/// @remark 次の `System::Update()` が開始するフレームから適用します。アプリ起動後の最初のフレームは常に 0 秒です。
		/// 刻み幅は `GetMaxDeltaTime()` が上限です。実際の描画速度は制限しません。解除後は直前のフレームからの実測時間を使います。
		/// @throws Error 刻み幅が正の有限値でない場合。以前の設定を維持します。
		void SetFixedDeltaTime(Optional<Duration> step);

		/// @brief 1 秒に相当するフレーム数で固定刻みを設定します。
		/// @param frequency 周波数。`60_Hz` なら 1 フレームあたり 1/60 秒です。
		/// @throws Error 周波数または周期が正の有限値でない場合。以前の設定を維持します。
		/// @see SetFixedDeltaTime(Optional<Duration>)
		void SetFixedDeltaTime(Hertz frequency);

		/// @brief 秒数で固定刻みを設定します。
		/// @param seconds 刻み幅（秒）。例えば `1.0 / 60` です。
		/// @throws Error 秒数が正の有限値でない場合。以前の設定を維持します。
		/// @see SetFixedDeltaTime(Optional<Duration>)
		void SetFixedDeltaTime(double seconds);

		/// @brief 固定刻みの設定を返します。
		/// @return 設定した刻み幅。実測の場合は `none` です。
		/// @remark 変更はすぐに取得できます。現在のフレームで実際に進んだ時間は `AppDeltaTime()` で取得します。
		[[nodiscard]]
		Optional<Duration> GetFixedDeltaTime() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	SetPaused, IsPaused
		//
		////////////////////////////////////////////////////////////////

		/// @brief 次のフレームからシーンの時間を一時停止または再開します。
		/// @param paused 一時停止する場合は true、再開する場合は false
		/// @remark 一時停止中も入力と描画は続きます。ゲームの操作を止めるには `if (not Scene::IsPaused())` で更新を分けます。
		/// 再開時に停止中の時間は加算しません。
		void SetPaused(bool paused) noexcept;

		/// @brief 現在のフレームでシーンの時間が一時停止中かを返します。
		/// @return 一時停止中なら true、それ以外は false。初回更新前は false です。
		[[nodiscard]]
		bool IsPaused() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	SetTimeScale, GetTimeScale
		//
		////////////////////////////////////////////////////////////////

		/// @brief 次のフレームからシーンの時間倍率を変更します。
		/// @param scale 時間倍率。0.5 で半速、1.0 で等速、2.0 で倍速です。
		/// @remark 0 にしても `IsPaused()` の値は変わりません。一時停止中に設定した倍率は再開時に使われます。
		/// @throws Error 倍率が負または有限でない場合。以前の設定を維持します。
		void SetTimeScale(double scale);

		/// @brief 現在のフレームのシーンの時間倍率を返します。
		/// @return 一時停止中も保持される倍率。初回更新前は 1.0 です。
		[[nodiscard]]
		double GetTimeScale() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	AppDeltaTime, AppTime
		//
		////////////////////////////////////////////////////////////////

		/// @brief シーンの一時停止や時間倍率の影響を受けない、アプリのフレーム間隔を返します。
		/// @return 実測時間または固定刻みに上限を適用した値（秒）。初回は 0 秒です。
		/// @remark ポーズ中もメニューの `Transition` を進めるには `menu.update(Scene::IsPaused(), Scene::AppDeltaTime())` のように使います。
		[[nodiscard]]
		double AppDeltaTime() noexcept;

		/// @brief アプリの経過時間を返します。
		/// @return 最初のフレームを 0 秒として `AppDeltaTime()` を累計した時間（秒）
		[[nodiscard]]
		double AppTime() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	DeltaTime
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在のフレームでシーンの時間がどれだけ進んだかを返します。
		/// @return `AppDeltaTime()` にシーンの時間倍率を掛けた値（秒）。初回と一時停止中は 0 秒です。
		/// @remark `x += speed * Scene::DeltaTime();` で、シーンの時間に合わせて移動できます。
		[[nodiscard]]
		double DeltaTime() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Time
		//
		////////////////////////////////////////////////////////////////

		/// @brief シーンの経過時間を返します。
		/// @return 最初のフレームを 0 秒として `DeltaTime()` を累計した時間（秒）
		/// @remark `System::Update()` で更新され、同じフレーム内では変わりません。
		[[nodiscard]]
		double Time() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	FrameCount
		//
		////////////////////////////////////////////////////////////////

		/// @brief シーンのフレーム数を返します。
		/// @return 初回更新前は 0、最初のフレームは 1。シーンの一時停止中もフレームごとに 1 増えます。
		/// @remark フレームレートに依存しないアニメーションには `Time()` や `DeltaTime()` を使います。
		[[nodiscard]]
		int32 FrameCount() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	ClientToScene
		//
		////////////////////////////////////////////////////////////////

		/// @brief クライアント座標をシーンの座標に変換します。
		/// @remark `Cursor::PosRaw()` が返す座標をシーンの座標に変換できます。
		/// @param pos クライアント座標（ピクセル）
		/// @return シーン座標
		[[nodiscard]]
		Vec2 ClientToScene(Vec2 pos) noexcept;
	}
}

# include "detail/Scene.ipp"

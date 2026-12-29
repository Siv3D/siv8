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
# include <memory>
# include "Colors.hpp"
# include "FunctionRef.hpp"
# include "MSAASampleCount.hpp"
# include "PointsAndVectors.hpp"
# include "Texture.hpp"

namespace s3d
{
	/// @brief 図形や文字を透明な画像にまとめ、全体の色や不透明度を変えて描ける 2D レイヤー
	/// @remark 次の例では、2 つの円の重なりも含めて全体を 50% の不透明度で描きます。
	/// @code
	/// Layer2D layer{ Size{ 240, 160 } };
	/// layer.render([]
	/// {
	/// 	Circle{ 90, 80, 60 }.draw(Palette::Orange);
	/// 	Circle{ 150, 80, 60 }.draw(Palette::Orange);
	/// });
	/// while (System::Update())
	/// {
	/// 	layer.draw({ 40, 40 }, ColorF{ 1.0, 0.5 });
	/// }
	/// @endcode
	/// @remark 図柄が変わらない間は draw() だけで再利用できます。個々の描画を透過させる場合は
	/// ScopedColorMul2D を使うと、レイヤーの確保や描画先の切り替えを省けます。
	class Layer2D
	{
	public:

		/// @brief 透明なレイヤーを作成します。
		/// @param size 画像のサイズ（各辺 1～16384 ピクセル）。範囲外は切り取られます。
		/// @param samples 記録時の MSAA サンプル数。既定は 4× です。
		/// @remark 図柄が収まる小さなサイズにすると、メモリと描画面積を節約できます。
		/// MSAASampleCount::NoMSAA ではさらにメモリと合成前の処理を減らせますが、図形の輪郭が粗くなります。
		/// @throws Error サイズやサンプル数が無効な場合、または描画先を作成できない場合
		[[nodiscard]]
		explicit Layer2D(Size size, MSAASampleCount samples = MSAASampleCount::X4MSAA);

		Layer2D(const Layer2D&) = delete;
		Layer2D& operator =(const Layer2D&) = delete;

		/// @brief 記録した画像を含めてレイヤーを移動します。
		/// @param other 移動元。再代入までは size() と getMSAASampleCount() だけを呼び出せます。
		[[nodiscard]]
		Layer2D(Layer2D&& other) noexcept;

		/// @brief 記録した画像を含めてレイヤーを移動代入します。
		/// @param other 移動元。再代入までは size() と getMSAASampleCount() だけを呼び出せます。
		/// @return *this
		Layer2D& operator =(Layer2D&& other) noexcept;

		~Layer2D();

		/// @brief レイヤーのサイズを返します。
		/// @return 画像のサイズ。移動元なら (0, 0)
		[[nodiscard]]
		Size size() const noexcept;

		/// @brief 記録時の MSAA サンプル数を返します。
		/// @return 作成時の設定。移動元なら MSAASampleCount::NoMSAA
		[[nodiscard]]
		MSAASampleCount getMSAASampleCount() const noexcept;

		/// @brief MSAA の設定を保ってサイズを変更し、記録を消去します。
		/// @param size 新しいサイズ。同じサイズなら記録を保持します。
		/// @throws Error 作成時と同じ制約を満たさない場合。元のレイヤーを保持します。
		void resize(Size size);

		/// @brief レイヤーを透明に戻し、色とアルファを記録します。
		/// @param paint 左上を原点に 1 座標単位を 1 ピクセルとして描く関数。その場で 1 回呼びます。
		/// @pre paint の中でこのレイヤーを移動・破棄しないでください。
		/// @return *this
		/// @remark 動く図柄には `layer.render(paint).draw(pos, ColorF{ 1.0, opacity });` と書けます。描画先は毎回再利用します。
		/// 外側の座標変換、色、クリッピング、カスタムシェーダを一時解除し、半透明の重なりを記録するブレンドで始めます。
		/// 関数内でブレンドを変更するときはアルファの書き込みが必要です。
		/// @throws Error 関数内で同じレイヤーを再記録、合成、サイズ変更、または getTexture() で参照しようとした場合
		/// @exception ... 描画状態を復元して paint の例外を伝えます。次の render() が成功するまで何も描きません。
		Layer2D& render(FunctionRef<void()> paint);

		/// @brief 記録した画像をテクスチャとして取得します。
		/// @return 画像をコピーせずに共有するテクスチャ。レイヤーの破棄後も使用できます。
		/// @remark `mesh.draw(layer.getTexture());` で、現在の描画状態を使ってメッシュに貼れます。
		/// 同じサイズで再記録すると、取得済みのテクスチャにも反映されます。サイズを変更すると、取得済みのテクスチャは元の画像を保持します。
		/// 記録中や記録に失敗した後は、次の記録が完了するまで取得済みのテクスチャを描画に使わないでください。
		/// @throws Error 未記録（サイズ変更後や記録失敗後を含む）、記録中、または移動元の場合
		[[nodiscard]]
		Texture getTexture() const;

		/// @brief レイヤー全体を原点に描きます。
		/// @param diffuse 描画時に乗算する色
		/// @return *this
		/// @see @ref layer_2d_draw
		const Layer2D& draw(const ColorF& diffuse = Palette::White) const;

		/// @brief レイヤー全体を指定した位置に描きます。
		/// @anchor layer_2d_draw
		/// @param pos レイヤーの左上の位置
		/// @param diffuse 描画時に乗算する色。各成分は 0～1 の範囲外でもそのまま使用します。
		/// @return *this
		/// @remark 未記録のときは何も描きません。位置だけを渡すときは `layer.draw(Vec2{ 40, 40 });` のように型を明示します。
		/// 標準シェーダで描き、呼び出し時の座標変換、色、クリッピング、サンプラー、ブレンドを適用します。
		/// 既定では描画先のアルファを保ち、別の Layer2D の render() 内ではアルファも合成します。
		/// @throws Error 同じレイヤーの render() 中の場合
		const Layer2D& draw(const Vec2& pos, const ColorF& diffuse = Palette::White) const;

	private:

		class Layer2DDetail;
		std::unique_ptr<Layer2DDetail> pImpl;

		Layer2DDetail& layer() const;
	};
}

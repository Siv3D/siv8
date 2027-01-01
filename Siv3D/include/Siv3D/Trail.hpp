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
# include "Array.hpp"
# include "Duration.hpp"
# include "Easing.hpp"
# include "FloatRect.hpp"
# include "LineCap.hpp"
# include "Optional.hpp"
# include "Scene.hpp"
# include "Vector4D.hpp"

namespace s3d
{
	class Texture;

	namespace detail
	{
		struct TrailMeshBuilder;
	}

	////////////////////////////////////////////////////////////////
	//
	//	TrailStyle
	//
	////////////////////////////////////////////////////////////////

	/// @brief 軌跡の描画設定
	/// @remark 幅と不透明度の関数には残り寿命の割合（追加時 1.0、消滅時 0.0）を渡します。nullptr で倍率を 1 に固定できます。
	/// カリングで除外された区間では両方の関数の評価を省くため、呼び出し回数に依存しない関数を指定してください。
	/// @remark 関数の中で描画中の軌跡を変更しないでください。
	struct TrailStyle
	{
		/// @brief 全幅の倍率。負の値は 0 とし、1 を超える値も使えます。
		double (*scale)(double) = EaseInQuad;

		/// @brief 不透明度の倍率。結果を 0～1 に制限します。
		double (*alpha)(double) = EaseInQuad;

		/// @brief カリングと枠の表示に使う幅の倍率の上限。0 以上で、scale が nullptr のときは 1 以上を指定します。
		/// @remark 描画時の幅は制限しません。実際の倍率がこの値を超えると、見える区間も除外されることがあります。
		/// 倍率が 1 を超えない場合は 1.0 を指定すると、判定範囲を狭められます。
		double maxScale = 2.0;

		/// @brief 先端の色。指定すると、区間ごとに尾の描画色から先端の色までを道のりに沿って補間します。
		Optional<ColorF> endColor;

		/// @brief 進行方向の左縁（V = 0）と右縁（V = 1）の不透明度の倍率
		Vec2 edgeAlpha{ 1.0, 1.0 };

		/// @brief テクスチャを繰り返す距離。正の値で U を Repeat、V を Clamp にし、0 では区間の全長に 1 枚を貼ります。
		double tileLength = 0.0;

		/// @brief 繰り返し時に U 座標に加える値。1 で 1 周です。
		double uOffset = 0.0;

		/// @brief 各区間の尾の形状。Square と Round はその位置の半幅だけ外側まで描きます。
		LineCap startCap = LineCap::Flat;

		/// @brief 各区間の先端の形状。例えば `{ .endCap = LineCap::Round }` で先端だけを丸くできます。
		LineCap endCap = LineCap::Flat;
	};

	////////////////////////////////////////////////////////////////
	//
	//	Trail
	//
	////////////////////////////////////////////////////////////////

	/// @brief 時間とともに消える 2D の軌跡
	/// @remark 更新と描画は独立しています。同じ履歴を異なる幅や色で重ね描きできます。
	/// @remark 寿命の境界が移動中の 2 点の間にある場合、尾の位置・色・幅を時刻で補間します。
	/// 補間した端は有効な点に数えません。最後の 1 点だけが残った場合も、そこに至る線は徐々に短くなります。
	/// @remark `Trail trail{ 150ms };` を用意し、毎フレーム `trail.update(Cursor::PosF()).draw(16, Palette::Cyan).draw(2);` でカーソルに残光を付けられます。
	/// @remark 反射や自己交差で帯が重なる部分では、半透明の色が重ねて描かれます。
	/// @remark 中心が明るく両縁が淡い軌跡は、幅方向（V 方向）に明暗を付けたテクスチャを使うと、
	/// 太さの異なる帯を何本も重ねずに 1 回の draw() で表現できます。
	/// @remark ScopedCullingRect2D の範囲外と判定できた区間は、draw() で帯の生成を省きます。
	/// 判定には TrailStyle::maxScale を使います。不透明度は判定に影響しません。
	/// 空のカリング矩形を指定した場合、draw() はすべての区間を除外します。
	/// @see drawBounds(), rebuildBounds()
	class Trail
	{
	public:

		/// @brief 軌跡を構成する 1 点
		struct Point
		{
			/// @brief 位置
			Vec2 pos{ 0, 0 };

			/// @brief 基準色
			ColorF color{ Palette::White };

			/// @brief 基準となる全幅
			double width = 1.0;
		};

		/// @brief 空の軌跡を作成します。
		/// @param lifeTimeSec 各点の寿命（秒）。0 以上
		[[nodiscard]]
		explicit Trail(double lifeTimeSec = 0.5) noexcept;

		/// @brief 空の軌跡を作成します。
		/// @param lifeTime 各点の寿命。0 以上
		[[nodiscard]]
		explicit Trail(const Duration& lifeTime) noexcept;

		Trail(const Trail&) = default;

		Trail(Trail&& other) noexcept;

		Trail& operator =(const Trail& other);

		Trail& operator =(Trail&& other) noexcept;

		/// @brief 既存の点を含む全体の寿命を変更します。
		/// @param lifeTimeSec 各点の寿命（秒）。0 以上
		/// @remark 期限に達した点は直ちに消え、寿命を延ばしても復活しません。寿命が 0 の間は点を記録しません。
		/// @return `*this`
		Trail& setLifeTime(double lifeTimeSec) noexcept;

		/// @brief 既存の点を含む全体の寿命を変更します。
		/// @param lifeTime 各点の寿命。0 以上
		/// @return `*this`
		Trail& setLifeTime(const Duration& lifeTime) noexcept;

		/// @brief 各点の寿命を秒で返します。
		[[nodiscard]]
		double getLifeTime() const noexcept;

		/// @brief 指定した点数分の記憶領域を確保します。点数の上限にはなりません。
		/// @param count 点数
		/// @return `*this`
		Trail& reserve(size_t count);

		/// @brief 記憶領域を保持したまま、すべての点を消去します。
		/// @return `*this`
		Trail& clear() noexcept;

		/// @brief 現在の点から区間のカリング用の範囲を再計算します。
		/// @remark 点が消えても古い範囲が残るため、画面外の帯を余分に描くことがあります。
		/// drawBounds() で △ が続くときに呼ぶと、その区間の描画を省けます。再計算には最古の区間の点数に比例する時間がかかります。
		/// @return `*this`
		Trail& rebuildBounds() noexcept;

		/// @brief 有効な点の個数を返します。
		[[nodiscard]]
		size_t size() const noexcept;

		/// @brief 有効な点がなければ true を返します。
		[[nodiscard]]
		bool isEmpty() const noexcept;

		/// @brief 古い順に点を取得します。
		/// @param index 0 以上 size() 未満のインデックス
		/// @return 記録した点のコピー
		[[nodiscard]]
		Point operator [](size_t index) const noexcept;

		/// @brief 最も古い点のコピーを返します。軌跡は空であってはいけません。
		[[nodiscard]]
		Point front() const noexcept;

		/// @brief 最新の点のコピーを返します。軌跡は空であってはいけません。
		[[nodiscard]]
		Point back() const noexcept;

		/// @brief 点の残り寿命を秒で返します。
		/// @param index 0 以上 size() 未満のインデックス
		[[nodiscard]]
		double remainingLife(size_t index) const noexcept;

		/// @brief 尾を残したまま、次に追加する点から別の区間を始めます。
		/// @return `*this`
		Trail& startNewSegment() noexcept;

		/// @brief 現在の時刻に点を追加します。区間内で直前と同じ位置なら、その点の時刻と色と幅を更新します。
		/// @param pos 位置
		/// @param color 基準色。各成分は 0～1 に制限せず、float の精度で記録します。
		/// @param width 基準となる全幅。0 以上
		/// @return `*this`
		Trail& add(Vec2 pos, const ColorF& color = Palette::White, double width = 1.0);

		/// @brief 時間を進め、寿命に達した点を取り除きます。
		/// @param deltaSec 経過時間（秒）。0 以上
		/// @remark 寿命の判定には最大 0.5 ナノ秒の許容差があります。
		/// @return `*this`
		Trail& update(double deltaSec = Scene::DeltaTime()) noexcept;

		/// @brief 時間を進め、寿命に達した点を取り除きます。
		/// @param deltaTime 経過時間。0 以上
		/// @return `*this`
		Trail& update(const Duration& deltaTime) noexcept;

		/// @brief 時間を進めてから、白・全幅 1 の点を追加します。
		/// @param pos 位置
		/// @param deltaSec 経過時間（秒）。0 以上
		/// @return `*this`
		Trail& update(Vec2 pos, double deltaSec = Scene::DeltaTime());

		/// @brief 時間を進めてから、白・全幅 1 の点を追加します。
		/// @param pos 位置
		/// @param deltaTime 経過時間。0 以上
		/// @return `*this`
		Trail& update(Vec2 pos, const Duration& deltaTime);

		/// @brief 軌跡を帯として描きます。移動していない点だけの区間は描きません。
		/// @param width 各点の全幅に掛ける倍率
		/// @param color 各点の色に掛ける色
		/// @param style 描画設定
		/// @return `*this`
		const Trail& draw(double width = 1.0, const ColorF& color = Palette::White, const TrailStyle& style = {}) const;

		/// @brief 各点に記録した幅と色でテクスチャ付きの帯を描きます。
		/// @param texture 使用するテクスチャ
		/// @param style 描画設定
		/// @return `*this`
		const Trail& draw(const Texture& texture, const TrailStyle& style = {}) const;

		/// @brief テクスチャ付きの帯を描きます。U は尾から先端、V は幅方向に対応します。
		/// @remark 線端の張り出しには、繰り返し時は模様の続きを、それ以外は画像の端の色を使います。
		/// @param width 各点の全幅に掛ける倍率
		/// @param texture 使用するテクスチャ
		/// @param color 各点の色に掛ける色
		/// @param style 描画設定
		/// @return `*this`
		const Trail& draw(double width, const Texture& texture, const ColorF& color = Palette::White, const TrailStyle& style = {}) const;

		/// @brief 区間ごとのカリング用の範囲を実線、今再計算した場合の異なる範囲を破線で描きます。
		/// @param width draw() と同じ全幅の倍率
		/// @param style draw() と同じ描画設定
		/// @remark ○ は描画対象、△ は再計算で除外可能、× は除外済み、＝ はカリング無効または判定の対象外を示します。
		/// 設定した関数は評価せず、TrailStyle::maxScale から幅の上限を求めます。
		/// 空のカリング矩形を指定した場合も、帯を描ける区間の枠と × を表示します。
		/// @remark 判定範囲を画面より小さくすると、除外した区間の枠も観察できます。再計算の結果は保存しません。
		/// @return `*this`
		/// @see rebuildBounds(), ScopedCullingRect2D
		const Trail& drawBounds(double width = 1.0, const TrailStyle& style = {}) const;

	private:

		friend struct detail::TrailMeshBuilder;

		struct Entry
		{
			Vec2 pos;
			Float4 color;
			double width;
			double arrival;
			double time;
			double distance;
			double invEdgeLength;
		};

		struct Edges
		{
			double left, top, right, bottom;
		};

		template <class Bounds>
		struct Segment
		{
			Bounds bounds{};
			double maxWidth = 0.0;
			size_t count = 0;
		};

		using ActiveSegment = Segment<Edges>;
		using ClosedSegment = Segment<FloatRect>;

		// Only the newest point can change width. Fold it in when the next point arrives.
		ActiveSegment m_active;
		Array<ClosedSegment> m_closed;
		size_t m_oldest = 0;

		Array<Entry> m_buffer;
		size_t m_first = 0;
		size_t m_size = 0;
		double m_time = 0.0;
		double m_rounding = 0.0;
		double m_lifeTime;
		Optional<double> m_tailTime;
		bool m_newSegment = true;

		[[nodiscard]]
		size_t slot(size_t index) const noexcept;

		[[nodiscard]]
		Segment<Edges> rebuiltOldest() const noexcept;

		[[nodiscard]]
		Optional<Entry> interpolatedTail() const noexcept;
	};
}

# include "detail/Trail.ipp"

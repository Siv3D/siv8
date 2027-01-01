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
# include <span>
# include <variant>
# include "2DShapes.hpp"
# include "FunctionRef.hpp"
# include "Hertz.hpp"
# include "ParticleStyle2D.hpp"
# include "Random.hpp"
# include "Scene.hpp"

namespace s3d
{
	class Texture;
	struct TextureRegion;
	class SpriteSheet;

	////////////////////////////////////////////////////////////////
	//
	//	ParticleRange
	//
	////////////////////////////////////////////////////////////////

	/// @brief 粒子の発生時に決まる固定値または一様乱数の範囲
	/// @tparam T double、Duration、または uint32
	/// @remark 例えば `.speed = 300` は固定、`.speed = { 120, 480 }` は粒子ごとに抽選します。上下限が同じなら抽選しません。
	template <class T>
	struct ParticleRange
	{
		static_assert(std::same_as<T, double> || std::same_as<T, Duration> || std::same_as<T, uint32>);

		/// @brief 下限
		T min;

		/// @brief 上限（下限以上）
		T max;

		/// @brief 固定値を指定します。
		[[nodiscard]]
		constexpr ParticleRange(T value) noexcept;

		/// @brief 下限と上限を指定します。
		[[nodiscard]]
		constexpr ParticleRange(T min, T max) noexcept;

		/// @brief `400ms` などの時間を固定値にします。
		template <class Rep, class Period>
		[[nodiscard]]
		constexpr ParticleRange(std::chrono::duration<Rep, Period> value) noexcept requires std::same_as<T, Duration>;

		/// @brief 固定の時間を秒で指定します。
		[[nodiscard]]
		constexpr ParticleRange(double seconds) noexcept requires std::same_as<T, Duration>;

		/// @brief 時間の範囲を秒で指定します。
		[[nodiscard]]
		constexpr ParticleRange(double minSec, double maxSec) noexcept requires std::same_as<T, Duration>;
	};

	////////////////////////////////////////////////////////////////
	//
	//	ParticleEmitter2D
	//
	////////////////////////////////////////////////////////////////

	/// @brief 単発と連続の両方に使える粒子の発生条件
	/// @remark 各範囲と発生位置は独立に抽選します。値を連動させる場合は ParticleSystem2D::add() を使います。
	/// 同じ乱数列を使うため、固定値を範囲指定に変えると、同じシードでも後続の抽選結果が変わります。
	struct ParticleEmitter2D
	{
		/// @brief 初速（px/s、0 以上）
		ParticleRange<double> speed = 100.0;

		/// @brief 飛ぶ方向（ラジアン、真上が 0、時計回りが正）。例 `{ -30_deg, 30_deg }` は上向きの扇形です。
		ParticleRange<double> direction = { 0_deg, 360_deg };

		/// @brief 寿命（正の時間）。例 `{ 150ms, 360ms }`
		ParticleRange<Duration> lifeTime = 1.0;

		/// @brief 発生後の一定の加速度（px/s²）
		Vec2 acceleration{ 0, 0 };

		/// @brief 基準の幅（px、0 以上）
		ParticleRange<double> size = 8.0;

		/// @brief 基準色
		ColorF color = Palette::White;

		/// @brief 初期の回転角（ラジアン、時計回りが正）
		ParticleRange<double> rotation = 0.0;

		/// @brief 角速度（rad/s）
		ParticleRange<double> angularVelocity = 0.0;

		/// @brief 発生位置からの相対座標。点、線分上、円内、長方形内のいずれかを指定します。
		/// @remark 図形の半径、幅、高さは 0 以上で指定します。
		std::variant<Vec2, Line, Circle, RectF> source = Vec2{ 0, 0 };

		/// @brief 画像の選択や揺れの位相などに使える任意の番号
		/// @remark `.tag = 2` は固定、`.tag = { 0, 3 }` は粒子ごとに 0～3 のいずれかを抽選します（両端を含み、重複可）。
		ParticleRange<uint32> tag = 0;
	};

	////////////////////////////////////////////////////////////////
	//
	//	Particle2D
	//
	////////////////////////////////////////////////////////////////

	/// @brief 1 個の粒子の現在の状態
	struct Particle2D
	{
		/// @brief 中心座標
		Vec2 pos{ 0, 0 };

		/// @brief 速度（px/s）
		Vec2 velocity{ 0, 0 };

		/// @brief 加速度（px/s²）
		Vec2 acceleration{ 0, 0 };

		/// @brief 寿命
		Duration lifeTime{ 1.0 };

		/// @brief 基準の幅（px）
		double size = 8.0;

		/// @brief 基準色
		ColorF color = Palette::White;

		/// @brief 回転角（ラジアン、時計回りが正）
		double rotation = 0.0;

		/// @brief 角速度（rad/s）
		double angularVelocity = 0.0;

		/// @brief 発生時に決まり、粒子が消えるまで変わらない任意の番号。シートの絵柄や再生開始位置の選択に使えます。
		/// @see ParticleEmitter2D::tag
		uint32 tag = 0;

		/// @brief 発生からの経過時間
		Duration age{ 0.0 };

		/// @brief 寿命に対する経過時間の割合を返します。
		/// @return 発生時は 0、寿命に達すると 1。寿命が 0 の場合は 1
		[[nodiscard]]
		constexpr double progress() const noexcept;
	};

	////////////////////////////////////////////////////////////////
	//
	//	ParticleFrame2D
	//
	////////////////////////////////////////////////////////////////

	/// @brief 粒子の連番を繰り返すときの設定
	struct ParticleLoopOptions2D
	{
		/// @brief 同じ長さの連番の本数。例えば 24 コマを 2 本に分けると、各 12 コマです。
		int32 variants = 1;

		/// @brief true なら、各連番の中で `tag / variants` コマ進めた位置から再生します（整数除算、末尾の次は先頭）。
		bool phaseByTag = false;
	};

	/// @brief スプライトシートから粒子ごとにコマを選ぶ方法
	/// @remark 連番を複数使う場合は、絵柄ごとに全コマを続けて並べます。先頭から `tag % variants` 番目の連番を選びます。
	/// variants が 0 以下、またはコマ数を割り切れない場合は描画しません。
	/// @code
	/// petals.draw(flowers, ParticleFrame2D::ByTag());
	/// flames.draw(fire, ParticleFrame2D::Loop(12_Hz, { .phaseByTag = true }));
	/// impacts.draw(rings, ParticleFrame2D::OverLife());
	/// @endcode
	class ParticleFrame2D
	{
	public:

		/// @brief `tag % コマ数` の静止画を選びます。全 4 種類から抽選するには発生時に `.tag = { 0, 3 }` とします。
		[[nodiscard]]
		static constexpr ParticleFrame2D ByTag() noexcept;

		/// @brief 粒子の寿命に合わせて先頭から末尾まで一度だけ再生します。
		/// @param variants 同じ長さの連番の本数
		[[nodiscard]]
		static constexpr ParticleFrame2D OverLife(int32 variants = 1) noexcept;

		/// @brief 各粒子の発生からの経過時間に合わせて繰り返し再生します。
		/// @param frameRate 1 秒あたりのコマ数。0 以下なら開始位置で停止します。
		/// @param options 絵柄の数と開始位置の設定
		/// @pre 粒子の経過秒数と frameRate の積が有限になるようにしてください。
		[[nodiscard]]
		static constexpr ParticleFrame2D Loop(Hertz frameRate, ParticleLoopOptions2D options = {}) noexcept;

	private:

		friend class ParticleSystem2D;

		enum class Mode : uint8 { ByTag, OverLife, Loop };

		Mode m_mode;
		bool m_phaseByTag;
		int32 m_variants;
		Hertz m_frameRate;

		constexpr ParticleFrame2D(Mode mode, int32 variants, Hertz frameRate, bool phaseByTag) noexcept;
	};

	////////////////////////////////////////////////////////////////
	//
	//	ParticleSystem2D
	//
	////////////////////////////////////////////////////////////////

	/// @brief 2D 粒子の放出・運動・描画を管理するグループ
	/// @remark 等加速度運動には `update()`、風や引力に応じて粒子の速度を変えるには `updateWithVelocity()` を使います。
	/// @pre 数値は有限で、計算結果が表現できる範囲で指定してください。
	/// @remark 発生済みの粒子は発生位置を動かしても追従しません。更新を休むと停止します。
	/// @remark 描画には現在のブレンド設定を使います。描画を繰り返しても、粒子の時間やグループの乱数列は進みません。
	/// @code
	/// ParticleSystem2D sparks;
	///
	/// // 毎フレーム
	/// sparks.update();
	/// if (MouseL.down())
	/// {
	///     sparks.emit(24, Cursor::PosF(), { .speed = { 120, 480 }, .lifeTime = { 150ms, 360ms } });
	/// }
	/// sparks.draw({ .scaleY = { 6, 1 }, .tint = Palette::Orange, .alignToVelocity = true });
	/// @endcode
	class ParticleSystem2D
	{
	public:

		/// @brief 連続放出が停止した空のグループを作成します。
		/// @param maxParticles 生存数の上限。0 なら追加しません。満杯のときは新しい粒子を捨てます。
		[[nodiscard]]
		explicit ParticleSystem2D(size_t maxParticles = 4096);

		ParticleSystem2D(const ParticleSystem2D&) = delete;
		ParticleSystem2D& operator =(const ParticleSystem2D&) = delete;
		ParticleSystem2D(ParticleSystem2D&&) noexcept = default;
		ParticleSystem2D& operator =(ParticleSystem2D&&) noexcept = default;

		////////////////////////////////////////////////////////////////
		//
		//	emit / add
		//
		////////////////////////////////////////////////////////////////

		/// @brief 粒子を経過時間 0 で直ちに追加します。連続放出の設定や起点は変えません。
		/// @param count 追加したい個数
		/// @param pos 発生位置
		/// @param emitter 発生条件。省略すると点から全方向に放出します。
		/// @return 上限までに追加できた個数
		/// @throws Error 範囲の上下限が逆、速さや幅が負、または寿命が 0 以下の場合
		size_t emit(size_t count, Vec2 pos, const ParticleEmitter2D& emitter = {});

		/// @brief 粒子を 1 個追加します。age を指定する場合はその時点の位置や速度を渡します。
		/// @param particle 追加する粒子
		/// @return 追加した場合は true、上限に達しているか寿命が尽きている場合は false
		/// @throws Error 幅、寿命、経過時間のいずれかが負の場合
		bool add(const Particle2D& particle);

		////////////////////////////////////////////////////////////////
		//
		//	setEmitter / setEmitterPos / stopEmission
		//
		////////////////////////////////////////////////////////////////

		/// @brief 連続放出を設定します。最初の 1 個は 1 周期後に発生します。
		/// @param rate 1 秒あたりの個数。0 は stopEmission() と同じです。
		/// @param emitter 今後の発生に使う条件。設定時の値をコピーして保持します。
		/// @return `*this`
		/// @remark 放出中の変更では 1 周期のうち既に進んだ割合を保ちます。
		/// @remark 一定の放出を続けたときの平均生存数の目安は、毎秒の放出数 × 平均寿命（秒）です。
		/// 例えば毎秒 200 個、寿命 0.5 秒なら約 100 個です。上限を決めるときは、単発の emit() で同時に増える分も考慮します。
		/// @throws Error rate が負、または発生条件が emit() の要件を満たさない場合
		ParticleSystem2D& setEmitter(Hertz rate, const ParticleEmitter2D& emitter = {}) SIV3D_LIFETIMEBOUND;

		/// @brief 時間を進めずに次の移動の起点を置き直します。瞬間移動のときに使えます。
		/// @param pos 新しい発生位置
		/// @return `*this`
		ParticleSystem2D& setEmitterPos(Vec2 pos) noexcept SIV3D_LIFETIMEBOUND;

		/// @brief 連続放出を停止し、周期の端数を捨てます。既存の粒子と発生位置は保ちます。
		/// @return `*this`
		ParticleSystem2D& stopEmission() noexcept SIV3D_LIFETIMEBOUND;

		////////////////////////////////////////////////////////////////
		//
		//	update
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在の発生位置（未設定なら原点）で時間を進め、寿命に達した粒子を除きます。
		/// @param deltaSec 経過時間（秒、0 以上）
		/// @return `*this`
		/// @remark 寿命の判定には、0.5 ナノ秒と寿命の 100 万分の 1 のうち小さい方を許容差として使います。
		/// @remark 連続放出は区間の終端を含め、発生時刻からの時間だけ粒子を進めます。
		/// 1 回の更新で直近の maxParticles() 個までを古い順に試し、空きがなくなると打ち切ります。
		/// 省略分は抽選せず、次回に繰り越しません。
		/// @throws Error 経過時間が負の場合
		ParticleSystem2D& update(double deltaSec = Scene::DeltaTime()) SIV3D_LIFETIMEBOUND;

		/// @brief 現在の発生位置で時間を進めます。
		/// @param deltaTime 経過時間（0 以上）
		/// @return `*this`
		/// @see update(double)
		ParticleSystem2D& update(const Duration& deltaTime) SIV3D_LIFETIMEBOUND;

		/// @brief 前回の位置から pos へ直線移動し、各発生時刻の位置から放出します。
		/// @param pos 今回の発生位置。起点が未設定の場合はこの位置から開始します。
		/// @param deltaSec 経過時間（秒、0 以上）。0 なら起点だけを置き直します。
		/// @return `*this`
		/// @see update(double)
		ParticleSystem2D& update(Vec2 pos, double deltaSec = Scene::DeltaTime()) SIV3D_LIFETIMEBOUND;

		/// @brief 発生位置を移動しながら時間を進めます。
		/// @param pos 今回の発生位置
		/// @param deltaTime 経過時間（0 以上）
		/// @return `*this`
		/// @see update(Vec2, double)
		ParticleSystem2D& update(Vec2 pos, const Duration& deltaTime) SIV3D_LIFETIMEBOUND;

		////////////////////////////////////////////////////////////////
		//
		//	updateWithVelocity
		//
		////////////////////////////////////////////////////////////////

		/// @brief 更新前の粒子とその粒子を進める秒数から、区間の初速（px/s）を返す関数
		using VelocityFunction = FunctionRef<Vec2(const Particle2D&, double)>;

		/// @brief 粒子ごとに速度を決めてから、`update()` と同様に時間を進めます。
		/// @anchor particle_update_with_velocity
		/// @param velocity 区間の初速を返す関数。今回の更新中だけ使います。
		/// @param deltaSec 経過時間（秒、0 以上）
		/// @return `*this`
		/// @remark 関数の第 1 引数は更新直前の粒子、第 2 引数はその粒子を進める秒数です。粒子への参照は関数内だけで有効です。
		/// 途中で発生した粒子には発生後の秒数を渡し、進める時間が 0 の粒子と今回寿命に達する粒子には呼び出しません。
		/// 戻り値を初速として粒子の加速度を適用します。流れの速度だけで動かす場合は加速度を 0 にします。
		/// @pre 関数内で更新中のグループを変更したり、その粒子を列挙したりしないでください。
		/// @throws Error 経過時間が負の場合
		/// @exception ... 関数が送出した例外を伝播します。処理済みの変更は残ります。
		/// @see update(double)
		/// @code
		/// smoke.updateWithVelocity([&](const Particle2D& p, double)
		/// {
		///     return noise.noiseWithGradient(p.pos / 128).curl2D() * 90 + Vec2{ 0, -60 };
		/// });
		/// @endcode
		ParticleSystem2D& updateWithVelocity(VelocityFunction velocity, double deltaSec = Scene::DeltaTime()) SIV3D_LIFETIMEBOUND;

		/// @brief 粒子ごとに速度を決めて時間を進めます。
		/// @param velocity 区間の初速を返す関数
		/// @param deltaTime 経過時間（0 以上）
		/// @return `*this`
		/// @see @ref particle_update_with_velocity
		ParticleSystem2D& updateWithVelocity(VelocityFunction velocity, const Duration& deltaTime) SIV3D_LIFETIMEBOUND;

		/// @brief 発生位置を移動しながら粒子ごとに速度を決めて時間を進めます。
		/// @param pos 今回の発生位置
		/// @param velocity 区間の初速を返す関数
		/// @param deltaSec 経過時間（秒、0 以上）。0 なら起点だけを置き直します。
		/// @return `*this`
		/// @see @ref particle_update_with_velocity, update(Vec2, double)
		ParticleSystem2D& updateWithVelocity(Vec2 pos, VelocityFunction velocity, double deltaSec = Scene::DeltaTime()) SIV3D_LIFETIMEBOUND;

		/// @brief 発生位置を移動しながら粒子ごとに速度を決めて時間を進めます。
		/// @param pos 今回の発生位置
		/// @param velocity 区間の初速を返す関数
		/// @param deltaTime 経過時間（0 以上）
		/// @return `*this`
		/// @see @ref particle_update_with_velocity, update(Vec2, double)
		ParticleSystem2D& updateWithVelocity(Vec2 pos, VelocityFunction velocity, const Duration& deltaTime) SIV3D_LIFETIMEBOUND;

		////////////////////////////////////////////////////////////////
		//
		//	draw
		//
		////////////////////////////////////////////////////////////////

		/// @brief 各粒子を一辺 size の正方形として、スタイルを適用して追加順に描きます。
		/// @param style 生存中の全粒子に適用する描画設定
		/// @return `*this`
		const ParticleSystem2D& draw(const ParticleStyle2D& style = {}) const SIV3D_LIFETIMEBOUND;

		/// @brief 各粒子の幅を size とし、元の縦横比を保った画像にスタイルを適用して描きます。
		/// @param texture テクスチャ
		/// @param style 描画設定
		/// @remark 透明な余白も描画面積に含まれます。例えば左右の余白を除いて幅が半分の TextureRegion を使う場合、
		/// 粒子の size も半分にすると、絵の大きさを保ったまま描画面積を減らせます。
		/// @return `*this`
		const ParticleSystem2D& draw(const Texture& texture, const ParticleStyle2D& style = {}) const SIV3D_LIFETIMEBOUND;

		/// @brief 部分テクスチャの描画サイズの縦横比で描きます。
		/// @param region 部分テクスチャ。描画サイズが負の軸は反転し、幅か高さが 0 なら描画しません。
		/// @param style 描画設定
		/// @return `*this`
		const ParticleSystem2D& draw(const TextureRegion& region, const ParticleStyle2D& style = {}) const SIV3D_LIFETIMEBOUND;

		/// @brief 粒子の tag で静止画を選びます。ParticleFrame2D::ByTag() を指定するのと同じです。
		/// @param sheet シート全体または clip() で切り出した範囲
		/// @param style 描画設定
		/// @return `*this`
		/// @remark 全粒子で同じコマを描くなら、`draw(sheet[i], style)` でコマ選択を 1 回にまとめられます。
		/// @see @ref particle_draw_sheet
		const ParticleSystem2D& draw(const SpriteSheet& sheet, const ParticleStyle2D& style = {}) const SIV3D_LIFETIMEBOUND;

		/// @brief 粒子ごとにコマを選び、追加順に描きます。幅を size として、コマの縦横比を保った画像にスタイルを適用します。
		/// @anchor particle_draw_sheet
		/// @param sheet シート全体または clip() で切り出した範囲。空なら描画しません。
		/// @param frame コマの選び方
		/// @param style 描画設定
		/// @return `*this`
		const ParticleSystem2D& draw(const SpriteSheet& sheet, const ParticleFrame2D& frame,
			const ParticleStyle2D& style = {}) const SIV3D_LIFETIMEBOUND;

		/// @brief 粒子ごとのコマ番号を関数で指定して描きます。静止画と長さの異なる連番などを混在させられます。
		/// @param sheet シート全体または clip() で切り出した範囲。空なら描画しません。
		/// @param selectFrame 範囲の先頭を 0 としたコマ番号を返す関数。範囲外ならその粒子を描きません。
		/// @param style 描画設定
		/// @return `*this`
		/// @remark selectFrame は今回の描画中だけ使います。関数内で描画中のグループやシートを変更しないでください。
		/// @see @ref particle_draw_sheet
		const ParticleSystem2D& draw(const SpriteSheet& sheet, FunctionRef<int32(const Particle2D&)> selectFrame,
			const ParticleStyle2D& style = {}) const SIV3D_LIFETIMEBOUND;

		////////////////////////////////////////////////////////////////
		//
		//	particles / size / isEmpty / maxParticles
		//
		////////////////////////////////////////////////////////////////

		/// @brief 生存中の粒子を追加順に参照します。
		/// @return 次の変更、移動、破棄まで有効な読み取り専用ビュー
		/// @remark 一時オブジェクトへの連鎖呼び出しで取得したビューは保存しないでください。
		[[nodiscard]]
		std::span<const Particle2D> particles() const& noexcept SIV3D_LIFETIMEBOUND;

		std::span<const Particle2D> particles() const&& = delete;

		/// @brief 生存中の粒子数を返します。
		[[nodiscard]]
		size_t size() const noexcept;

		/// @brief 生存中の粒子がないかを返します。
		[[nodiscard]]
		bool isEmpty() const noexcept;

		/// @brief 生存数の上限を返します。
		[[nodiscard]]
		size_t maxParticles() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	reserve / clear / restart
		//
		////////////////////////////////////////////////////////////////

		/// @brief 上限の範囲内で粒子の格納領域を事前に確保します。
		/// @param count 確保したい個数
		/// @return `*this`
		ParticleSystem2D& reserve(size_t count) SIV3D_LIFETIMEBOUND;

		/// @brief 粒子だけを消去します。連続放出、乱数、確保領域はそのままです。
		/// @return `*this`
		ParticleSystem2D& clear() noexcept SIV3D_LIFETIMEBOUND;

		/// @brief 粒子を消去し、周期の端数、位置履歴、乱数を初期状態に戻します。
		/// @return `*this`
		/// @remark 連続放出の設定と停止状態は保ちます。同じビルド、シード、設定、操作列で放出を再現できます。
		ParticleSystem2D& restart() noexcept SIV3D_LIFETIMEBOUND;

		/// @brief 初期シードを変更して再スタートします。
		/// @param seed 新しい初期シード
		/// @return `*this`
		ParticleSystem2D& restart(uint64 seed) noexcept SIV3D_LIFETIMEBOUND;

	private:

		Array<Particle2D> m_particles;
		size_t m_maxParticles;
		uint64 m_seed;
		DefaultRNG m_rng;
		ParticleEmitter2D m_emitter;
		Optional<Vec2> m_emitterPos;
		double m_rate = 0.0;
		double m_phase = 0.0;

		template <class Velocity>
		ParticleSystem2D& updateImpl(Optional<Vec2> pos, double deltaSec, Velocity velocity);
	};
}

# include "detail/ParticleSystem2D.ipp"

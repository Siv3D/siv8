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
# include <initializer_list>
# include <span>
# include "Array.hpp"
# include "Duration.hpp"
# include "Easing.hpp"

namespace s3d
{
	namespace detail
	{
		template <class T>
		concept KeyframeValue = std::copy_constructible<T> && (Concept::FloatingPoint<T> || HasLerp<T>);
	}

	////////////////////////////////////////////////////////////////
	//
	//	KeyframeTrack
	//
	////////////////////////////////////////////////////////////////

	/// @brief 時刻と値の組を保持し、指定した時刻の値を補間するトラック
	/// @tparam T 浮動小数点型、または `HasLerp` を満たす型（`Vec2`、`ColorF` など）。コピー構築できる必要があります。
	/// @remark 例えば `const KeyframeTrack<double> scale{ { 0s, 0.0 }, { 300ms, 1.2, EaseOutCubic }, { 500ms, 1.0 } };` を
	/// ループの外で作成し、毎フレーム `scale(watch.elapsed())` で倍率を取得します。
	/// 複数のトラックに同じ時刻を渡すと同期し、時刻を戻すと逆再生できます。
	/// @remark ムーブ元のトラックは、別のトラックを代入してから評価や端点の取得に使ってください。
	template <detail::KeyframeValue T>
	class KeyframeTrack
	{
	public:

		/// @brief 区間の進捗を補間率に変換する関数
		using EasingFunction = double (*)(double);

		/// @brief 指定した時刻に到達する値と、そこまでの変化の仕方
		struct Key
		{
			/// @brief キーの時刻。負の時刻も指定できます。
			Duration time;

			/// @brief この時刻での値
			T value;

			/// @brief 直前のキーからこのキーまでのイージング。先頭のキーでは呼び出されません。
			/// @remark 省略すると線形補間します。`Easing::Zero` を指定すると、直前の値を保ち、この時刻に切り替わります。
			EasingFunction easeFromPrevious = EaseInLinear;
		};

		/// @brief 初期化リストのキーをコピーしてトラックを作成します。
		/// @param keys 時刻の昇順に並べた 1 個以上のキー
		/// @throws Error キーが空、時刻が有限でない、時刻が重複または逆順、イージングが `nullptr` のいずれかの場合
		[[nodiscard]]
		KeyframeTrack(std::initializer_list<Key> keys);

		/// @brief 配列からトラックを作成します。`std::move(keys)` で配列の所有権を渡せます。
		/// @param keys 時刻の昇順に並べた 1 個以上のキー
		/// @throws Error 初期化リストからの構築と同じ条件を満たさない場合
		[[nodiscard]]
		explicit KeyframeTrack(Array<Key> keys);

		/// @brief 指定した時刻の値を返します。
		/// @param time 有限の時刻
		/// @pre イージング関数内で評価中のトラックを変更しないでください。
		/// @return キー時刻ではそのキーの値、範囲外では最寄りの端の値、キー間では補間した値
		/// @remark キー間でのみ到着側のイージングを適用し、その結果を範囲制限せず `Math::Lerp` に渡します。
		[[nodiscard]]
		T operator ()(Duration time) const;

		/// @brief 秒で指定した時刻の値を返します。
		/// @param timeSec 有限の時刻（秒）。例えば `0.5` は `500ms` と同じです。
		/// @see operator ()(Duration) const
		[[nodiscard]]
		T operator ()(Concept::FloatingPoint auto timeSec) const;

		/// @brief 最初のキーの時刻を返します。
		[[nodiscard]]
		Duration startTime() const noexcept;

		/// @brief 最後のキーの時刻を返します。
		[[nodiscard]]
		Duration endTime() const noexcept;

		/// @brief キーの一覧を取得します。
		/// @return トラックの破棄・代入・ムーブまで有効な読み取り専用の範囲
		[[nodiscard]]
		std::span<const Key> keys() const& noexcept SIV3D_LIFETIMEBOUND;

		/// @brief 一時オブジェクトからの借用を禁止します。
		std::span<const Key> keys() const&& = delete;

	private:

		Array<Key> m_keys;
	};
}

# include "detail/KeyframeTrack.ipp"

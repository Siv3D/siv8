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
# include <compare>
# include "Common.hpp"
# include "detail/ClockSource.hpp"
# include "FormatData.hpp"
# include "Duration.hpp"
# include "PredefinedYesNo.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	BasicTimer
	//
	////////////////////////////////////////////////////////////////

	/// @brief 時間源を型で指定するタイマー
	/// @tparam Source 組み込みの時間源、または自作時計を使う場合は `ISteadyClock`
	/// @remark 通常は `Timer`、`AppTimer`、`RealtimeTimer` のいずれかを使います。
	/// 時間は符号付き 64 ビットのナノ秒で表せる範囲とし、設定時にナノ秒単位に丸めます。
	template <detail::ClockSource Source>
	class BasicTimer
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(constructors)
		//
		////////////////////////////////////////////////////////////////

		/// @brief タイマーを作成します。
		/// @param duration カウントダウン時間
		/// @param startImmediately `StartImmediately::Yes` で計測を開始します。省略時は未開始です。
		[[nodiscard]]
		explicit BasicTimer(const Duration& duration = SecondsF{ 0 }, StartImmediately startImmediately = StartImmediately::No) noexcept
			requires detail::BuiltinClockSource<Source>;

		/// @brief 自作時計を使い、タイマーを作成します。
		/// @param clock コピー先を含む利用期間中に有効な自作時計。所有権は移りません。
		/// @param duration カウントダウン時間
		/// @param startImmediately `StartImmediately::Yes` で計測を開始します。省略時は未開始です。
		[[nodiscard]]
		explicit BasicTimer(ISteadyClock& clock, const Duration& duration = SecondsF{ 0 }, StartImmediately startImmediately = StartImmediately::No) noexcept
			requires std::same_as<Source, ISteadyClock>;

		////////////////////////////////////////////////////////////////
		//
		//	isStarted
		//
		////////////////////////////////////////////////////////////////

		/// @brief タイマーが動作中であるかを示します（開始後の一時停止も動作中に含みます）。
		/// @return タイマーが開始されている、または開始後一時停止中である場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isStarted() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isPaused
		//
		////////////////////////////////////////////////////////////////

		/// @brief タイマーが一時停止中であるかを示します。
		/// @return タイマーが開始後一時停止中である場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isPaused() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isRunning
		//
		////////////////////////////////////////////////////////////////

		/// @brief タイマーが時間を計測中であるかを示します。
		/// @return 開始後、タイマー自身が一時停止中でなく、残り時間がある場合は true、それ以外の場合は false
		/// @remark シーンを一時停止してもタイマー自身の状態は変化しません。
		[[nodiscard]]
		bool isRunning() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	reachedZero
		//
		////////////////////////////////////////////////////////////////

		/// @brief タイマーの残り時間が 0 に達しているかを返します。
		/// @remark 残り時間が 1 マイクロ秒未満のとき、`us()` が 0 でも満了していないことがあります。
		/// @return タイマーの残り時間が 0 に達している場合 true, それ以外の場合は false
		[[nodiscard]]
		bool reachedZero() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	start
		//
		////////////////////////////////////////////////////////////////

		/// @brief タイマーを開始・再開します。
		void start() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	pause
		//
		////////////////////////////////////////////////////////////////

		/// @brief 開始しているタイマーを一時停止します。
		void pause() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	resume
		//
		////////////////////////////////////////////////////////////////

		/// @brief タイマーが一時停止中である場合、再開します。
		void resume() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	reset
		//
		////////////////////////////////////////////////////////////////

		/// @brief タイマーを停止し、残り時間を最初の状態にリセットします。
		void reset() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	restart
		//
		////////////////////////////////////////////////////////////////

		/// @brief 残り時間を最初の状態にリセットしてタイマーを再び開始します。
		void restart() noexcept;

		/// @brief カウントダウン時間を変更して、タイマーを再び最初から開始します。
		/// @param duration 新しいカウントダウン時間
		void restart(const Duration& duration) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	set
		//
		////////////////////////////////////////////////////////////////

		/// @brief タイマーのカウントダウン時間を変更し、残り時間も最初からにリセットします。
		/// @param duration 新しいカウントダウン時間
		void set(const Duration& duration) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setRemaining
		//
		////////////////////////////////////////////////////////////////

		/// @brief 開始・一時停止の状態やカウントダウン時間を保ったまま、残り時間を変更します。
		/// @param remaining タイマーの新しい残り時間
		/// @remark 開始前でも変更はすぐに反映されます。残り時間が正のカウントダウン時間を超えている間、進み具合は開始時の値です。
		void setRemaining(const Duration& remaining) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	d, d64, dF
		//
		////////////////////////////////////////////////////////////////

		/// @brief 残り時間を [日] で返します。
		/// @return 残り時間 [日]
		[[nodiscard]]
		int32 d() const noexcept;

		/// @brief 残り時間を [日] で返します。
		/// @return 残り時間 [日]
		[[nodiscard]]
		int64 d64() const noexcept;

		/// @brief 残り時間を [日] で返します。
		/// @return 残り時間 [日]
		[[nodiscard]]
		double dF() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	h, h64, hF
		//
		////////////////////////////////////////////////////////////////

		/// @brief 残り時間を [時] で返します。
		/// @return 残り時間 [時]
		[[nodiscard]]
		int32 h() const noexcept;

		/// @brief 残り時間を [時] で返します。
		/// @return 残り時間 [時]
		[[nodiscard]]
		int64 h64() const noexcept;

		/// @brief 残り時間を [時] で返します。
		/// @return 残り時間 [時]
		[[nodiscard]]
		double hF() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	min, min64, minF
		//
		////////////////////////////////////////////////////////////////

		/// @brief 残り時間を [分] で返します。
		/// @return 残り時間 [分]
		[[nodiscard]]
		int32 min() const noexcept;

		/// @brief 残り時間を [分] で返します。
		/// @return 残り時間 [分]
		[[nodiscard]]
		int64 min64() const noexcept;

		/// @brief 残り時間を [分] で返します。
		/// @return 残り時間 [分]
		[[nodiscard]]
		double minF() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	s, s64, sF
		//
		////////////////////////////////////////////////////////////////

		/// @brief 残り時間を [秒] で返します。
		/// @return 残り時間 [秒]
		[[nodiscard]]
		int32 s() const noexcept;

		/// @brief 残り時間を [秒] で返します。
		/// @return 残り時間 [秒]
		[[nodiscard]]
		int64 s64() const noexcept;

		/// @brief 残り時間を [秒] で返します。
		/// @return 残り時間 [秒]
		[[nodiscard]]
		double sF() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	s_ceil, s64_ceil
		//
		////////////////////////////////////////////////////////////////

		/// @brief 残り時間を [秒] で返します。小数点以下は切り上げられます。
		/// @remark 例: 残り 2.1 秒の場合、3 を返します。
		/// @return 残り時間 [秒]
		[[nodiscard]]
		int32 s_ceil() const noexcept;

		/// @brief 残り時間を [秒] で返します。小数点以下は切り上げられます。
		/// @remark 例: 残り 2.1 秒の場合、3 を返します。
		/// @return 残り時間 [秒]
		[[nodiscard]]
		int64 s64_ceil() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	ms, ms64, msF
		//
		////////////////////////////////////////////////////////////////

		/// @brief 残り時間を [ミリ秒] で返します。
		/// @return 残り時間 [ミリ秒]
		[[nodiscard]]
		int32 ms() const noexcept;

		/// @brief 残り時間を [ミリ秒] で返します。
		/// @return 残り時間 [ミリ秒]
		[[nodiscard]]
		int64 ms64() const noexcept;

		/// @brief 残り時間を [ミリ秒] で返します。
		/// @return 残り時間 [ミリ秒]
		[[nodiscard]]
		double msF() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	us, us64, usF
		//
		////////////////////////////////////////////////////////////////

		/// @brief 残り時間を [マイクロ秒] で返します。
		/// @return 残り時間 [マイクロ秒]
		[[nodiscard]]
		int64 us() const noexcept;

		/// @brief 残り時間を [マイクロ秒] で返します。
		/// @return 残り時間 [マイクロ秒]
		[[nodiscard]]
		int64 us64() const noexcept;

		/// @brief 残り時間を [マイクロ秒] で返します。
		/// @return 残り時間 [マイクロ秒]
		[[nodiscard]]
		double usF() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	duration
		//
		////////////////////////////////////////////////////////////////

		/// @brief 設定されているカウントダウン時間を返します。
		/// @return 設定されているカウントダウン時間
		[[nodiscard]]
		Duration duration() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	remaining
		//
		////////////////////////////////////////////////////////////////

		/// @brief 残り時間を返します。
		/// @return 残り時間
		[[nodiscard]]
		Duration remaining() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	progress1_0
		//
		////////////////////////////////////////////////////////////////

		/// @brief タイマーの進み具合を 1 から 0 の範囲で返します。
		/// @return タイマーの進み具合 (1.0 から始まり、0.0 で終わる), カウントダウン時間が 0 の場合は 0
		[[nodiscard]]
		double progress1_0() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	progress0_1
		//
		////////////////////////////////////////////////////////////////

		/// @brief タイマーの進み具合を 0 から 1 の範囲で返します。
		/// @return タイマーの進み具合 (0.0 から始まり、1.0 で終わる), カウントダウン時間が 0 の場合は 1
		[[nodiscard]]
		double progress0_1() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	format
		//
		////////////////////////////////////////////////////////////////

		/// @brief 残り時間を文字列に変換します。
		/// DD		日 (00-)
		/// D		日 (0-)
		/// dd		日 (00-)
		/// d		日 (0-)
		/// HH		時 (00-)
		/// H		時 (0-)
		/// hh		時 (00-23)
		/// h		時 (0-23)
		/// MM		分 (00-)
		/// M		分 (0-)
		/// mm		分 (00-59)
		/// m		分 (0-59)
		/// SS		秒 (00-)
		/// S		秒 (0-)
		/// ss		秒 (00-59)
		/// s		秒 (0-59)
		/// X		ミリ秒 (0-)
		/// x		小数点以下 1 桁秒 (0-9)
		/// xx		小数点以下 2 桁秒 (00-99)
		/// xxx		小数点以下 3 桁秒 (000-999)
		/// @param format フォーマット指定
		/// @return フォーマットされた時間
		[[nodiscard]]
		String format(StringView format = U"H:mm:ss.xx") const;

		////////////////////////////////////////////////////////////////
		//
		//	operator <=>
		//
		////////////////////////////////////////////////////////////////

		/// @brief 残り時間を比較します。
		/// @param t タイマー
		/// @param time 比較する時間（ナノ秒単位には丸めません）
		/// @return `t.remaining() <=> time` の結果
		[[nodiscard]]
		friend auto operator <=>(const BasicTimer& t, const Duration& time) noexcept
		{
			return (t.sF() <=> time.count());
		}

		////////////////////////////////////////////////////////////////
		//
		//	operator <<
		//
		////////////////////////////////////////////////////////////////

		/// @brief 残り時間を出力します。
		/// @param output 出力ストリーム
		/// @param value タイマー
		/// @return 出力ストリーム
		friend std::ostream& operator <<(std::ostream& output, const BasicTimer& value)
		{
			return (output << value.format());
		}

		/// @brief 残り時間を出力します。
		/// @param output 出力ストリーム
		/// @param value タイマー
		/// @return 出力ストリーム
		friend std::wostream& operator <<(std::wostream& output, const BasicTimer& value)
		{
			return (output << value.format());
		}

		/// @brief 残り時間を出力します。
		/// @param output 出力ストリーム
		/// @param value タイマー
		/// @return 出力ストリーム
		friend std::basic_ostream<char32>& operator <<(std::basic_ostream<char32>& output, const BasicTimer& value)
		{
			return (output << value.format());
		}

		////////////////////////////////////////////////////////////////
		//
		//	Formatter
		//
		////////////////////////////////////////////////////////////////

		/// @brief 残り時間を文字列に変換します。
		/// @param formatData 文字列バッファ
		/// @param value タイマー
		/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
		friend void Formatter(FormatData& formatData, const BasicTimer& value)
		{
			formatData.string.append(value.format());
		}

	private:

		int64 m_durationNanosec = 0;

		detail::ClockTimePoint<Source> m_startTime = 0;

		int64 m_remainingNanosec = 0;

		[[no_unique_address]] detail::ClockStorage<Source> m_clock;

		bool m_isStarted = false;

		bool m_pausing = true;

		[[nodiscard]]
		int64 remainingNanosec() const noexcept;
	};

	/// @brief シーン時間で進むタイマー。シーンのポーズ・時間倍率・固定刻みに従い、同一フレーム内では時間が進みません。
	/// @remark シーンを一時停止すると残り時間も減らなくなります。ポーズの自動解除には `AppTimer` を使います。
	using Timer = BasicTimer<detail::SceneClock>;

	/// @brief アプリ時間で進むタイマー。シーンのポーズや時間倍率の影響を受けません。
	/// @remark 固定刻みとフレーム間隔の上限に従い、同一フレーム内では進みません。実時間のタイムアウトには `RealtimeTimer` を使います。
	using AppTimer = BasicTimer<detail::AppClock>;

	/// @brief 実時間で進むタイマー。フレーム更新に依存せず、同一フレーム内でも時間が進みます。
	using RealtimeTimer = BasicTimer<detail::RealtimeClock>;
}

# include "detail/Timer.ipp"

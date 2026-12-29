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
	//	BasicStopwatch
	//
	////////////////////////////////////////////////////////////////

	/// @brief 時間源を型で指定するストップウォッチ
	/// @tparam Source 組み込みの時間源、または自作時計を使う場合は `ISteadyClock`
	/// @remark 通常は `Stopwatch`、`AppStopwatch`、`RealtimeStopwatch` のいずれかを使います。
	/// 時間は符号付き 64 ビットのナノ秒で表せる範囲とし、設定時にナノ秒単位に丸めます。
	template <detail::ClockSource Source>
	class BasicStopwatch
	{
	public:

		/// @brief 既定の計測速度
		static constexpr double DefaultSpeed = 1.0;

		////////////////////////////////////////////////////////////////
		//
		//	(constructors)
		//
		////////////////////////////////////////////////////////////////

		/// @brief ストップウォッチを作成します。
		/// @param startImmediately `StartImmediately::Yes` で計測を開始します。省略時は未開始です。
		[[nodiscard]]
		explicit BasicStopwatch(StartImmediately startImmediately = StartImmediately::No) noexcept
			requires detail::BuiltinClockSource<Source>;

		/// @brief 指定した経過時間から始まるストップウォッチを作成します。
		/// @param startTime 初期の経過時間（負の値も指定できます）
		/// @param startImmediately `StartImmediately::Yes` で計測を開始します。省略時は一時停止中です。
		[[nodiscard]]
		explicit BasicStopwatch(const Duration& startTime, StartImmediately startImmediately = StartImmediately::No) noexcept
			requires detail::BuiltinClockSource<Source>;

		/// @brief 自作時計を使い、ストップウォッチを作成します。
		/// @param clock コピー先を含む利用期間中に有効な自作時計。所有権は移りません。
		/// @param startImmediately `StartImmediately::Yes` で計測を開始します。省略時は未開始です。
		[[nodiscard]]
		explicit BasicStopwatch(ISteadyClock& clock, StartImmediately startImmediately = StartImmediately::No) noexcept
			requires std::same_as<Source, ISteadyClock>;

		/// @brief 自作時計を使い、指定した経過時間から始まるストップウォッチを作成します。
		/// @param clock コピー先を含む利用期間中に有効な自作時計。所有権は移りません。
		/// @param startTime 初期の経過時間（負の値も指定できます）
		/// @param startImmediately `StartImmediately::Yes` で計測を開始します。省略時は一時停止中です。
		[[nodiscard]]
		explicit BasicStopwatch(ISteadyClock& clock, const Duration& startTime, StartImmediately startImmediately = StartImmediately::No) noexcept
			requires std::same_as<Source, ISteadyClock>;

		////////////////////////////////////////////////////////////////
		//
		//	isStarted
		//
		////////////////////////////////////////////////////////////////

		/// @brief ストップウォッチが動作中であるかを示します（開始後の一時停止も動作中に含みます）。
		/// @return ストップウォッチが開始されている、または開始後一時停止中である場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isStarted() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isPaused
		//
		////////////////////////////////////////////////////////////////

		/// @brief ストップウォッチが一時停止中であるかを示します。
		/// @return ストップウォッチが開始後一時停止中である場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isPaused() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isRunning
		//
		////////////////////////////////////////////////////////////////

		/// @brief ストップウォッチが時間を計測中であるかを示します。
		/// @return 開始後、ストップウォッチ自身が一時停止中でなければ true、それ以外の場合は false
		/// @remark シーンを一時停止してもストップウォッチ自身の状態は変化しません。
		[[nodiscard]]
		bool isRunning() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	start
		//
		////////////////////////////////////////////////////////////////

		/// @brief ストップウォッチを開始・再開します。
		void start() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	pause
		//
		////////////////////////////////////////////////////////////////

		/// @brief 開始しているストップウォッチを一時停止します。
		void pause() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	resume
		//
		////////////////////////////////////////////////////////////////

		/// @brief ストップウォッチが一時停止中である場合、再開します。
		void resume() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	reset
		//
		////////////////////////////////////////////////////////////////

		/// @brief ストップウォッチを停止し、経過時間を 0 にリセットします。
		void reset() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	restart
		//
		////////////////////////////////////////////////////////////////

		/// @brief 経過時間を 0 にリセットして、ストップウォッチを再び開始します。
		void restart() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	set
		//
		////////////////////////////////////////////////////////////////

		/// @brief ストップウォッチの経過時間を変更します。
		/// @param time 新しく設定する経過時間
		/// @remark 指定した時間だけ経過している状態にします。計測中であるかの状態は引き継がれます。
		void set(const Duration& time) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setSpeed, getSpeed
		//
		////////////////////////////////////////////////////////////////

		/// @brief 以降の計測速度を変更します。
		/// @param speed 時間源に対する倍率（有限の 0 以上の値）
		/// @remark 0 倍でも計測中の状態は変わりません。倍率は `reset()` や `restart()` の後も有効です。
		void setSpeed(double speed) noexcept;

		/// @brief このストップウォッチに設定した計測速度を返します。
		/// @return 時間源に対する倍率。シーンの時間倍率は含みません。
		[[nodiscard]]
		double getSpeed() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	d, d64, dF
		//
		////////////////////////////////////////////////////////////////

		/// @brief 経過時間を [日] で返します。
		/// @return 経過時間 [日]
		[[nodiscard]]
		int32 d() const noexcept;

		/// @brief 経過時間を [日] で返します。
		/// @return 経過時間 [日]
		[[nodiscard]]
		int64 d64() const noexcept;

		/// @brief 経過時間を [日] で返します。
		/// @return 経過時間 [日]
		[[nodiscard]]
		double dF() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	h, h64, hF
		//
		////////////////////////////////////////////////////////////////

		/// @brief 経過時間を [時] で返します。
		/// @return 経過時間 [時]
		[[nodiscard]]
		int32 h() const noexcept;

		/// @brief 経過時間を [時] で返します。
		/// @return 経過時間 [時]
		[[nodiscard]]
		int64 h64() const noexcept;

		/// @brief 経過時間を [時] で返します。
		/// @return 経過時間 [時]
		[[nodiscard]]
		double hF() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	min, min64, minF
		//
		////////////////////////////////////////////////////////////////

		/// @brief 経過時間を [分] で返します。
		/// @return 経過時間 [分]
		[[nodiscard]]
		int32 min() const noexcept;

		/// @brief 経過時間を [分] で返します。
		/// @return 経過時間 [分]
		[[nodiscard]]
		int64 min64() const noexcept;

		/// @brief 経過時間を [分] で返します。
		/// @return 経過時間 [分]
		[[nodiscard]]
		double minF() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	s, s64, sF
		//
		////////////////////////////////////////////////////////////////

		/// @brief 経過時間を [秒] で返します。
		/// @return 経過時間 [秒]
		[[nodiscard]]
		int32 s() const noexcept;

		/// @brief 経過時間を [秒] で返します。
		/// @return 経過時間 [秒]
		[[nodiscard]]
		int64 s64() const noexcept;

		/// @brief 経過時間を [秒] で返します。
		/// @return 経過時間 [秒]
		[[nodiscard]]
		double sF() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	ms, ms64, msF
		//
		////////////////////////////////////////////////////////////////

		/// @brief 経過時間を [ミリ秒] で返します。
		/// @return 経過時間 [ミリ秒]
		[[nodiscard]]
		int32 ms() const noexcept;

		/// @brief 経過時間を [ミリ秒] で返します。
		/// @return 経過時間 [ミリ秒]
		[[nodiscard]]
		int64 ms64() const noexcept;

		/// @brief 経過時間を [ミリ秒] で返します。
		/// @return 経過時間 [ミリ秒]
		[[nodiscard]]
		double msF() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	us, us64, usF
		//
		////////////////////////////////////////////////////////////////

		/// @brief 経過時間を [マイクロ秒] で返します。
		/// @return 経過時間 [マイクロ秒]
		[[nodiscard]]
		int64 us() const noexcept;

		/// @brief 経過時間を [マイクロ秒] で返します。
		/// @return 経過時間 [マイクロ秒]
		[[nodiscard]]
		int64 us64() const noexcept;

		/// @brief 経過時間を [マイクロ秒] で返します。
		/// @return 経過時間 [マイクロ秒]
		[[nodiscard]]
		double usF() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	elapsed
		//
		////////////////////////////////////////////////////////////////

		/// @brief 経過時間を返します。
		/// @return 経過時間
		[[nodiscard]]
		Duration elapsed() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	format
		//
		////////////////////////////////////////////////////////////////

		/// @brief 経過時間を文字列に変換します。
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

		/// @brief 経過時間を比較します。
		/// @param s ストップウォッチ
		/// @param time 比較する時間（ナノ秒単位には丸めません）
		/// @return `s.elapsed() <=> time` の結果
		[[nodiscard]]
		friend auto operator <=>(const BasicStopwatch& s, const Duration& time) noexcept
		{
			return (s.sF() <=> time.count());
		}

		////////////////////////////////////////////////////////////////
		//
		//	operator <<
		//
		////////////////////////////////////////////////////////////////

		/// @brief 経過時間を出力します。
		/// @param output 出力先のストリーム
		/// @param value ストップウォッチ
		/// @return 出力ストリーム
		friend std::ostream& operator <<(std::ostream& output, const BasicStopwatch& value)
		{
			return (output << value.format());
		}

		/// @brief 経過時間を出力します。
		/// @param output 出力先のストリーム
		/// @param value ストップウォッチ
		/// @return 出力ストリーム
		friend std::wostream& operator <<(std::wostream& output, const BasicStopwatch& value)
		{
			return (output << value.format());
		}

		/// @brief 経過時間を出力します。
		/// @param output 出力先のストリーム
		/// @param value ストップウォッチ
		/// @return 出力ストリーム
		friend std::basic_ostream<char32>& operator <<(std::basic_ostream<char32>& output, const BasicStopwatch& value)
		{
			return (output << value.format());
		}

		////////////////////////////////////////////////////////////////
		//
		//	Formatter
		//
		////////////////////////////////////////////////////////////////

		/// @brief 経過時間を文字列に変換します。
		/// @param formatData 文字列バッファ
		/// @param value ストップウォッチ
		/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
		friend void Formatter(FormatData& formatData, const BasicStopwatch& value)
		{
			formatData.string.append(value.format());
		}

	private:

		using time_point = detail::ClockTimePoint<Source>;

		time_point m_startTime = 0;

		int64 m_accumulatedNanosec = 0;

		double m_speed = DefaultSpeed;

		[[no_unique_address]] detail::ClockStorage<Source> m_clock;

		bool m_isStarted = false;

		bool m_pausing = true;

		[[nodiscard]]
		int64 elapsedNanosecAt(time_point now) const noexcept;

		[[nodiscard]]
		int64 elapsedNanosec() const noexcept;
	};

	/// @brief シーン時間で進むストップウォッチ。シーンのポーズ・時間倍率・固定刻みに従います。
	/// @remark 同一フレーム内では時間が進みません。処理時間の計測には `RealtimeStopwatch` を使います。
	using Stopwatch = BasicStopwatch<detail::SceneClock>;

	/// @brief アプリ時間で進むストップウォッチ。シーンのポーズや時間倍率の影響を受けません。
	/// @remark ポーズ中のメニュー演出に使えます。固定刻みとフレーム間隔の上限に従い、同一フレーム内では進みません。
	using AppStopwatch = BasicStopwatch<detail::AppClock>;

	/// @brief 実時間で進むストップウォッチ。フレーム更新に依存せず、同一フレーム内でも時間が進みます。
	/// @remark 処理の直前に `RealtimeStopwatch sw{ StartImmediately::Yes };` で計測を開始し、直後に `sw.usF()` で経過時間をマイクロ秒単位で取得できます。
	using RealtimeStopwatch = BasicStopwatch<detail::RealtimeClock>;
}

# include "detail/Stopwatch.ipp"

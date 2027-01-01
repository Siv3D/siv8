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
# include "Scene.hpp"

namespace s3d
{
	//
	// [Sine0_1]
	// 
	// 1.0 | **      **      **      **
	//     |*  *    *  *    *  *    *
	// 0.5 *    *  *    *  *    *  *
	//     |    *  *    *  *    *  *
	// 0.0 |     **      **      **
	//     ----------------------------
	//     0       1       2       3
	//
	// [Square0_1]
	// 
	// 1.0 ****    ****    ****    ****
	//     |
	// 0.5 |
	//     |  
	// 0.0 |   ****    ****    ****   
	//     ----------------------------
	//     0       1       2       3
	//
	// [Triangle0_1]
	// 
	// 1.0 |   *       *       *       
	//     |  * *     * *     * *     *
	// 0.5 | *   *   *   *   *   *   *
	//     |*     * *     * *     * *
	// 0.0 *       *       *       *
	//     ----------------------------
	//     0       1       2       3
	//
	// [Sawtooth0_1]
	// 
	// 1.0 |       -       -       -
	//     |     *       *       *
	// 0.5 |   *       *       *       *
	//     | *       *       *       *
	// 0.0 *       +       +       +
	//     ----------------------------
	//     0       1       2       3
	//
	// [Jump0_1]
	// 
	// 1.0 |  -^-     -^-     -^-     -
	//     | *   *   *   *   *   *   *
	// 0.5 |*     * *     * *     * *
	//     |*     * *     * *     * *
	// 0.0 *       *       *       *
	//     ----------------------------
	//     0       1       2       3
	//
	// 
	// 
	// [Sine1_1]
	// 
	// 1.0 | **      **      **      **
	//     |*  *    *  *    *  *    *
	// 0.0 *    *  *    *  *    *  *
	//     |    *  *    *  *    *  *
	//-1.0 |     **      **      **
	//     ----------------------------
	//     0       1       2       3
	//
	// [Square1_1]
	// 
	// 1.0 ****    ****    ****    ****
	//     |
	// 0.5 |
	//     |  
	//-1.0 |   ****    ****    ****   
	//     ----------------------------
	//     0       1       2       3
	//
	// [Triangle1_1]
	// 
	// 1.0 |   *       *       *       
	//     |  * *     * *     * *     *
	// 0.0 | *   *   *   *   *   *   *
	//     |*     * *     * *     * *
	//-1.0 *       *       *       *
	//     ----------------------------
	//     0       1       2       3
	//
	// [Sawtooth1_1]
	// 
	// 1.0 |       -       -       -
	//     |     *       *       *
	// 0.0 |   *       *       *       *
	//     | *       *       *       *
	//-1.0 *       +       +       +
	//     ----------------------------
	//     0       1       2       3
	//
	// [Jump1_1]
	// 
	// 1.0 |  -^-     -^-     -^-     -
	//     | *   *   *   *   *   *   *
	// 0.0 |*     * *     * *     * *
	//     |*     * *     * *     * *
	//-1.0 *       *       *       *
	//     ----------------------------
	//     0       1       2       3
	//

	/// @brief 周期または周波数を指定して、経過時間に応じた波形の値を取得します。
	/// @anchor periodic_frequency
	/// @remark `Sine0_1(2_Hz)` と `Sine0_1(500ms)` はどちらも 1 秒に 2 周します。`Sine0_1(2)` は 2 秒で 1 周します。
	/// 周波数と経過時間はどちらも 0 以上で、積が有限になるように指定してください。`0_Hz` では常に波形の開始時の値を返します。
	/// 経過時間を省略すると Scene::Time() を使います。
	namespace Periodic
	{
		////////////////////////////////////////////////////////////////
		//
		//	Sine0_1
		//
		////////////////////////////////////////////////////////////////

		/// @brief サインカーブに従って、周期的に [0.0, 1.0] の値を返します。
		/// @param periodSec 周期（秒）
		/// @param t 経過時間（秒）
		/// @return [0.0, 1.0] の範囲の値
		[[nodiscard]]
		double Sine0_1(double periodSec, double t = Scene::Time()) noexcept;

		/// @brief サインカーブに従って、周期的に [0.0, 1.0] の値を返します。
		/// @param period 周期
		/// @param t 経過時間（秒）
		/// @return [0.0, 1.0] の範囲の値
		[[nodiscard]]
		double Sine0_1(const Duration& period, double t = Scene::Time()) noexcept;

		/// @brief 指定した周波数の正弦波の値を返します。
		/// @param frequency 周波数（Hz）
		/// @param t 経過時間（秒）
		/// @return [0.0, 1.0] の範囲の値
		/// @see @ref periodic_frequency "周波数と周期の指定"
		[[nodiscard]]
		double Sine0_1(Hertz frequency, double t = Scene::Time()) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Square0_1
		//
		////////////////////////////////////////////////////////////////

		/// @brief 矩形波に従って、周期的に [0.0, 1.0] の値を返します。
		/// @param periodSec 周期（秒）
		/// @param t 経過時間（秒）
		/// @return [0.0, 1.0] の範囲の値
		[[nodiscard]]
		double Square0_1(double periodSec, double t = Scene::Time()) noexcept;

		/// @brief 矩形波に従って、周期的に [0.0, 1.0] の値を返します。
		/// @param period 周期
		/// @param t 経過時間（秒）
		/// @return [0.0, 1.0] の範囲の値
		[[nodiscard]]
		double Square0_1(const Duration& period, double t = Scene::Time()) noexcept;

		/// @brief 指定した周波数の矩形波の値を返します。
		/// @param frequency 周波数（Hz）
		/// @param t 経過時間（秒）
		/// @return 0.0 または 1.0
		/// @see @ref periodic_frequency "周波数と周期の指定"
		[[nodiscard]]
		double Square0_1(Hertz frequency, double t = Scene::Time()) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Pulse0_1
		//
		////////////////////////////////////////////////////////////////

		/// @brief 矩形波に従って、周期的に [0.0, 1.0] の値を返します。
		/// @param periodSec 周期（秒）
		/// @param dutyCycle デューティー比、周期内で波形の大きさが 1.0 である時間の割合
		/// @param t 経過時間（秒）
		/// @return 0.0 または 1.0
		/// @remark デューティー比が 0.5 のとき `Square0_1()` と一致します。
		[[nodiscard]]
		double Pulse0_1(double periodSec, double dutyCycle, double t = Scene::Time()) noexcept;

		/// @brief 矩形波に従って、周期的に [0.0, 1.0] の値を返します。
		/// @param period 周期
		/// @param dutyCycle デューティー比、周期内で波形の大きさが 1.0 である時間の割合
		/// @param t 経過時間（秒）
		/// @return 0.0 または 1.0
		/// @remark デューティー比が 0.5 のとき `Square0_1()` と一致します。
		[[nodiscard]]
		double Pulse0_1(const Duration& period, double dutyCycle, double t = Scene::Time()) noexcept;

		/// @brief 指定した周波数のパルス波の値を返します。
		/// @param frequency 周波数（Hz）
		/// @param dutyCycle 1 周期のうち 1.0 を返す時間の割合 [0.0, 1.0]
		/// @param t 経過時間（秒）
		/// @return 0.0 または 1.0
		/// @see @ref periodic_frequency "周波数と周期の指定"
		[[nodiscard]]
		double Pulse0_1(Hertz frequency, double dutyCycle, double t = Scene::Time()) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Triangle0_1
		//
		////////////////////////////////////////////////////////////////

		/// @brief 三角波に従って、周期的に [0.0, 1.0] の値を返します。
		/// @param periodSec 周期（秒）
		/// @param t 経過時間（秒）
		/// @return [0.0, 1.0] の範囲の値
		[[nodiscard]]
		double Triangle0_1(double periodSec, double t = Scene::Time()) noexcept;

		/// @brief 三角波に従って、周期的に [0.0, 1.0] の値を返します。
		/// @param period 周期
		/// @param t 経過時間（秒）
		/// @return [0.0, 1.0] の範囲の値
		[[nodiscard]]
		double Triangle0_1(const Duration& period, double t = Scene::Time()) noexcept;

		/// @brief 指定した周波数の三角波の値を返します。
		/// @param frequency 周波数（Hz）
		/// @param t 経過時間（秒）
		/// @return [0.0, 1.0] の範囲の値
		/// @see @ref periodic_frequency "周波数と周期の指定"
		[[nodiscard]]
		double Triangle0_1(Hertz frequency, double t = Scene::Time()) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Sawtooth0_1
		//
		////////////////////////////////////////////////////////////////

		/// @brief のこぎり波に従って、周期的に [0.0, 1.0] の値を返します。
		/// @param periodSec 周期（秒）
		/// @param t 経過時間（秒）
		/// @return [0.0, 1.0] の範囲の値
		[[nodiscard]]
		double Sawtooth0_1(double periodSec, double t = Scene::Time()) noexcept;

		/// @brief のこぎり波に従って、周期的に [0.0, 1.0] の値を返します。
		/// @param period 周期
		/// @param t 経過時間（秒）
		/// @return [0.0, 1.0] の範囲の値
		[[nodiscard]]
		double Sawtooth0_1(const Duration& period, double t = Scene::Time()) noexcept;

		/// @brief 指定した周波数で繰り返すのこぎり波の値を返します。
		/// @param frequency 周波数（Hz）
		/// @param t 経過時間（秒）
		/// @return [0.0, 1.0] の範囲の値
		/// @see @ref periodic_frequency "周波数と周期の指定"
		[[nodiscard]]
		double Sawtooth0_1(Hertz frequency, double t = Scene::Time()) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Jump0_1
		//
		////////////////////////////////////////////////////////////////

		/// @brief ジャンプする運動に従って、周期的に [0.0, 1.0] の値を返します。
		/// @param periodSec 周期（秒）
		/// @param t 経過時間（秒）
		/// @return [0.0, 1.0] の範囲の値
		[[nodiscard]]
		double Jump0_1(double periodSec, double t = Scene::Time()) noexcept;

		/// @brief ジャンプする運動に従って、周期的に [0.0, 1.0] の値を返します。
		/// @param period 周期
		/// @param t 経過時間（秒）
		/// @return [0.0, 1.0] の範囲の値
		[[nodiscard]]
		double Jump0_1(const Duration& period, double t = Scene::Time()) noexcept;

		/// @brief 指定した周波数でジャンプする運動の値を返します。
		/// @param frequency 周波数（Hz）
		/// @param t 経過時間（秒）
		/// @return [0.0, 1.0] の範囲の値
		/// @see @ref periodic_frequency "周波数と周期の指定"
		[[nodiscard]]
		double Jump0_1(Hertz frequency, double t = Scene::Time()) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Sine1_1
		//
		////////////////////////////////////////////////////////////////

		/// @brief サインカーブに従って、周期的に [-1.0, 1.0] の値を返します。
		/// @param periodSec 周期（秒）
		/// @param t 経過時間（秒）
		/// @return [-1.0, 1.0] の範囲の値
		[[nodiscard]]
		double Sine1_1(double periodSec, double t = Scene::Time()) noexcept;

		/// @brief サインカーブに従って、周期的に [-1.0, 1.0] の値を返します。
		/// @param period 周期
		/// @param t 経過時間（秒）
		/// @return [-1.0, 1.0] の範囲の値
		[[nodiscard]]
		double Sine1_1(const Duration& period, double t = Scene::Time()) noexcept;

		/// @brief 指定した周波数の正弦波の値を返します。
		/// @param frequency 周波数（Hz）
		/// @param t 経過時間（秒）
		/// @return [-1.0, 1.0] の範囲の値
		/// @see @ref periodic_frequency "周波数と周期の指定"
		[[nodiscard]]
		double Sine1_1(Hertz frequency, double t = Scene::Time()) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Square1_1
		//
		////////////////////////////////////////////////////////////////

		/// @brief 矩形波に従って、周期的に [-1.0, 1.0] の値を返します。
		/// @param periodSec 周期（秒）
		/// @param t 経過時間（秒）
		/// @return [-1.0, 1.0] の範囲の値
		[[nodiscard]]
		double Square1_1(double periodSec, double t = Scene::Time()) noexcept;

		/// @brief 矩形波に従って、周期的に [-1.0, 1.0] の値を返します。
		/// @param period 周期
		/// @param t 経過時間（秒）
		/// @return [-1.0, 1.0] の範囲の値
		[[nodiscard]]
		double Square1_1(const Duration& period, double t = Scene::Time()) noexcept;

		/// @brief 指定した周波数の矩形波の値を返します。
		/// @param frequency 周波数（Hz）
		/// @param t 経過時間（秒）
		/// @return -1.0 または 1.0
		/// @see @ref periodic_frequency "周波数と周期の指定"
		[[nodiscard]]
		double Square1_1(Hertz frequency, double t = Scene::Time()) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Pulse1_1
		//
		////////////////////////////////////////////////////////////////

		/// @brief 矩形波に従って、周期的に [-1.0, 1.0] の値を返します。
		/// @param periodSec 周期（秒）
		/// @param dutyCycle デューティー比、周期内で波形の大きさが 1.0 である時間の割合
		/// @param t 経過時間（秒）
		/// @return -1.0 または 1.0
		/// @remark デューティー比が 0.5 のとき `Square1_1()` と一致します。
		[[nodiscard]]
		double Pulse1_1(double periodSec, double dutyCycle, double t = Scene::Time()) noexcept;

		/// @brief 矩形波に従って、周期的に [-1.0, 1.0] の値を返します。
		/// @param period 周期
		/// @param dutyCycle デューティー比、周期内で波形の大きさが 1.0 である時間の割合
		/// @param t 経過時間（秒）
		/// @return -1.0 または 1.0
		/// @remark デューティー比が 0.5 のとき `Square1_1()` と一致します。
		[[nodiscard]]
		double Pulse1_1(const Duration& period, double dutyCycle, double t = Scene::Time()) noexcept;

		/// @brief 指定した周波数のパルス波の値を返します。
		/// @param frequency 周波数（Hz）
		/// @param dutyCycle 1 周期のうち 1.0 を返す時間の割合 [0.0, 1.0]
		/// @param t 経過時間（秒）
		/// @return -1.0 または 1.0
		/// @see @ref periodic_frequency "周波数と周期の指定"
		[[nodiscard]]
		double Pulse1_1(Hertz frequency, double dutyCycle, double t = Scene::Time()) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Triangle1_1
		//
		////////////////////////////////////////////////////////////////

		/// @brief 三角波に従って、周期的に [-1.0, 1.0] の値を返します。
		/// @param periodSec 周期（秒）
		/// @param t 経過時間（秒）
		/// @return [-1.0, 1.0] の範囲の値
		[[nodiscard]]
		double Triangle1_1(double periodSec, double t = Scene::Time()) noexcept;

		/// @brief 三角波に従って、周期的に [-1.0, 1.0] の値を返します。
		/// @param period 周期
		/// @param t 経過時間（秒）
		/// @return [-1.0, 1.0] の範囲の値
		[[nodiscard]]
		double Triangle1_1(const Duration& period, double t = Scene::Time()) noexcept;

		/// @brief 指定した周波数の三角波の値を返します。
		/// @param frequency 周波数（Hz）
		/// @param t 経過時間（秒）
		/// @return [-1.0, 1.0] の範囲の値
		/// @see @ref periodic_frequency "周波数と周期の指定"
		[[nodiscard]]
		double Triangle1_1(Hertz frequency, double t = Scene::Time()) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Sawtooth1_1
		//
		////////////////////////////////////////////////////////////////

		/// @brief のこぎり波に従って、周期的に [-1.0, 1.0] の値を返します。
		/// @param periodSec 周期（秒）
		/// @param t 経過時間（秒）
		/// @return [-1.0, 1.0] の範囲の値
		[[nodiscard]]
		double Sawtooth1_1(double periodSec, double t = Scene::Time()) noexcept;

		/// @brief のこぎり波に従って、周期的に [-1.0, 1.0] の値を返します。
		/// @param period 周期
		/// @param t 経過時間（秒）
		/// @return [-1.0, 1.0] の範囲の値
		[[nodiscard]]
		double Sawtooth1_1(const Duration& period, double t = Scene::Time()) noexcept;

		/// @brief 指定した周波数で繰り返すのこぎり波の値を返します。
		/// @param frequency 周波数（Hz）
		/// @param t 経過時間（秒）
		/// @return [-1.0, 1.0] の範囲の値
		/// @see @ref periodic_frequency "周波数と周期の指定"
		[[nodiscard]]
		double Sawtooth1_1(Hertz frequency, double t = Scene::Time()) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Jump1_1
		//
		////////////////////////////////////////////////////////////////

		/// @brief ジャンプする運動に従って、周期的に [-1.0, 1.0] の値を返します。
		/// @param periodSec 周期（秒）
		/// @param t 経過時間（秒）
		/// @return [-1.0, 1.0] の範囲の値
		[[nodiscard]]
		double Jump1_1(double periodSec, double t = Scene::Time()) noexcept;

		/// @brief ジャンプする運動に従って、周期的に [-1.0, 1.0] の値を返します。
		/// @param period 周期
		/// @param t 経過時間（秒）
		/// @return [-1.0, 1.0] の範囲の値
		[[nodiscard]]
		double Jump1_1(const Duration& period, double t = Scene::Time()) noexcept;

		/// @brief 指定した周波数でジャンプする運動の値を返します。
		/// @param frequency 周波数（Hz）
		/// @param t 経過時間（秒）
		/// @return [-1.0, 1.0] の範囲の値
		/// @see @ref periodic_frequency "周波数と周期の指定"
		[[nodiscard]]
		double Jump1_1(Hertz frequency, double t = Scene::Time()) noexcept;
	}
}

# include "detail/Periodic.ipp"

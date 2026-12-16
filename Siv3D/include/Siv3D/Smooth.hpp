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
# include "PointsAndVectors.hpp"
# include "Interpolation.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	Smooth
	//
	////////////////////////////////////////////////////////////////

	/// @brief 現在値と速度を保持しながら、変化する目標に追従します。
	/// @tparam Type `Math::SmoothDamp` で補間する型
	/// @remark `setTarget()` で目標を変更し、`update()` を呼ぶたびに現在値と速度が更新されます。
	/// 現在値や目標値の参照だけでは追従は進みません。
	/// @par カーソルを追う円と目標位置を描く例
	/// @code
	/// # include <Siv3D.hpp>
	///
	/// void Main()
	/// {
	/// 	SmoothVec2 cursor{ 400, 300 };
	///
	/// 	while (System::Update())
	/// 	{
	/// 		const Vec2 goal = Cursor::PosF().clamped(Scene::Rect().stretched(-40));
	/// 		cursor.setTarget(goal).update(200ms);
	/// 		Line{ *cursor, cursor.target() }.draw(2, ColorF{ 0.5 });
	/// 		Circle{ cursor.target(), 28 }.drawFrame(2);
	/// 		Circle{ *cursor, 20 }.draw(Palette::Skyblue);
	/// 	}
	/// }
	/// @endcode
	template <class Type>
	struct Smooth
	{
	public:

		/// @brief 現在値、目標値、速度の型
		using value_type = Type;

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在値と目標値を `Type{}` で初期化し、速度を 0 にします。
		[[nodiscard]]
		Smooth() = default;

		/// @brief 指定した値から静止した状態で始めます。
		/// @param value 現在値と目標値の初期値
		[[nodiscard]]
		constexpr Smooth(const value_type& value) noexcept;

		/// @brief 引数から現在値を作り、目標値を同じ値、速度を 0 にします。
		/// @param args `Type` のコンストラクタに渡す引数。例えば `SmoothVec2{ 400, 300 }` の初期位置は (400, 300) です。
		template <class... Args>
			requires std::is_constructible_v<Type, Args...>
		[[nodiscard]]
		constexpr Smooth(Args&&... args) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setState
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在値と目標値、および速度を設定します。
		/// @param value 新しい現在値と目標値
		/// @param velocity 新しい速度。省略時は 0
		/// @return *this
		constexpr Smooth& setState(const value_type& value, const value_type& velocity = MakeZeroVelocity()) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setTarget
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在値と速度を保ったまま目標を変更します。
		/// @param target 新しい目標値
		/// @remark 反転直後には元の方向に進むことがあります。初速を 0 にするには、目標の変更時だけ `clearTarget().setTarget(target)` を使います。
		/// @return *this
		constexpr Smooth& setTarget(const value_type& target) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	clearTarget
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在値を目標にし、速度を 0 にします。
		/// @return *this
		constexpr Smooth& clearTarget() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	jumpTo
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在値と目標を指定した値に変更し、速度を 0 にします。
		/// @param target 新しい目標値
		/// @return *this
		constexpr Smooth& jumpTo(const value_type& target) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	jumpToTarget
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在値を目標に合わせ、速度を 0 にします。
		/// @return *this
		constexpr Smooth& jumpToTarget() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	update
		//
		////////////////////////////////////////////////////////////////

		/// @brief 目標値に向かって現在値と速度を更新します。
		/// @param smoothTime 平滑化時間。短いほど速く追従します。指定時間での到着は保証されません。
		/// @param maxSpeed 速度の上限。保持中の速度によって一時的に超える場合があります。
		/// @param deltaTime 前回からの経過時間（秒）。0 以下なら現在値と速度を保ちます。
		/// @return 更新後の現在値への参照
		/// @remark 第 2 引数に数値を渡すと速度の上限になります。経過秒数 `dt` を指定する場合は `update(200ms, unspecified, dt)` とします。
		/// @see Math::SmoothDamp(float, float, float&, float, const Optional<float>&, float)
		const value_type& update(const Duration& smoothTime, const Optional<double>& maxSpeed = unspecified, double deltaTime = Scene::DeltaTime()) noexcept;

		/// @brief 平滑化時間と経過時間を秒で指定して更新します。
		/// @param smoothTime 平滑化時間（秒）
		/// @param maxSpeed 速度の上限
		/// @param deltaTime 前回からの経過時間（秒）
		/// @return 更新後の現在値への参照
		/// @see update(const Duration&, const Optional<double>&, double)
		const value_type& update(double smoothTime, const Optional<double>& maxSpeed = unspecified, double deltaTime = Scene::DeltaTime()) noexcept;

		/// @brief 平滑化時間と経過時間を単位付きで指定し、速度を制限せずに更新します。
		/// @param smoothTime 平滑化時間
		/// @param deltaTime 前回からの経過時間
		/// @return 更新後の現在値への参照
		/// @remark 例えば 120 Hz の固定更新では `update(200ms, (120_Hz).period())` とします。
		/// @see update(const Duration&, const Optional<double>&, double)
		template <class Rep, class Period>
		const value_type& update(const Duration& smoothTime, std::chrono::duration<Rep, Period> deltaTime) noexcept;

		/// @brief 速度の上限と単位付きの経過時間を指定して更新します。
		/// @param smoothTime 平滑化時間
		/// @param maxSpeed 速度の上限
		/// @param deltaTime 前回からの経過時間
		/// @return 更新後の現在値への参照
		/// @see update(const Duration&, const Optional<double>&, double)
		template <class Rep, class Period>
		const value_type& update(const Duration& smoothTime, const Optional<double>& maxSpeed, std::chrono::duration<Rep, Period> deltaTime) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator *
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在値を参照します。`value()` と同じです。
		/// @return 現在値への読み取り専用の参照
		[[nodiscard]]
		constexpr const value_type& operator *() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	value
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在値を返します。
		/// @return 現在値への読み取り専用の参照
		/// @remark 更新前の値を残すには `const auto before = smooth.value();` のようにコピーします。
		[[nodiscard]]
		constexpr const value_type& value() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	target
		//
		////////////////////////////////////////////////////////////////

		/// @brief 追従先の値を返します。
		/// @return 目標値への読み取り専用の参照
		[[nodiscard]]
		constexpr const value_type& target() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	velocity
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在の速度を返します。
		/// @return 速度への読み取り専用の参照
		[[nodiscard]]
		constexpr const value_type& velocity() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator ->
		//
		////////////////////////////////////////////////////////////////

		/// @brief `cursor->x` のように現在値のメンバにアクセスします。
		/// @return 現在値への読み取り専用のポインタ
		[[nodiscard]]
		constexpr const value_type* operator ->() const noexcept;

	private:

		[[nodiscard]]
		static constexpr value_type MakeZeroVelocity() noexcept;

		value_type m_value{};

		value_type m_target{};

		value_type m_velocity = MakeZeroVelocity();
	};

	/// @brief `float` の値を目標に追従させる `Smooth`
	using SmoothFloat	= Smooth<float>;
	/// @brief `double` の値を目標に追従させる `Smooth`
	using SmoothDouble	= Smooth<double>;
	/// @brief `Float2` の値を目標に追従させる `Smooth`
	using SmoothFloat2	= Smooth<Float2>;
	/// @brief `Float3` の値を目標に追従させる `Smooth`
	using SmoothFloat3	= Smooth<Float3>;
	/// @brief `Float4` の値を目標に追従させる `Smooth`
	using SmoothFloat4	= Smooth<Float4>;
	/// @brief `Vec2` の値を目標に追従させる `Smooth`
	using SmoothVec2	= Smooth<Vec2>;
	/// @brief `Vec3` の値を目標に追従させる `Smooth`
	using SmoothVec3	= Smooth<Vec3>;
	/// @brief `Vec4` の値を目標に追従させる `Smooth`
	using SmoothVec4	= Smooth<Vec4>;
	/// @brief `ColorF` の値を目標に追従させる `Smooth`
	using SmoothColorF	= Smooth<ColorF>;
	/// @brief `HSV` の値を目標に追従させる `Smooth`
	using SmoothHSV		= Smooth<HSV>;
}

# include "detail/Smooth.ipp"

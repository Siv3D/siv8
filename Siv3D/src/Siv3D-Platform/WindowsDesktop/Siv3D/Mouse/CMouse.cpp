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

# include "CMouse.hpp"
# include <Siv3D/Window/IWindow.hpp>
# include <Siv3D/Keyboard/IKeyboard.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/EngineLog.hpp>

namespace s3d
{
	namespace
	{
		static constexpr std::array<uint8, 6> ButtonVKs{ 1, 2, 4, 5, 6 };
	}

	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	CMouse::~CMouse()
	{
		LOG_SCOPED_DEBUG("CMouse::~CMouse()");
	}

	////////////////////////////////////////////////////////////////
	//
	//	init
	//
	////////////////////////////////////////////////////////////////

	void CMouse::init()
	{
		LOG_SCOPED_DEBUG("CMouse::init()");

		m_hWnd = static_cast<HWND>(SIV3D_ENGINE(Window)->getHandle());

		if (::GetSystemMetrics(SM_DIGITIZER) & NID_MULTI_INPUT)
		{
			m_touchAvailable = true;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	update
	//
	////////////////////////////////////////////////////////////////

	void CMouse::update(const AutomationInput* playback)
	{
		if (playback)
		{
			m_wheel.wheel = UpdateFromAutomation(*playback, m_mouseButton.states, m_mouseButton.allInputs);
			std::lock_guard lock{ m_wheel.mutex };
			m_wheel.wheelInternal = Vec2::Zero();
			return;
		}

		// マウスボタンの状態を更新
		{
			const auto keyboard = SIV3D_ENGINE(Keyboard);

			for (size_t i = 0; i < ButtonVKs.size(); ++i)
			{
				bool pressed = keyboard->getInputState(ButtonVKs[i]).pressed();

				if (i == 0)
				{
					std::lock_guard lock{ m_touch.mutex };
					pressed |= m_touch.primaryTouchScreenPos.has_value();
				}

				m_mouseButton.states[i].update(pressed);
			}
		}

		{
			m_mouseButton.allInputs.clear();

			for (uint32 i = 0; i < Mouse::NumButtons; ++i)
			{
				const auto& state = m_mouseButton.states[i];

				if (state.pressed() || state.up())
				{
					m_mouseButton.allInputs.emplace_back(InputDeviceType::Mouse, static_cast<uint8>(i));
				}
			}
		}

		// マウスホイールの状態を更新
		{
			std::lock_guard lock{ m_wheel.mutex };
			m_wheel.wheel = std::exchange(m_wheel.wheelInternal, Vec2{ 0, 0 });
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	onDialogClosed
	//
	////////////////////////////////////////////////////////////////

	void CMouse::onDialogClosed()
	{
		for (auto& state : m_mouseButton.states)
		{
			state.reset();
		}

		// A disabled owner may never receive the end of a touch or drag.
		const std::scoped_lock lock{ m_touch.mutex, m_wheel.mutex };
		m_touch.currentPrimaryTouchID.reset();
		m_touch.primaryTouchScreenPos.reset();
		m_wheel.wheelInternal = Vec2{ 0, 0 };
		m_wheel.wheel = Vec2{ 0, 0 };
	}

	////////////////////////////////////////////////////////////////
	//
	//	getInputState
	//
	////////////////////////////////////////////////////////////////

	InputState& CMouse::getInputState(const uint32 index) noexcept
	{
		SIV3D_ASSERT(index < Mouse::NumButtons);
		return m_mouseButton.states[index];
	}

	////////////////////////////////////////////////////////////////
	//
	//	getAllInput
	//
	////////////////////////////////////////////////////////////////

	const Array<Input>& CMouse::getAllInput() const noexcept
	{
		return m_mouseButton.allInputs;
	}

	////////////////////////////////////////////////////////////////
	//
	//	wheel
	//
	////////////////////////////////////////////////////////////////

	Vec2 CMouse::wheel() const noexcept
	{
		return m_wheel.wheel;
	}

	////////////////////////////////////////////////////////////////
	//
	//	onMouseButtonUpdated
	//
	////////////////////////////////////////////////////////////////

	void CMouse::onMouseButtonUpdated(int32, bool)
	{
		// do nothing
	}

	////////////////////////////////////////////////////////////////
	//
	//	onScroll
	//
	////////////////////////////////////////////////////////////////

	void CMouse::onScroll(const double x, const double y)
	{
		std::lock_guard lock{ m_wheel.mutex };
		m_wheel.wheelInternal.moveBy(x, y);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getPrimaryTouchPos
	//
	////////////////////////////////////////////////////////////////

	Optional<Point> CMouse::getPrimaryTouchPos()
	{
		std::lock_guard lock{ m_touch.mutex };
		return m_touch.primaryTouchScreenPos;
	}

	////////////////////////////////////////////////////////////////
	//
	//	onTouchInput
	//
	////////////////////////////////////////////////////////////////

	void CMouse::onTouchInput(const Array<TOUCHINPUT>& touchInputs)
	{
		std::lock_guard lock{ m_touch.mutex };

		// WM_TOUCH can contain only other contacts. The system mouse follows the
		// original primary until release, even when other fingers remain down.
		for (const auto& touchInput : touchInputs)
		{
			if ((touchInput.dwFlags & TOUCHEVENTF_DOWN) && (touchInput.dwFlags & TOUCHEVENTF_PRIMARY))
			{
				m_touch.currentPrimaryTouchID = touchInput.dwID;
			}

			if (touchInput.dwID != m_touch.currentPrimaryTouchID)
			{
				continue;
			}

			if (touchInput.dwFlags & TOUCHEVENTF_UP)
			{
				m_touch.currentPrimaryTouchID.reset();
				m_touch.primaryTouchScreenPos.reset();
			}
			else
			{
				m_touch.primaryTouchScreenPos.emplace((touchInput.x / 100), (touchInput.y / 100));
			}
		}
	}
}

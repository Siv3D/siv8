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

# include <Siv3D/Mouse.hpp>
# include <Siv3D/InputState.hpp>
# include <Siv3D/UserAction.hpp>
# include <Siv3D/AppAutomation/IAppAutomation.hpp>
# include <Siv3D/Mouse/IMouse.hpp>
# include <Siv3D/UserAction/IUserAction.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>

namespace s3d
{
	Vec2 ISiv3DMouse::UpdateFromAutomation(const AutomationInput& input, const std::span<InputState> states, Array<Input>& allInputs)
	{
		allInputs.clear();
		bool anyDown = false;
		for (size_t i = 0; i < states.size(); ++i)
		{
			auto& state = states[i];
			state.update((i < input.buttons.size()) && input.buttons[i]);
			if (state.pressed() || state.up())
			{
				if (i < input.buttons.size())
				{
					state.pressedDuration = Duration{ static_cast<double>(input.frame - input.buttonDownFrame[i]) / input.fixedFPS };
				}
				allInputs.emplace_back(InputDeviceType::Mouse, static_cast<uint8>(i));
				anyDown |= state.down();
			}
		}

		if (anyDown)
		{
			SIV3D_ENGINE(UserAction)->reportUserActions(UserAction::MouseButtonDown);
		}
		return Vec2{ 0, input.wheel };
	}

	namespace Mouse
	{
		////////////////////////////////////////////////////////////////
		//
		//	GetAllInputs
		//
		////////////////////////////////////////////////////////////////

		const Array<Input>& GetAllInputs() noexcept
		{
			return SIV3D_ENGINE(Mouse)->getAllInput();
		}

		////////////////////////////////////////////////////////////////
		//
		//	ClearLRInput
		//
		////////////////////////////////////////////////////////////////

		void ClearLRInput()
		{
			MouseL.clearInput();
			MouseR.clearInput();
		}

		////////////////////////////////////////////////////////////////
		//
		//	Wheel
		//
		////////////////////////////////////////////////////////////////

		double Wheel() noexcept
		{
			return SIV3D_ENGINE(Mouse)->wheel().y;
		}

		////////////////////////////////////////////////////////////////
		//
		//	WheelH
		//
		////////////////////////////////////////////////////////////////

		double WheelH() noexcept
		{
			return SIV3D_ENGINE(Mouse)->wheel().x;
		}
	}
}

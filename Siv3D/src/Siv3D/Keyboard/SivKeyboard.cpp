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

# include <Siv3D/Keyboard.hpp>
# include <Siv3D/InputState.hpp>
# include <Siv3D/UserAction.hpp>
# include <Siv3D/AppAutomation/IAppAutomation.hpp>
# include <Siv3D/Keyboard/IKeyboard.hpp>
# include <Siv3D/UserAction/IUserAction.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>

namespace s3d
{
	void ISiv3DKeyboard::UpdateFromAutomation(const AutomationInput& input, const std::span<InputState> states, Array<Input>& allInputs)
	{
		allInputs.clear();
		bool anyDown = false;
		for (size_t i = 0; i < states.size(); ++i)
		{
			auto& state = states[i];
			state.update(input.keys[i]);
			if (state.pressed() || state.up())
			{
				state.pressedDuration = Duration{ static_cast<double>(input.frame - input.keyDownFrame[i]) / input.fixedFPS };
				allInputs.emplace_back(InputDeviceType::Keyboard, static_cast<uint8>(i));
				anyDown |= state.down();
			}
		}

		if (states[KeyEscape.code()].down())
		{
			SIV3D_ENGINE(UserAction)->reportUserActions(UserAction::AnyKeyDown | UserAction::EscapeKeyDown);
		}
		else if (anyDown)
		{
			SIV3D_ENGINE(UserAction)->reportUserActions(UserAction::AnyKeyDown);
		}
	}

	namespace Keyboard
	{
		////////////////////////////////////////////////////////////////
		//
		//	GetAllInputs
		//
		////////////////////////////////////////////////////////////////

		const Array<Input>& GetAllInputs() noexcept
		{
			return SIV3D_ENGINE(Keyboard)->getAllInput();
		}

		//Array<KeyEvent> GetEvents()
		//{
		//	return SIV3D_ENGINE(Keyboard)->getEvents();
		//}
	}
}

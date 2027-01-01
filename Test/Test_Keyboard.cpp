//-----------------------------------------------
//
//	This file is part of the Siv3D Engine.
//
//	Copyright (c) 2008-2026 Ryo Suzuki
//
//	Copyright (c) 2016-2026 OpenSiv3D Project
//
//	Licensed under the MIT License.
//
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include "../Siv3D/src/Siv3D/Engine/Siv3DEngine.hpp"
# include "../Siv3D/src/Siv3D/Keyboard/IKeyboard.hpp"
# include "../Siv3D/src/Siv3D/Scene/IScene.hpp"
# include "../Siv3D/src/Siv3D/Scene/SceneTime.hpp"

namespace s3d
{
	TEST_CASE("Keyboard.CombinationReleaseAndRepress")
	{
		auto& shift = SIV3D_ENGINE(Keyboard)->getInputState(KeyShift.code());
		auto& a = SIV3D_ENGINE(Keyboard)->getInputState(KeyA.code());
		const ScopeExit restore{ [&, savedShift = shift, savedA = a]
		{
			shift = savedShift;
			a = savedA;
		} };

		// Set the held times explicitly so the ordering is independent of the clock resolution.
		shift.reset();
		a.reset();
		shift.stopwatch.setSpeed(0.0);
		a.stopwatch.setSpeed(0.0);
		const auto shortcut = (KeyShift + KeyA);

		// A precedes Shift. Releasing A must not complete a Shift+A shortcut.
		a.update(true);
		a.stopwatch.set(Duration{ 2 });
		shift.update(true);
		a.update(true);
		CHECK_FALSE(shortcut.down());
		CHECK_FALSE(shortcut.pressed());
		shift.stopwatch.set(Duration{ 1 });
		shift.update(true);
		a.update(false);
		CHECK(KeyA.up());
		CHECK(KeyA.pressedDuration() == Duration{ 2 });
		CHECK_FALSE(shortcut.up());

		// Repress A on the very next frame, this time with Shift held.
		shift.update(true);
		a.update(true);
		CHECK(KeyA.pressedDuration() == Duration{ 0 });
		CHECK(shortcut.down());
		CHECK(shortcut.pressed());
		CHECK(shortcut.pressedDuration() == Duration{ 0 });
		shift.update(true);
		a.update(false);
		CHECK(shortcut.up());
		CHECK_FALSE(shortcut.pressed());

		// Equal held times count as simultaneous. Shift must still be held on release.
		shift.reset();
		shift.update(true);
		a.update(true);
		CHECK(shortcut.down());
		CHECK(shortcut.pressed());
		shift.stopwatch.set(Duration{ 1 });
		a.stopwatch.set(Duration{ 1 });
		shift.update(true);
		a.update(false);
		CHECK(shortcut.up());
		a.update(true);
		shift.update(false);
		a.update(false);
		CHECK_FALSE(shortcut.up());
	}

	TEST_CASE("Keyboard.PressedDurationWhileScenePaused")
	{
		static_assert(std::same_as<decltype(InputState::stopwatch), RealtimeStopwatch>);

		auto& scene = SIV3D_ENGINE(Scene)->getSceneTime();
		auto& shift = SIV3D_ENGINE(Keyboard)->getInputState(KeyShift.code());
		auto& a = SIV3D_ENGINE(Keyboard)->getInputState(KeyA.code());
		const ScopeExit restore{ [&, savedScene = scene, savedShift = shift, savedA = a]
		{
			scene = savedScene;
			shift = savedShift;
			a = savedA;
		} };

		// Apply the pause without polling the OS. Keep both frame clocks fixed
		// while simulating two successive key presses.
		Scene::SetPaused(true);
		scene.update(Time::GetNanosec());
		REQUIRE(Scene::IsPaused());
		shift.reset();
		a.reset();
		shift.update(true);
		System::Sleep(1);
		a.update(true);
		System::Sleep(1);
		a.update(true);
		shift.update(true);

		const Duration held = KeyShift.pressedDuration();
		CHECK(KeyA.pressedDuration() > Duration{ 0 });
		CHECK(held > KeyA.pressedDuration());
		CHECK((KeyShift + KeyA).pressed());
		CHECK_FALSE((KeyA + KeyShift).pressed());
		CHECK((KeyShift + KeyA).pressedDuration() == KeyA.pressedDuration());
		CHECK((KeyA + KeyShift).pressedDuration() == Duration{ 0 });
		CHECK((KeyShift | KeyA).pressedDuration() == held);

		shift.update(false);
		CHECK(KeyShift.up());
		CHECK_FALSE((KeyShift + KeyA).up());
		CHECK_FALSE((KeyA + KeyShift).up());
		CHECK(KeyShift.pressedDuration() >= held);
		CHECK((KeyShift + KeyA).pressedDuration() == Duration{ 0 });
		shift.update(false);
		CHECK(KeyShift.pressedDuration() == Duration{ 0 });
	}
}

# if SIV3D_PLATFORM(WINDOWS)

# include <Siv3D/Keyboard/CKeyboard.hpp>

namespace s3d
{
	TEST_CASE("Keyboard.Windows.dialog_held_keys_wait_for_release")
	{
		detail::DialogKeyFilter filter;
		detail::DialogKeyFilter::State keys{};
		keys[VK_ESCAPE] = keys[VK_RETURN] = keys[VK_LBUTTON] = 0x80;
		keys[VK_CAPITAL] = 1; // Toggled, not held.
		filter.capture(keys);

		const auto released = [](uint8) { return false; };
		keys[VK_CAPITAL] = 0x81;
		filter.filter(keys, released);
		CHECK(keys[VK_ESCAPE] == 0);
		CHECK(keys[VK_RETURN] == 0);
		CHECK(keys[VK_LBUTTON] == 0);
		CHECK(keys[VK_CAPITAL] == 0x81);

		// The first frame can reset the input queue while Enter remains held.
		keys.fill(0);
		filter.filter(keys, [](const uint8 vk) { return (vk == VK_RETURN); });
		keys[VK_ESCAPE] = keys[VK_RETURN] = keys[VK_LBUTTON] = 0x80;
		filter.filter(keys, released);
		CHECK(keys[VK_ESCAPE] == 0x80);
		CHECK(keys[VK_RETURN] == 0);
		CHECK(keys[VK_LBUTTON] == 0x80);

		filter.filter(keys, released);
		keys[VK_RETURN] = 0x80;
		filter.filter(keys, released);
		CHECK(keys[VK_RETURN] == 0x80);
	}
}

# endif

# if SIV3D_PLATFORM(MACOS)

# include <Siv3D-Platform/macOS_Linux/Siv3D/Keyboard/CKeyboard.hpp>
# include <Siv3D/Window/IWindow.hpp>
# include <Siv3D/GLFW/GLFW.hpp>

extern "C" const char* glfwGetKeysSiv3D(GLFWwindow* window);

namespace s3d
{
	namespace
	{
		// Inject cached GLFW states to test frame polling without changing the OS
		// input source or generating text. Native scancodes are tested in Test_GLFW.
		class KeyboardFixture
		{
		public:

			KeyboardFixture()
			{
				keyboard->init();
				std::copy_n(keys, originalKeys.size(), originalKeys.begin());
				std::fill_n(keys, originalKeys.size(), GLFW_RELEASE);
				for (uint32 i = 0; i < Keyboard::NumKeys; ++i)
				{
					originalStates[i] = engineKeyboard->getInputState(i);
					// The isolated keyboard must not report user actions through the
					// engine keyboard's Input::down() while exercising its own states.
					engineKeyboard->getInputState(i).reset();
				}
			}

			~KeyboardFixture()
			{
				std::copy(originalKeys.begin(), originalKeys.end(), keys);
				for (uint32 i = 0; i < Keyboard::NumKeys; ++i)
				{
					engineKeyboard->getInputState(i) = originalStates[i];
				}
			}

			void check(const Input input, const bool down, const bool pressed, const bool up)
			{
				const auto& state = keyboard->getInputState(input.code());
				CHECK(state.down() == down);
				CHECK(state.pressed() == pressed);
				CHECK(state.up() == up);
				CHECK(keyboard->getAllInput().contains(input) == (pressed || up));
			}

			std::unique_ptr<ISiv3DKeyboard> keyboard{ ISiv3DKeyboard::Create() };
			char* keys = const_cast<char*>(glfwGetKeysSiv3D(
				static_cast<GLFWwindow*>(SIV3D_ENGINE(Window)->getHandle())));

		private:

			ISiv3DKeyboard* engineKeyboard = SIV3D_ENGINE(Keyboard);
			std::array<char, (GLFW_KEY_LAST + 1)> originalKeys{};
			std::array<InputState, Keyboard::NumKeys> originalStates;
		};
	}

	TEST_CASE("Keyboard.macOS.dialog_discards_the_opening_press")
	{
		KeyboardFixture fixture;
		fixture.keys[GLFW_KEY_ENTER] = GLFW_PRESS;
		fixture.keyboard->update();
		fixture.check(KeyEnter, true, true, false);

		// Focus left the game. Keep the current input list valid for a
		// caller that displayed a dialog while iterating the list.
		fixture.keys[GLFW_KEY_ENTER] = GLFW_RELEASE;
		static_cast<CKeyboard&>(*fixture.keyboard).onDialogClosed();
		CHECK_FALSE(fixture.keyboard->getInputState(KeyEnter.code()).pressed());
		CHECK(fixture.keyboard->getAllInput() == Array<Input>{ KeyEnter });
		fixture.keyboard->update();
		fixture.check(KeyEnter, false, false, false);

		fixture.keys[GLFW_KEY_ENTER] = GLFW_PRESS;
		fixture.keyboard->update();
		fixture.check(KeyEnter, true, true, false);
	}

	TEST_CASE("Keyboard.BackslashAndYenStateTransitions")
	{
		KeyboardFixture fixture;
		CHECK(KeyYen_JIS == KeyBackslash_US);
		for (const int32 key : { GLFW_KEY_BACKSLASH, SIV3D_KEY_JIS_YEN })
		{
			CAPTURE(key);
			fixture.keys[key] = GLFW_PRESS;
			fixture.keyboard->update();
			fixture.check(KeyYen_JIS, true, true, false);
			CHECK(fixture.keyboard->getAllInput() == Array<Input>{ KeyYen_JIS });

			fixture.keyboard->update();
			fixture.check(KeyYen_JIS, false, true, false);
			const Duration heldDuration = fixture.keyboard->getInputState(KeyYen_JIS.code()).pressedDuration;

			fixture.keys[key] = GLFW_RELEASE;
			fixture.keyboard->update();
			fixture.check(KeyYen_JIS, false, false, true);
			CHECK(fixture.keyboard->getInputState(KeyYen_JIS.code()).pressedDuration >= heldDuration);

			fixture.keyboard->update();
			fixture.check(KeyYen_JIS, false, false, false);
			CHECK(fixture.keyboard->getAllInput().isEmpty());
		}
	}

	TEST_CASE("Keyboard.BackslashAndYenOverlappingPresses")
	{
		KeyboardFixture fixture;
		fixture.keys[GLFW_KEY_BACKSLASH] = GLFW_PRESS;
		fixture.keyboard->update();
		fixture.check(KeyYen_JIS, true, true, false);
		fixture.keys[SIV3D_KEY_JIS_YEN] = GLFW_PRESS;
		fixture.keyboard->update();
		fixture.check(KeyYen_JIS, false, true, false);
		fixture.keys[GLFW_KEY_BACKSLASH] = GLFW_RELEASE;
		fixture.keyboard->update();
		fixture.check(KeyYen_JIS, false, true, false);
		fixture.keys[SIV3D_KEY_JIS_YEN] = GLFW_RELEASE;
		fixture.keyboard->update();
		fixture.check(KeyYen_JIS, false, false, true);
	}

	TEST_CASE("Keyboard.MacF13AndClearAliases")
	{
		KeyboardFixture fixture;
		const std::pair<Input, int32> bindings[] = {
			{ KeyF13, GLFW_KEY_PRINT_SCREEN },
			{ KeyClear, GLFW_KEY_NUM_LOCK },
		};
		for (const auto& [input, key] : bindings)
		{
			CAPTURE(input.code());
			fixture.check(input, false, false, false);
			fixture.keys[key] = GLFW_PRESS;
			fixture.keyboard->update();
			fixture.check(input, true, true, false);
			if (input == KeyF13)
			{
				fixture.check(KeyPrintScreen, true, true, false);
			}
			if (input == KeyClear)
			{
				fixture.check(KeyNumLock, true, true, false);
			}
			fixture.keyboard->update();
			fixture.check(input, false, true, false);
			fixture.keys[key] = GLFW_RELEASE;
			fixture.keyboard->update();
			fixture.check(input, false, false, true);
			if (input == KeyF13)
			{
				fixture.check(KeyPrintScreen, false, false, true);
			}
			if (input == KeyClear)
			{
				fixture.check(KeyNumLock, false, false, true);
			}
			fixture.keyboard->update();
			fixture.check(input, false, false, false);
			CHECK(fixture.keyboard->getAllInput().isEmpty());
		}
	}

	TEST_CASE("Keyboard.KeyNamesDoNotGenerateGLFWErrors")
	{
		glfwGetError(nullptr);
		const std::unique_ptr<ISiv3DKeyboard> keyboard{ ISiv3DKeyboard::Create() };
		keyboard->init();
		CHECK(glfwGetError(nullptr) == GLFW_NO_ERROR);
		CHECK(keyboard->getName(KeyShift.code()) == U"Shift");
		CHECK(keyboard->getName(KeyCommand.code()) == U"Command");
		CHECK(keyboard->getName(KeyClear.code()) == U"Clear");
		CHECK(keyboard->getName(KeyF13.code()) == U"F13");
		for (const Input input : { KeyYen_JIS, KeyUnderscore_JIS })
		{
			CAPTURE(input.code());
			CHECK_FALSE(keyboard->getName(input.code()).isEmpty());
			CHECK_FALSE(keyboard->getName(input.code()).starts_with(U"0x"));
		}
	}

}

# endif

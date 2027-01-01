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
# include <array>
# include <Siv3D/InputState.hpp>
# include <Siv3D/Keyboard.hpp>
# include <Siv3D/Keyboard/IKeyboard.hpp>
# include <Siv3D/Windows/Windows.hpp>

namespace s3d
{
	namespace detail
	{
		// Mouse buttons are also virtual keys. Only revisit the keys held
		// when the native dialog closed, leaving new input responsive.
		class DialogKeyFilter
		{
		public:

			using State = std::array<uint8, Keyboard::NumKeys>;

			void capture(const State& keys) noexcept
			{
				m_count = 0;
				for (size_t vk = 0; vk < keys.size(); ++vk)
				{
					if (keys[vk] & 0x80)
					{
						m_held[m_count++] = static_cast<uint8>(vk);
					}
				}
			}

			void filter(State& keys, auto isPhysicallyDown) noexcept
			{
				for (size_t i = 0; i < m_count;)
				{
					const uint8 vk = m_held[i];
					if ((keys[vk] & 0x80) || isPhysicallyDown(vk))
					{
						keys[vk] = 0;
						++i;
					}
					else
					{
						m_held[i] = m_held[--m_count];
					}
				}
			}

		private:

			State m_held{};

			size_t m_count = 0;
		};
	}

	class CKeyboard final : public ISiv3DKeyboard
	{
	public:

		CKeyboard() = default;

		~CKeyboard() override;

		void init() override;

		void update(const AutomationInput* playback = nullptr) override;

		// HWND thread, while the engine thread waits for the dialog.
		void onDialogClosed() noexcept;

		InputState& getInputState(uint32 index) noexcept override;

		const String& getName(uint32 index) const noexcept override;

		const Array<Input>& getAllInput() const noexcept override;

	private:

		HWND m_hWnd = nullptr;

		bool m_inputAttached = false;

		detail::DialogKeyFilter m_dialogKeys;

		std::array<String, Keyboard::NumKeys> m_names;

		std::array<InputState, Keyboard::NumKeys> m_states;

		Array<Input> m_allInputs;
	};
}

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
# include <span>
# include <Siv3D/Common.hpp>
# include <Siv3D/Optional.hpp>
# include <Siv3D/PointsAndVectors.hpp>
# include <Siv3D/Array.hpp>
# include <Siv3D/Input.hpp>

namespace s3d
{
	struct AutomationInput;
	struct InputState;

	class SIV3D_NOVTABLE ISiv3DMouse
	{
	public:

		[[nodiscard]]
		static ISiv3DMouse* Create();

		virtual ~ISiv3DMouse() = default;

		virtual void init() = 0;

		virtual void update(const AutomationInput* playback = nullptr) = 0;

		virtual InputState& getInputState(uint32 index) noexcept = 0;

		virtual const Array<Input>& getAllInput() const noexcept = 0;

		virtual Vec2 wheel() const noexcept = 0;

		virtual void onMouseButtonUpdated(int32 index, bool pressed) = 0;

		virtual void onScroll(double x, double y) = 0;

		virtual Optional<Point> getPrimaryTouchPos() = 0;

	protected:

		static Vec2 UpdateFromAutomation(const AutomationInput& input, std::span<InputState> states, Array<Input>& allInputs);
	};
}

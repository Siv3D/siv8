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

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	add
	//
	////////////////////////////////////////////////////////////////

	template <class IEffectType, class... Args>
		requires std::derived_from<IEffectType, IEffect>
	const EffectGroup& EffectGroup::add(Args&&... args) const
	{
		return add(std::make_unique<IEffectType>(std::forward<Args>(args)...));
	}

	template <class Fty>
		requires std::invocable<std::decay_t<Fty>&, double>
			&& std::same_as<std::invoke_result_t<std::decay_t<Fty>&, double>, bool>
			&& std::constructible_from<std::decay_t<Fty>, Fty>
	const EffectGroup& EffectGroup::add(Fty&& f) const
	{
		using Fn = std::decay_t<Fty>;

		class AnonymousEffect final : public IEffect
		{
		public:

			explicit AnonymousEffect(Fty&& function)
				: m_function(std::forward<Fty>(function)) {}

			bool update(double timeSec) override
			{
				return std::invoke(m_function, std::move(timeSec));
			}

		private:

			[[no_unique_address]] Fn m_function;
		};

		return add(std::make_unique<AnonymousEffect>(std::forward<Fty>(f)));
	}
}

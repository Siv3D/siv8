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
# include <Siv3D/Array.hpp>
# include <Siv3D/BlendState.hpp>
# include <Siv3D/Graphics.hpp>
# include <Siv3D/Optional.hpp>
# include <Siv3D/RasterizerState.hpp>
# include <Siv3D/Rect.hpp>
# include <Siv3D/SamplerState.hpp>
# include "Renderer2DStateUpdate.hpp"
# include "Renderer2DTransformState.hpp"

namespace s3d
{
	// 描画状態と資源の変更を同じトラッカーに記録し、次の Draw でまとめて確定する。
	template <class Command>
	class Renderer2DStateCommands
	{
		using CommandType = decltype(Command::type);

		template <class T>
		struct State
		{
			T current{};
			Array<T> values = { current };
		};

	public:

		void pushColorMul(const Float4& color) { update(CommandType::ColorMul, m_colorMul, color); }
		const Float4& getColorMul(const uint32 index) const { return m_colorMul.values[index]; }
		const Float4& getCurrentColorMul() const { return m_colorMul.current; }

		void pushColorAdd(const Float3& color) { update(CommandType::ColorAdd, m_colorAdd, color); }
		const Float3& getColorAdd(const uint32 index) const { return m_colorAdd.values[index]; }
		const Float3& getCurrentColorAdd() const { return m_colorAdd.current; }

		void pushPatternParameter(const std::array<Float4, 4>& value) { update(CommandType::PatternParameters, m_pattern, value); }
		const std::array<Float4, 4>& getPatternParameter(const uint32 index) const { return m_pattern.values[index]; }
		const std::array<Float4, 4>& getPatternParameter() const { return m_pattern.current; }

		void pushBlendState(const BlendState& state) { update(CommandType::BlendState, m_blend, state); }
		const BlendState& getBlendState(const uint32 index) const { return m_blend.values[index]; }
		const BlendState& getCurrentBlendState() const { return m_blend.current; }

		void pushRasterizerState(const RasterizerState& state) { update(CommandType::RasterizerState, m_rasterizer, state); }
		const RasterizerState& getRasterizerState(const uint32 index) const { return m_rasterizer.values[index]; }
		const RasterizerState& getCurrentRasterizerState() const { return m_rasterizer.current; }

		void pushVSSamplerState(const SamplerState& state, const uint32 slot)
		{
			SIV3D_ASSERT(slot < Graphics::TextureSlotCount);
			update(SamplerCommand(CommandType::VSSamplerState0, slot), m_vsSamplers[slot], state);
		}

		const SamplerState& getVSSamplerState(const uint32 slot, const uint32 index) const
		{
			SIV3D_ASSERT(slot < Graphics::TextureSlotCount);
			return m_vsSamplers[slot].values[index];
		}

		const SamplerState& getCurrentVSSamplerState(const uint32 slot) const
		{
			SIV3D_ASSERT(slot < Graphics::TextureSlotCount);
			return m_vsSamplers[slot].current;
		}

		void pushPSSamplerState(const SamplerState& state, const uint32 slot)
		{
			SIV3D_ASSERT(slot < Graphics::TextureSlotCount);
			update(SamplerCommand(CommandType::PSSamplerState0, slot), m_psSamplers[slot], state);
		}

		const SamplerState& getPSSamplerState(const uint32 slot, const uint32 index) const
		{
			SIV3D_ASSERT(slot < Graphics::TextureSlotCount);
			return m_psSamplers[slot].values[index];
		}

		const SamplerState& getCurrentPSSamplerState(const uint32 slot) const
		{
			SIV3D_ASSERT(slot < Graphics::TextureSlotCount);
			return m_psSamplers[slot].current;
		}

		void pushScissorRect(const Optional<Rect>& rect) { update(CommandType::ScissorRect, m_scissorRect, rect); }
		const Optional<Rect>& getScissorRect(const uint32 index) const { return m_scissorRect.values[index]; }
		const Optional<Rect>& getCurrentScissorRect() const { return m_scissorRect.current; }

		void pushViewport(const Optional<Rect>& rect) { update(CommandType::Viewport, m_viewport, rect); }
		const Optional<Rect>& getViewport(const uint32 index) const { return m_viewport.values[index]; }
		const Optional<Rect>& getCurrentViewport() const { return m_viewport.current; }

		void pushSDFParameters(const std::array<Float4, 3>& value) { update(CommandType::SDFParams, m_sdf, value); }
		const std::array<Float4, 3>& getSDFParameters(const uint32 index) const { return m_sdf.values[index]; }
		const std::array<Float4, 3>& getCurrentSDFParameters() const { return m_sdf.current; }

		void pushLocalTransform(const Mat3x2& local)
		{
			if (local != m_transform.localTransform)
			{
				m_transform.localTransform = local;
				updateAffineTransform();
			}
		}

		void pushCameraTransform(const Mat3x2& camera)
		{
			if (camera != m_transform.cameraTransform)
			{
				m_transform.cameraTransform = camera;
				updateAffineTransform();
			}
		}

		void pushQuadWarpTransform(const Mat3x3& warp)
		{
			if (warp != m_transform.quadWarpTransform)
			{
				m_transform.quadWarpTransform = warp;
				updateTransform();
			}
		}

		void setSceneScale(const Float2 scale)
		{
			if (scale != m_transform.sceneScale)
			{
				m_transform.sceneScale = scale;
				m_transform.updateRasterScaling();
			}
		}

		const Mat3x2& getCurrentLocalTransform() const { return m_transform.localTransform; }
		const Mat3x2& getCurrentCameraTransform() const { return m_transform.cameraTransform; }
		const Mat3x3& getCurrentQuadWarpTransform() const { return m_transform.quadWarpTransform; }
		const Mat3x3& getCombinedTransform(const uint32 index) const { return m_combinedTransforms[index]; }
		const Mat3x3& getCurrentCombinedTransform() const { return m_transform.combinedTransform; }
		Float2 getSceneScale() const noexcept { return m_transform.sceneScale; }
		float getCurrentRMSScaling() const noexcept { return m_transform.rmsScaling; }
		float getCurrentRasterScaling() const noexcept { return m_transform.rasterScaling; }

		float getShadowMinScaling(const Float2& center, const Float2& halfSize) noexcept
		{
			return m_transform.shadowMinScaling(center, halfSize);
		}

	protected:

		BatchStateTracker<CommandType> m_stateTracker;

		void resetStates(Array<Command>& commands)
		{
			recordStates<true>(commands);
		}

		void flushStates(Array<Command>& commands)
		{
			recordStates<false>(commands);
		}

		// Transform は SetVS / SetPS の後に記録する。
		void resetTransform(Array<Command>& commands)
		{
			m_transform.setCombinedTransform(m_combinedTransforms.back());
			m_combinedTransforms = { m_transform.combinedTransform };
			commands.emplace_back(CommandType::Transform, 0);
		}

		void flushTransform(Array<Command>& commands)
		{
			flushState(commands, CommandType::Transform, m_transform.combinedTransform, m_combinedTransforms);
		}

	private:

		State<Float4> m_colorMul{ Float4{ 1, 1, 1, 1 } };
		State<Float3> m_colorAdd{ Float3{ 0, 0, 0 } };
		State<std::array<Float4, 4>> m_pattern{};
		State<BlendState> m_blend{ BlendState::Default2D };
		State<RasterizerState> m_rasterizer{ RasterizerState::Default2D };
		std::array<State<SamplerState>, Graphics::TextureSlotCount> m_vsSamplers{};
		std::array<State<SamplerState>, Graphics::TextureSlotCount> m_psSamplers{};
		State<Optional<Rect>> m_scissorRect{};
		State<Optional<Rect>> m_viewport{};
		State<std::array<Float4, 3>> m_sdf{ { Float4{ 0.5f, 0.5f, 0, 0 }, Float4{ 0, 0, 0, 1 }, Float4{ 0, 0, 0, 0.5f } } };
		Renderer2DTransformState m_transform;
		Array<Mat3x3> m_combinedTransforms = { m_transform.combinedTransform };

		[[nodiscard]]
		static constexpr CommandType SamplerCommand(const CommandType first, const uint32 slot) noexcept
		{
			return ToEnum<CommandType>(FromEnum(first) + slot);
		}

		template <bool Reset>
		void recordStates(Array<Command>& commands)
		{
			const auto record = [&](const CommandType type, auto& state)
			{
				if constexpr (Reset)
				{
					state.current = state.values.back();
					state.values = { state.current };
					commands.emplace_back(type, 0);
				}
				else
				{
					flushState(commands, type, state.current, state.values);
				}
			};

			const auto recordSamplers = [&](const CommandType first, auto& samplers)
			{
				if (Reset || m_stateTracker.template hasAny<Graphics::TextureSlotCount>(first))
				{
					for (uint32 i = 0; i < Graphics::TextureSlotCount; ++i)
					{
						record(SamplerCommand(first, i), samplers[i]);
					}
				}
			};

			record(CommandType::ColorMul, m_colorMul);
			record(CommandType::ColorAdd, m_colorAdd);
			record(CommandType::PatternParameters, m_pattern);
			record(CommandType::BlendState, m_blend);
			record(CommandType::RasterizerState, m_rasterizer);
			recordSamplers(CommandType::VSSamplerState0, m_vsSamplers);
			recordSamplers(CommandType::PSSamplerState0, m_psSamplers);
			record(CommandType::ScissorRect, m_scissorRect);
			record(CommandType::Viewport, m_viewport);
			record(CommandType::SDFParams, m_sdf);
		}

		template <class T>
		void update(const CommandType type, State<T>& state, const T& value)
		{
			UpdateRenderer2DState(m_stateTracker, type, value, state.current, state.values);
		}

		template <class T>
		void flushState(Array<Command>& commands, const CommandType type, const T& value, Array<T>& values)
		{
			if (m_stateTracker.has(type))
			{
				commands.emplace_back(type, static_cast<uint32>(values.size()));
				values.push_back(value);
			}
		}

		void updateAffineTransform()
		{
			m_transform.updateAffineTransform();
			m_transform.updateRasterScaling();
			updateTransform();
		}

		void updateTransform()
		{
			m_transform.updateCombinedTransform();
			if (m_transform.combinedTransform == m_combinedTransforms.back())
			{
				m_stateTracker.clear(CommandType::Transform);
			}
			else
			{
				m_stateTracker.set(CommandType::Transform);
			}
		}
	};
}

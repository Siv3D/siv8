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

# include <Siv3D/Layer2D.hpp>
# include <Siv3D/Error.hpp>
# include <Siv3D/Renderer2D/ScopedLayerState.hpp>
# include <Siv3D/ScopedRenderTarget2D.hpp>
# include <Siv3D/ScopeExit.hpp>

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		ColorRenderTarget CreateLayerTarget(const Size size, const MSAASampleCount samples)
		{
			ColorRenderTarget target = (samples == MSAASampleCount::NoMSAA)
				? ColorRenderTarget{ RenderTexture{ size } }
				: ColorRenderTarget{ MSRenderTexture{ size, samples } };
			if (not target)
			{
				throw Error{ U"Layer2D: failed to create the render target" };
			}
			return target;
		}
	}

	class Layer2D::Layer2DDetail
	{
	public:

		Size size;
		const MSAASampleCount samples;
		ColorRenderTarget target;
		bool rendering = false;
		bool ready = false;

		Layer2DDetail(const Size imageSize, const MSAASampleCount sampleCount)
			: size{ imageSize }
			, samples{ sampleCount }
			, target{ CreateLayerTarget(size, samples) } {}
	};

	Layer2D::Layer2D(const Size size, const MSAASampleCount samples)
		: pImpl{ std::make_unique<Layer2DDetail>(size, samples) } {}

	Layer2D::Layer2D(Layer2D&& other) noexcept = default;

	Layer2D& Layer2D::operator =(Layer2D&& other) noexcept = default;

	Layer2D::~Layer2D() = default;

	Size Layer2D::size() const noexcept
	{
		return pImpl ? pImpl->size : Size{ 0, 0 };
	}

	MSAASampleCount Layer2D::getMSAASampleCount() const noexcept
	{
		return pImpl ? pImpl->samples : MSAASampleCount::NoMSAA;
	}

	void Layer2D::resize(const Size size)
	{
		auto& self = layer();
		if (self.size != size)
		{
			self.target = CreateLayerTarget(size, self.samples);
			self.size = size;
			self.ready = false;
		}
	}

	Layer2D& Layer2D::render(const FunctionRef<void()> paint)
	{
		auto& self = layer();
		self.rendering = true;
		const ScopeExit finish{ [&]() noexcept { self.rendering = false; } };
		self.ready = false;
		{
			const ScopedRenderTarget2D target{ self.target };
			const detail::ScopedLayerCapture capture{ detail::LayerCaptureBlend, Mat3x2::Identity() };
			self.target.clear(ColorF{ 0, 0 });
			paint();
		}
		// Switching back from the private target submits the draws before resolve.
		if (self.samples != MSAASampleCount::NoMSAA)
		{
			self.target.resolve();
		}
		self.ready = true;
		return *this;
	}

	Texture Layer2D::getTexture() const
	{
		const auto& self = layer();
		if (not self.ready)
		{
			throw Error{ U"Layer2D::getTexture(): no completed recording" };
		}
		return self.target.getTexture();
	}

	const Layer2D& Layer2D::draw(const ColorF& diffuse) const
	{
		return draw(Vec2::Zero(), diffuse);
	}

	const Layer2D& Layer2D::draw(const Vec2& pos, const ColorF& diffuse) const
	{
		const auto& self = layer();
		if (self.ready)
		{
			// Keep the parent's blend so a nested layer also contributes alpha.
			const detail::ScopedLayerShaders shaders;
			const ScopedRenderStates2D rasterizer{ RasterizerState::Default2D };
			self.target.getTexture().draw(pos, diffuse);
		}
		return *this;
	}

	Layer2D::Layer2DDetail& Layer2D::layer() const
	{
		if ((not pImpl) || pImpl->rendering)
		{
			throw Error{ U"Layer2D: layer has been moved from or is already rendering" };
		}
		return *pImpl;
	}
}

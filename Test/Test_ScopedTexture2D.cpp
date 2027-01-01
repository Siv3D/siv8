//-----------------------------------------------
//
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include <type_traits>

namespace
{
	Texture Solid(const Color color)
	{
		return Texture{ Image{ 4, 4, color }, TextureDesc::NoMipmap };
	}

	void CheckTiles(const RenderTexture& output, const std::initializer_list<Color> colors)
	{
		Image image;
		REQUIRE(output.readAsImage(image));
		REQUIRE(image.size() == Size{ 4 * static_cast<int32>(colors.size()), 4 });
		for (int32 y = 0; y < image.height(); ++y)
		{
			for (int32 x = 0; x < image.width(); ++x)
			{
				CAPTURE(x, y);
				CHECK(image[y][x] == colors.begin()[x / 4]);
			}
		}
	}

	// One output channel per texture so that swapping any two slots changes the image.
	PixelShader ChannelPS()
	{
# if SIV3D_PLATFORM(WINDOWS)
		return PixelShader::HLSL(std::string{ R"(
Texture2D base : register(t0);
Texture2D middle : register(t1);
Texture2D last : register(t7);
float4 PS() : SV_TARGET
{
    const int3 p = int3(0, 0, 0);
    return float4(base.Load(p).r, middle.Load(p).g, last.Load(p).b, 1);
}
)" }, U"PS");
# else
		return PixelShader::MSL(std::string{ R"(
#include <metal_stdlib>
using namespace metal;
fragment float4 PS(texture2d<float, access::read> base [[texture(0)]],
                   texture2d<float, access::read> middle [[texture(1)]],
                   texture2d<float, access::read> last [[texture(7)]])
{
    return float4(base.read(uint2(0)).r, middle.read(uint2(0)).g, last.read(uint2(0)).b, 1);
}
)" }, U"PS");
# endif
	}

	// The two stages use different textures at slot 7. No draw supplies a PS texture at slot 0.
	std::pair<VertexShader, PixelShader> ProceduralShaders()
	{
# if SIV3D_PLATFORM(WINDOWS)
		const std::string source = R"(
Texture2D first : register(t0);
Texture2D last : register(t7);
struct Output { float4 position : SV_POSITION; float2 rg : COLOR0; };
Output VS(uint id : SV_VertexID)
{
    Output o;
    o.position = float4(id == 2 ? 3.0 : -1.0, id == 1 ? 3.0 : -1.0, 0, 1);
    o.rg = float2(first.Load(int3(0, 0, 0)).r, last.Load(int3(0, 0, 0)).g);
    return o;
}
float4 PS(Output input) : SV_TARGET { return float4(input.rg, last.Load(int3(0, 0, 0)).b, 1); }
)";
		return { VertexShader::HLSL(source, U"VS"), PixelShader::HLSL(source, U"PS") };
# else
		const std::string source = R"(
#include <metal_stdlib>
using namespace metal;
struct Output { float4 position [[position]]; float2 rg; };
vertex Output VS(uint id [[vertex_id]], texture2d<float, access::read> first [[texture(0)]],
                 texture2d<float, access::read> last [[texture(7)]])
{
    return { float4(id == 2 ? 3.0 : -1.0, id == 1 ? 3.0 : -1.0, 0, 1),
             float2(first.read(uint2(0)).r, last.read(uint2(0)).g) };
}
fragment float4 PS(Output input [[stage_in]], texture2d<float, access::read> last [[texture(7)]])
{
    return float4(input.rg, last.read(uint2(0)).b, 1);
}
)";
		return { VertexShader::MSL(source, U"VS"), PixelShader::MSL(source, U"PS") };
# endif
	}
}

TEST_CASE("ScopedTexture2D.slot_ranges_and_empty_handles")
{
	static_assert(std::is_nothrow_move_constructible_v<ScopedPSTexture2D>);
	static_assert(not std::is_copy_constructible_v<ScopedPSTexture2D>);
	static_assert(not std::is_move_assignable_v<ScopedVSTexture2D>);
	const auto texture = Solid(Palette::White);
	REQUIRE(texture);
	const ScopedPSTexture2D inactive;
	CHECK_THROWS_AS((ScopedPSTexture2D{ 0, texture }), Error);
	CHECK_THROWS_AS((ScopedPSTexture2D{ 0, none }), Error);
	CHECK_THROWS_AS((ScopedPSTexture2D{ 1, Texture{} }), Error);
	CHECK_THROWS_AS((ScopedVSTexture2D{ 0, Texture{} }), Error);
	for (const uint32 slot : { Graphics::TextureSlotCount, 0xFFFFFFFFu })
	{
		CHECK_THROWS_AS((ScopedPSTexture2D{ slot, texture }), Error);
		CHECK_THROWS_AS((ScopedVSTexture2D{ slot, texture }), Error);
		CHECK_THROWS_AS((ScopedPSTexture2D{ slot, none }), Error);
		CHECK_THROWS_AS((ScopedVSTexture2D{ slot, none }), Error);
	}
}

TEST_CASE("ScopedTexture2D.draw_slot_zero_and_nested_short_lived_inputs")
{
	REQUIRE(System::Update());
	const PixelShader ps = ChannelPS();
	REQUIRE(ps);
	const Transformer2D local{ Mat3x2::Identity(), Transformer2D::Target::SetLocal };
	const Transformer2D camera{ Mat3x2::Identity(), Transformer2D::Target::SetCamera };
	const ScopedQuadWarp2D warp{ Mat3x3::Identity(), ScopedQuadWarp2D::Target::Set };
	const ScopedScissorRect2D scissor{ none };
	const ScopedRenderStates2D states{ BlendState::Opaque, RasterizerState::Default2D };
	const RenderTexture output{ Size{ 16, 4 }, Palette::Black };
	const ScopedRenderTarget2D target{ output };
	{
		const ScopedCustomShader2D shader{ VertexShader{}, ps };
		const ScopedPSTexture2D green{ 1, Solid(Palette::Lime) };
		const ScopedPSTexture2D blue{ 7, Solid(Palette::Blue) };
		const Texture red = Solid(Palette::Red);
		red.draw(0, 0);
		Optional<ScopedPSTexture2D> owner;
		{
			ScopedPSTexture2D inner{ 1, Solid(Color{ 0, 64, 0 }) };
			owner.emplace(std::move(inner));
		}
		red.draw(4, 0);
		owner.reset();
		{
			const ScopedPSTexture2D inner{ 7, Solid(Color{ 0, 0, 128 }) };
			red.draw(8, 0);
		}
		Solid(Palette::Black).draw(12, 0);
	}
	// All source handles and scopes have expired before replay.
	CheckTiles(output, { Palette::White, Color{ 255, 64, 255 }, Color{ 255, 255, 128 }, Palette::Cyan });
}

TEST_CASE("ScopedTexture2D.procedural_stages_restore_across_flush_and_frames")
{
	REQUIRE(System::Update());
	const auto [vs, ps] = ProceduralShaders();
	REQUIRE(vs);
	REQUIRE(ps);
	const ScopedCustomShader2D shaders{ vs, ps };
	const ScopedScissorRect2D scissor{ none };
	const ScopedRenderStates2D states{ BlendState::Opaque, RasterizerState::Default2D };
	const ScopedVSTexture2D red{ 0, Solid(Palette::Red) };
	const ScopedVSTexture2D green{ 7, Solid(Palette::Lime) };
	const ScopedPSTexture2D blue{ 7, Solid(Palette::Blue) };
	const RenderTexture output{ Size{ 20, 4 }, Palette::Black };
	const ScopedRenderTarget2D target{ output };
	const auto draw = [](const int32 x)
	{
		const ScopedViewport2D viewport{ Rect{ x, 0, 4, 4 } };
		Graphics2D::DrawTriangles(1);
	};
	draw(0);
	{
		const ScopedPSTexture2D innerPS{ 7, Solid(Color{ 0, 0, 128 }) };
		{
			const ScopedVSTexture2D unbound{ 0, none };
			Graphics2D::Flush();
		}
		draw(4);
		{
			const ScopedVSTexture2D innerVS{ 0, Solid(Color{ 64, 0, 0 }) };
			draw(8);
			REQUIRE(System::Update());
			draw(12);
		}
	}
	draw(16);
	CheckTiles(output, { Palette::White, Color{ 255, 255, 128 }, Color{ 64, 255, 128 }, Color{ 64, 255, 128 }, Palette::White });
}

TEST_CASE("ScopedTexture2D.active_msaa_target_samples_previous_resolve")
{
	REQUIRE(System::Update());
	const auto [vs, ps] = ProceduralShaders();
	REQUIRE(vs);
	REQUIRE(ps);
	const ScopedCustomShader2D shader{ vs, ps };
	const ScopedScissorRect2D scissor{ none };
	const ScopedRenderStates2D states{ BlendState::Opaque, RasterizerState::Default2D };
	const MSRenderTexture ms{ Size{ 4, 4 }, Palette::Magenta };
	REQUIRE(ms);
	ms.clear(Palette::Black);
	const ScopedPSTexture2D blue{ 7, ms };
	{
		const ScopedRenderTarget2D target{ ms };
		const ScopedVSTexture2D red{ 0, ms };
		const ScopedVSTexture2D green{ 7, Solid(Palette::Lime) };
		Graphics2D::DrawTriangles(1);
	}
	ms.resolve();
	Image image;
	REQUIRE(ms.readAsImage(image));
	CHECK(image == Image{ 4, 4, Palette::White });
}

TEST_CASE("ScopedTexture2D.render_texture_operations_and_exception_restore")
{
	REQUIRE(System::Update());
	const auto [vs, ps] = ProceduralShaders();
	REQUIRE(vs);
	REQUIRE(ps);
	const RenderTexture source{ Size{ 4, 4 }, Palette::Blue };
	const RenderTexture input{ source.size(), Palette::Black }, output{ source.size(), Palette::Black };
	const ScopedRenderTarget2D target{ output };
	const ScopedScissorRect2D scissor{ none };
	const ScopedRenderStates2D states{ BlendState::Opaque, RasterizerState::Default2D };
	const ScopedCustomShader2D shader{ vs, ps };
	const ScopedVSTexture2D red{ 0, Solid(Palette::Red) };
	const ScopedVSTexture2D green{ 7, Solid(Palette::Lime) };
	const ScopedPSTexture2D blue{ 7, input };
	const auto invalid = [&]
	{
		const ScopedVSTexture2D inner{ 7, Solid(Palette::Black) };
		const ScopedPSTexture2D bad{ 7, output };
	};
	CHECK_THROWS_AS(invalid(), Error);
	// The existing binding samples the image updated by the separate filter pass.
	RenderTextureOps::Resample(source, input);
	Graphics2D::DrawTriangles(1);
	CheckTiles(output, { Palette::White });
}

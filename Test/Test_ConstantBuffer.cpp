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

# include "Siv3DTest.hpp"
# include "../Siv3D/src/Siv3D/Renderer2D/ConstantBuffer2DCommands.hpp"
# include "../Siv3D/src/Siv3D/Renderer2D/IRenderer2D.hpp"
# include "../Siv3D/src/Siv3D/Engine/Siv3DEngine.hpp"
# include <cstring>
# include <memory>
# include <optional>

# if SIV3D_PLATFORM(WINDOWS)
# include <iostream>
# include "../Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/Renderer2D/D3D11/D3D11Renderer2DCommandManager.hpp"
# include <Siv3D/ConstantBuffer/D3D11/ConstantBuffer_D3D11.hpp>
# include "D3D11TestHelper.hpp"
# elif SIV3D_PLATFORM(MACOS)
# include "../Siv3D/src/Siv3D-Platform/macOS/Siv3D/Renderer2D/Metal/MetalRenderer2DCommandManager.hpp"
# endif

namespace
{
# if SIV3D_PLATFORM(WINDOWS)
	using ConstantBufferCommandManager = D3D11Renderer2DCommandManager;
	using ConstantBufferCommandType = D3D11Renderer2DCommandType;
# elif SIV3D_PLATFORM(MACOS)
	using ConstantBufferCommandManager = MetalRenderer2DCommandManager;
	using ConstantBufferCommandType = MetalRenderer2DCommandType;
# endif

	struct Parameters
	{
		Float4 value;
	};

	struct ConstantBufferSceneScope
	{
		ColorF background = Scene::GetBackground();
		Transformer2D camera{ Mat3x2::Identity(), Transformer2D::Target::SetCamera };
		Transformer2D local{ Mat3x2::Identity(), Transformer2D::Target::SetLocal };
		ScopedColorMul2D mul{ Palette::White, ScopedColorMul2D::Target::Set };
		ScopedColorAdd2D add{ 0.0, ScopedColorAdd2D::Target::Set };
		ScopedRenderStates2D blend{ BlendState::Default2D };

		std::array<std::array<uint32, Graphics::ConstantBufferSlotCount>, 2> previous{};

		ConstantBufferSceneScope()
		{
			Scene::SetBackground(Palette::Black);
			for (uint32 stage = 0; stage < previous.size(); ++stage)
			{
				for (uint32 slot = 2; slot < Graphics::ConstantBufferSlotCount; ++slot)
				{
					previous[stage][slot] = SIV3D_ENGINE(Renderer2D)->beginConstantBufferScope(static_cast<ShaderStage>(stage), slot, nullptr, 0);
				}
			}
		}

		~ConstantBufferSceneScope()
		{
			for (uint32 stage = 0; stage < previous.size(); ++stage)
			{
				for (uint32 slot = 2; slot < Graphics::ConstantBufferSlotCount; ++slot)
				{
					SIV3D_ENGINE(Renderer2D)->endConstantBufferScope(static_cast<ShaderStage>(stage), slot, previous[stage][slot]);
				}
			}
			Scene::SetBackground(background);
		}
	};

	template <class Draw>
	Image CaptureConstants(Draw&& draw)
	{
		draw();
		ScreenCapture::RequestCurrentFrame();
		REQUIRE(System::Update());
		REQUIRE(ScreenCapture::HasNewFrame());
		return ScreenCapture::GetFrame();
	}

	PixelShader LoadConstantPS(const StringView entry)
	{
		return HLSL{ U"example/shader/hlsl/constant_buffer.hlsl", String{ entry } }
			| MSL{ U"example/shader/msl/constant_buffer.metal", String{ entry } };
	}

	void CheckImages(const Image& actual, const Image& expected)
	{
		REQUIRE(actual.size() == expected.size());
		int32 maximumDifference = 0;
		for (size_t i = 0; i < (actual.size_bytes() / sizeof(Color)); ++i)
		{
			const auto a = actual.data()[i], b = expected.data()[i];
			maximumDifference = Max(maximumDifference, Max(Abs(int32(a.r) - b.r), Abs(int32(a.g) - b.g), Abs(int32(a.b) - b.b)), Abs(int32(a.a) - b.a));
		}
		CHECK(maximumDifference <= 1);
	}
}

TEST_CASE("ConstantBuffer.storage_and_dirty")
{
	struct Small { uint32 bits[5]; };
	struct alignas(32) Aligned { uint32 bits[8]; };
	STATIC_REQUIRE(ConstantBuffer<Small>::Size == 32);
	STATIC_REQUIRE(ConstantBuffer<Small>::NumVectors == 2);
	STATIC_REQUIRE(ConstantBuffer<Aligned>::Alignment == 32);
	STATIC_REQUIRE(ConstantBuffer<std::array<Float4, 4096>>::Size == 65536);
	ConstantBuffer<Small> cb;
	CHECK(cb.isDirty());
	CHECK(std::as_const(cb)->bits[0] == 0);
	CHECK(cb._update_if_dirty());
	CHECK_FALSE(cb.isDirty());
	CHECK_FALSE(cb._update_if_dirty());
	cb->bits[4] = 0xFEDCBA98u;
	CHECK(cb.isDirty());
	CHECK(cb._update_if_dirty());
	CHECK_FALSE(cb.isDirty());
	cb = Small{ { 1, 2, 3, 4, 5 } };
	CHECK(cb.isDirty());
	const void* data = cb._data();
	ConstantBuffer<Small> moved{ std::move(cb) };
	CHECK(moved._data() == data);
	CHECK(std::as_const(moved)->bits[4] == 5);
	ConstantBuffer<Aligned> aligned;
	CHECK((reinterpret_cast<uintptr_t>(aligned._data()) % 32) == 0);
}

TEST_CASE("ConstantBuffer.active_size_storage_dirty_and_validation")
{
	using Payload = std::array<Float4, 3>;
	const Payload values{ Float4{ 1, 2, 3, 4 }, Float4{ 5, 6, 7, 8 }, Float4{ 9, 10, 11, 12 } };
	ConstantBuffer<Payload> cb{ values };
	CHECK(cb.size() == 48);
	CHECK(cb.activeSize() == cb.size());
	const void* storage = cb._data();
	for (const size_t size : { 48u, 16u, 32u, 48u })
	{
		cb.setActiveSize(size);
		CHECK(cb.isDirty());
		REQUIRE(cb._update_if_dirty());
		CHECK_FALSE(cb.isDirty());
		cb.setActiveSize(size);
		CHECK_FALSE(cb.isDirty());
		CHECK_FALSE(cb._update_if_dirty());
		CHECK(cb.activeSize() == size);
		CHECK(cb.size() == 48);
		CHECK(cb._data() == storage);
		CHECK(*std::as_const(cb) == values);
	}
	for (const bool dirty : { false, true })
	{
		cb.setDirty(dirty);
		for (const size_t invalid : { size_t{ 0 }, size_t{ 1 }, size_t{ 15 }, size_t{ 17 }, size_t{ 33 }, size_t{ 64 }, std::numeric_limits<size_t>::max() })
		{
			CAPTURE(invalid, dirty);
			CHECK_THROWS_AS(cb.setActiveSize(invalid), Error);
			CHECK(cb.activeSize() == 48);
			CHECK(cb.isDirty() == dirty);
			CHECK(*std::as_const(cb) == values);
		}
	}
	cb.setActiveSize(16);
	cb = values;
	CHECK(cb.activeSize() == 16);
	REQUIRE(cb._update_if_dirty());
	ConstantBuffer<Payload> moved{ std::move(cb) };
	CHECK(moved.activeSize() == 16);
	CHECK_FALSE(moved.isDirty());
	CHECK(moved._data() == storage);
	ConstantBuffer<Payload> assigned;
	assigned = std::move(moved);
	CHECK(assigned.activeSize() == 16);
	CHECK_FALSE(assigned.isDirty());
	CHECK(assigned._data() == storage);
	assigned.setActiveSize(assigned.size());
	REQUIRE(assigned._update_if_dirty());
	CHECK(*std::as_const(assigned) == values);
}

TEST_CASE("ConstantBuffer.active_size_snapshot_capacity_and_reuse")
{
	ConstantBuffer<std::array<Float4, 49>> cb;
	(*cb)[0] = Float4{ 1, 2, 3, 4 };
	cb.setActiveSize(16);
	ConstantBuffer2DCommands commands;
	commands.push(ShaderStage::Pixel, 3, cb._data(), cb.activeSize(), cb.size());
	commands.flush();
	const uint32 previous = commands.save(ShaderStage::Pixel, 3);
	cb.setActiveSize(208);
	(*cb)[12] = Float4{ 5, 6, 7, 8 };
	commands.push(ShaderStage::Pixel, 3, cb._data(), cb.activeSize(), cb.size());
	commands.flush();
	commands.restore(ShaderStage::Pixel, 3, previous);
	commands.flush();
	REQUIRE(commands.size() == 3);
	CHECK(commands.get(0).size == 16);
	CHECK(commands.get(1).size == 208);
	CHECK(commands.get(2).size == 16);
	for (uint32 i = 0; i < 3; ++i) { CHECK(commands.get(i).capacity == 784); }
	Float4 last;
	std::memcpy(&last, static_cast<const std::byte*>(commands.data(commands.get(1))) + 192, sizeof(last));
	CHECK(last == Float4{ 5, 6, 7, 8 });
	commands.reset();
	CHECK(commands.get(0).size == 16);
	CHECK(commands.get(0).capacity == 784);
	// Reusing snapshot storage must replace its capacity metadata as well as its bytes.
	for (int32 i = 0; i < 4; ++i)
	{
		commands.push(ShaderStage::Pixel, 3, &last, sizeof(last));
		commands.flush();
		commands.reset();
		CHECK(commands.get(0).size == 16);
		CHECK(commands.get(0).capacity == 16);
	}
}

namespace
{
	std::pair<VertexShader, PixelShader> ActiveSizeShaders()
	{
# if SIV3D_PLATFORM(WINDOWS)
		const std::string source = R"(
cbuffer V : register(b2) { float4 v[4096]; }
cbuffer P : register(b3) { float4 p[4096]; }
struct Output { float4 position : SV_POSITION; float4 color : COLOR0; };
Output VS(uint id : SV_VertexID)
{
    Output o;
    o.position = float4(id == 2 ? 3.0 : -1.0, id == 1 ? 3.0 : -1.0, 0, 1);
    o.color = v[uint(v[0].x)];
    return o;
}
float4 PS(Output input) : SV_TARGET { return (input.color + p[uint(p[0].x)]) * 0.5; }
)";
		return { VertexShader::HLSL(source, U"VS"), PixelShader::HLSL(source, U"PS") };
# else
		const std::string source = R"(
#include <metal_stdlib>
using namespace metal;
struct Output { float4 position [[position]]; float4 color; };
vertex Output VS(uint id [[vertex_id]], constant float4* v [[buffer(2)]])
{
    return { float4(id == 2 ? 3.0 : -1.0, id == 1 ? 3.0 : -1.0, 0, 1), v[uint(v[0].x)] };
}
fragment float4 PS(Output in [[stage_in]], constant float4* p [[buffer(3)]])
{
    return (in.color + p[uint(p[0].x)]) * 0.5;
}
)";
		return { VertexShader::MSL(source, U"VS"), PixelShader::MSL(source, U"PS") };
# endif
	}
}

TEST_CASE("ConstantBuffer.active_size_scopes_restore_across_flush_and_frames")
{
	const ConstantBufferSceneScope state;
	REQUIRE(System::Update());
	const auto [vs, ps] = ActiveSizeShaders();
	REQUIRE(vs);
	REQUIRE(ps);
	const ScopedCustomShader2D shaders{ vs, ps };
	const ScopedScissorRect2D scissor{ none };
	const ScopedRenderStates2D blend{ BlendState::Opaque };
	const RenderTexture output{ Size{ 16, 8 } };
	ConstantBuffer<std::array<Float4, 4096>> cb;
	(*cb)[0] = Float4{ 4095, 0, 0, 0 };
	(*cb)[4095] = Float4{ 1, 0, 1, 1 };
	const ScopedVSConstantBuffer2D outerVS{ 2, cb };
	const ScopedPSConstantBuffer2D outerPS{ 3, cb };
	const std::array<size_t, 8> sizes{ 16, 208, 784, 4096, 4112, 65536, 16, 65536 };
	for (int32 frame = 0; frame < 3; ++frame)
	{
		for (size_t i = 0; i < sizes.size(); ++i)
		{
			CAPTURE(frame, sizes[i]);
			const ScopedRenderTarget2D target{ output };
			output.clear(Palette::Black);
			const size_t last = (sizes[i] / sizeof(Float4) - 1);
			const Color color = (last == 0) ? Palette::Lime : ((i % 2) ? Palette::Blue : Palette::Red);
			cb.setActiveSize(sizes[i]);
			(*cb)[0] = Float4{ static_cast<float>(last), 0, 0, 0 };
			(*cb)[last] = color.toFloat4();
			{
				const ScopedVSConstantBuffer2D innerVS{ 2, cb };
				const ScopedPSConstantBuffer2D innerPS{ 3, cb };
				// Existing snapshots retain both their data and size after these changes.
				cb.setActiveSize(cb.size());
				(*cb)[0] = Float4{ 0, 0, 0, 1 };
				Graphics2D::Flush();
				const ScopedViewport2D viewport{ Rect{ 0, 0, 8, 8 } };
				Graphics2D::DrawTriangles(1);
			}
			Graphics2D::Flush();
			{
				const ScopedViewport2D viewport{ Rect{ 8, 0, 8, 8 } };
				Graphics2D::DrawTriangles(1);
			}
			Image actual;
			REQUIRE(output.readAsImage(actual));
			for (int32 y = 0; y < 8; ++y)
			{
				for (int32 x = 0; x < 16; ++x)
				{
					CHECK(actual[y][x] == (x < 8 ? color : Palette::Magenta));
				}
			}
		}
		REQUIRE(System::Update());
	}
}

TEST_CASE("ConstantBuffer.snapshot_owns_bytes")
{
	ConstantBuffer2DCommands commands;
	{
		ConstantBuffer<Parameters> cb{ Parameters{ Float4{ 1, 2, 3, 4 } } };
		commands.push(ShaderStage::Pixel, 2, cb._data(), cb.size());
		commands.flush();
		CHECK(commands.size() == 1);
		cb->value = Float4{ 5, 6, 7, 8 };
		commands.push(ShaderStage::Vertex, 13, cb._data(), cb.size());
	}
	commands.flush();
	CHECK(commands.size() == 2);
	// Growing the snapshot table must not invalidate previous values.
	const std::array<uint32, 4096> integers{};
	commands.push(ShaderStage::Pixel, 3, integers.data(), sizeof(integers));
	commands.flush();
	Parameters first{}, second{};
	std::memcpy(&first, commands.data(commands.get(0)), sizeof(first));
	std::memcpy(&second, commands.data(commands.get(1)), sizeof(second));
	CHECK(first.value == Float4{ 1, 2, 3, 4 });
	CHECK(second.value == Float4{ 5, 6, 7, 8 });
	CHECK(commands.get(1).stage == ShaderStage::Vertex);
	CHECK(commands.get(1).slot == 13);
	commands.reset();
	CHECK(commands.size() == 3);
	// Vertex slots precede pixel slots in the replay.
	std::memcpy(&first, commands.data(commands.get(1)), sizeof(first));
	CHECK(first.value == Float4{ 1, 2, 3, 4 });
	commands.push(ShaderStage::Pixel, 2, &second, sizeof(second));
	commands.flush();
	CHECK(commands.size() == 4);
}

TEST_CASE("ConstantBuffer.invalid_slots")
{
	ConstantBuffer<Parameters> cb{};
	for (const uint32 slot : { 0u, 1u, 14u, 0xFFFFFFFFu })
	{
		CHECK_THROWS_AS((ScopedVSConstantBuffer2D{ slot, cb }), Error);
		CHECK_THROWS_AS((ScopedPSConstantBuffer2D{ slot, cb }), Error);
	}
}

TEST_CASE("ConstantBuffer.sample_shaders_snapshot_and_PMA")
{
	const ConstantBufferSceneScope scope;
	const PixelShader shape = LoadConstantPS(U"PS_TintShape");
	const PixelShader texture = LoadConstantPS(U"PS_TintTexture");
	const VertexShader offset = HLSL{ U"example/shader/hlsl/constant_buffer.hlsl", U"VS_Offset" }
		| MSL{ U"example/shader/msl/constant_buffer.metal", U"VS_Offset" };
	REQUIRE(shape);
	REQUIRE(texture);
	REQUIRE(offset);
	Image pixels{ 8, 8, Color{ 200, 100, 50, 128 } };
	pixels.premultiplyAlpha();
	const Texture image{ pixels };
	REQUIRE(image);
	REQUIRE(System::Update());
	const auto reference = CaptureConstants([&]
	{
		Rect{ 30, 20, 30, 30 }.draw(Palette::Red);
		Rect{ 80, 20, 30, 30 }.draw(Palette::Lime);
		Rect{ 130, 20, 30, 30 }.draw(Palette::Lime);
		image.resized(40, 40).draw(20, 80, ColorF{ 0.5, 1.0, 0.75, 0.5 });
		Rect{ 20, 140, 30, 30 }.draw(Palette::Blue);
	});
	for (int32 frame = 0; frame < 5; ++frame)
	{
		const auto actual = CaptureConstants([&]
		{
			{
				ConstantBuffer<Parameters> cb{ Parameters{ Float4{ 10, 0, 0, 0 } } };
				// One object supplies both stages, with independent snapshots.
				const ScopedVSConstantBuffer2D offsetConstants{ 2, cb };
				cb->value = Float4{ 1, 0, 0, 1 };
				const ScopedPSConstantBuffer2D redConstants{ 2, cb };
				const ScopedCustomShader2D shader{ offset, shape };
				Rect{ 20, 20, 30, 30 }.draw();
				cb->value = Float4{ 0, 1, 0, 1 };
				const ScopedPSConstantBuffer2D greenConstants{ 2, cb };
				Rect{ 70, 20, 30, 30 }.draw();
				cb->value = Float4{ 0, 0, 1, 1 }; // The existing green snapshot remains.
				Rect{ 120, 20, 30, 30 }.draw();
			}
			{
				// The source buffer is destroyed before the queued texture draw.
				const ScopedPSConstantBuffer2D tint{ 2,
					ConstantBuffer<Parameters>{ Parameters{ Float4{ 0.5f, 1, 0.75f, 0.5f } } } };
				const ScopedCustomShader2D shader{ texture };
				image.resized(40, 40).draw(20, 80);
			}
			Rect{ 20, 140, 30, 30 }.draw(Palette::Blue);
		});
		CheckImages(actual, reference);
	}
}

TEST_CASE("ConstantBuffer.independent_slots_and_integer_payload")
{
	const ConstantBufferSceneScope scope;
# if SIV3D_PLATFORM(WINDOWS)
	const PixelShader ps = PixelShader::HLSL(std::string{ R"(
cbuffer A : register(b2) { uint4 a; }
cbuffer B : register(b13) { uint4 b; }
float4 PS() : SV_TARGET { return float4(float(a.x) / 255.0, float(b.x) / 255.0, 0, 1); }
)" }, U"PS");
# else
	const PixelShader ps = PixelShader::MSL(std::string{ R"(
#include <metal_stdlib>
using namespace metal;
fragment float4 PS(constant uint4& a [[buffer(2)]], constant uint4& b [[buffer(13)]])
{ return float4(float(a.x) / 255.0, float(b.x) / 255.0, 0, 1); }
)" }, U"PS");
# endif
	REQUIRE(ps);
	REQUIRE(System::Update());
	const auto reference = CaptureConstants([] { Rect{ 20, 20, 30, 30 }.draw(Color{ 64, 192, 0 }); });
	const auto actual = CaptureConstants([&]
	{
		ConstantBuffer<std::array<uint32, 4>> cb;
		(*cb)[0] = 64;
		const ScopedPSConstantBuffer2D firstSlot{ 2, cb };
		(*cb)[0] = 192;
		const ScopedPSConstantBuffer2D lastSlot{ 13, cb };
		const ScopedCustomShader2D shader{ ps };
		Rect{ 20, 20, 30, 30 }.draw();
	});
	CheckImages(actual, reference);
}

namespace
{
	template <size_t Count>
	void CheckLargeConstantBuffers()
	{
		const ConstantBufferSceneScope scope;
# if SIV3D_PLATFORM(WINDOWS)
		const std::string source = "cbuffer C : register(b2) { float4 values[" + std::to_string(Count)
			+ "]; } float4 PS() : SV_TARGET { return (values[0] + values[" + std::to_string(Count - 1) + "]) * 0.5; }";
		const PixelShader ps = PixelShader::HLSL(source, U"PS");
# else
		const std::string source = "#include <metal_stdlib>\nusing namespace metal;\nstruct C { float4 values[" + std::to_string(Count)
			+ "]; }; fragment float4 PS(constant C& c [[buffer(2)]]) { return (c.values[0] + c.values[" + std::to_string(Count - 1) + "]) * 0.5; }";
		const PixelShader ps = PixelShader::MSL(source, U"PS");
# endif
# if SIV3D_PLATFORM(WINDOWS)
		const std::string vertexSource = "cbuffer C : register(b13) { float4 values[" + std::to_string(Count) + R"(]; }
cbuffer V : register(b0) { row_major float3x4 transform; float4 colorMul; }
struct Input { float2 pos : POSITION; float2 uv : TEXCOORD0; float4 color : COLOR0; };
struct Output { float4 pos : SV_POSITION; float4 color : COLOR0; float2 uv : TEXCOORD0; };
Output VS(Input input)
{
    float2 p = input.pos + values[0].xy + values[)" + std::to_string(Count - 1) + R"(].xy;
    Output result;
    result.pos = mul(float3(p, 1), transform);
    result.color = input.color * colorMul;
    result.color.rgb *= result.color.a;
    result.uv = input.uv;
    return result;
})";
		const VertexShader vs = VertexShader::HLSL(vertexSource, U"VS");
# else
		const std::string vertexSource = "#include <metal_stdlib>\nusing namespace metal;\nstruct C { float4 values[" + std::to_string(Count) + R"(]; };
struct V { float3x4 transform; float4 colorMul; };
struct Input { float2 pos; float2 uv; float4 color; };
struct Output { float4 pos [[position]]; float4 color; float2 uv; };
vertex Output VS(uint id [[vertex_id]], constant Input* vertices [[buffer(0)]],
                 constant V& v [[buffer(1)]], constant C& c [[buffer(13)]])
{
    float2 p = vertices[id].pos + c.values[0].xy + c.values[)" + std::to_string(Count - 1) + R"(].xy;
    Output result;
    result.pos = (v.transform * float3(p, 1));
    result.color = vertices[id].color * v.colorMul;
    result.color.rgb *= result.color.a;
    result.uv = vertices[id].uv;
    return result;
})";
		const VertexShader vs = VertexShader::MSL(vertexSource, U"VS");
# endif
		REQUIRE(vs);
		REQUIRE(ps);
		ConstantBuffer<std::array<Float4, Count>> cb;
		REQUIRE(System::Update());
		const auto reference = CaptureConstants([]
		{
			for (int32 i = 0; i < 24; ++i)
			{
				Rect{ (30 + i % 8 * 30), (20 + i / 8 * 30), 20, 20 }.draw((i % 2) ? Palette::Blue : Palette::Red);
			}
			Rect{ 30, 160, 20, 20 }.draw(Palette::Red);
			Rect{ 70, 160, 20, 20 }.draw(Palette::Blue);
		});
		const ScopedCustomShader2D shader{ vs, ps };
		(*cb)[0] = (*cb)[Count - 1] = Float4{ 5, 0, 0, 0 };
		const ScopedVSConstantBuffer2D outerOffset{ 13, cb };
		(*cb)[0] = (*cb)[Count - 1] = Float4{ 0, 0, 1, 1 };
		const ScopedPSConstantBuffer2D outerTint{ 2, cb };
		for (int32 frame = 0; frame < 5; ++frame)
		{
			const auto actual = CaptureConstants([&]
			{
				for (int32 i = 0; i < 24; ++i)
				{
					// A second encoder/flush in the same frame must not recycle prior upload data.
					if (i == 12) { Graphics2D::Flush(); }
					(*cb)[0] = (*cb)[Count - 1] = Float4{ 5, 0, 0, 0 };
					const ScopedVSConstantBuffer2D offset{ 13, cb };
					(*cb)[0] = (*cb)[Count - 1] = ((i % 2) ? Float4{ 0, 0, 1, 1 } : Float4{ 1, 0, 0, 1 });
					const ScopedPSConstantBuffer2D tint{ 2, cb };
					Rect{ (20 + i % 8 * 30), (20 + i / 8 * 30), 20, 20 }.draw();
				}
				{
					(*cb)[0] = (*cb)[Count - 1] = Float4{ 1, 0, 0, 1 };
					const ScopedPSConstantBuffer2D inner{ 2, cb };
					Graphics2D::Flush();
					Rect{ 20, 160, 20, 20 }.draw();
				}
				Graphics2D::Flush();
				// Both outer snapshots survive the flush without reconstructing their scopes.
				Rect{ 60, 160, 20, 20 }.draw();
			});
			CheckImages(actual, reference);
		}
	}
}

TEST_CASE("ConstantBuffer.size_boundaries_and_flush")
{
	SECTION("4096 bytes") { CheckLargeConstantBuffers<256>(); }
	SECTION("4112 bytes") { CheckLargeConstantBuffers<257>(); }
	SECTION("65536 bytes") { CheckLargeConstantBuffers<4096>(); }
}

TEST_CASE("ConstantBuffer.saved_values_and_storage_reuse")
{
	ConstantBuffer2DCommands commands;
	const Parameters red{ Float4{ 1, 0, 0, 1 } }, green{ Float4{ 0, 1, 0, 1 } };
	const uint32 unset = commands.save(ShaderStage::Pixel, 2);
	CHECK(unset == 0);
	commands.push(ShaderStage::Pixel, 2, &red, sizeof(red));
	const uint32 saved = commands.save(ShaderStage::Pixel, 2);
	commands.flush();
	const void* redStorage = commands.data(commands.get(0));
	commands.push(ShaderStage::Pixel, 2, &green, sizeof(green));
	commands.flush();
	for (int32 i = 0; i < 4; ++i)
	{
		commands.reset();
		CHECK(commands.size() == 1);
		Parameters value;
		std::memcpy(&value, commands.data(commands.get(0)), sizeof(value));
		CHECK(value.value == green.value);
	}
	const uint32 restored = static_cast<uint32>(commands.size());
	commands.restore(ShaderStage::Pixel, 2, saved);
	commands.flush();
	CHECK(commands.data(commands.get(restored)) == redStorage);
	Parameters value;
	std::memcpy(&value, commands.data(commands.get(restored)), sizeof(value));
	CHECK(value.value == red.value);
	const uint32 cleared = static_cast<uint32>(commands.size());
	commands.restore(ShaderStage::Pixel, 2, unset);
	commands.flush();
	CHECK(commands.get(cleared).size == 0);
	CHECK(commands.data(commands.get(cleared)) == nullptr);
	commands.reset();
	CHECK(commands.size() == 0);

	// Steady-state Set/flush reuses two blocks, without growing per frame.
	std::array<uint32, 2> snapshots{};
	for (int32 i = 0; i < 100; ++i)
	{
		const uint32 index = static_cast<uint32>(commands.size());
		commands.push(ShaderStage::Vertex, 13, &red, sizeof(red));
		commands.flush();
		const uint32 snapshot = commands.get(index).snapshot;
		if (i < 2) { snapshots[i] = snapshot; }
		else { CHECK((snapshot == snapshots[0] || snapshot == snapshots[1])); }
		commands.reset();
	}
}

TEST_CASE("ConstantBuffer.persists_across_flush_and_frames")
{
	const ConstantBufferSceneScope scope;
	const PixelShader ps = LoadConstantPS(U"PS_TintShape");
	const VertexShader vs = HLSL{ U"example/shader/hlsl/constant_buffer.hlsl", U"VS_Offset" }
		| MSL{ U"example/shader/msl/constant_buffer.metal", U"VS_Offset" };
	REQUIRE(vs);
	REQUIRE(ps);
	const auto oldVS = Graphics2D::GetCustomVertexShader();
	const auto oldPS = Graphics2D::GetCustomPixelShader();
	REQUIRE(System::Update());
	const auto reference = CaptureConstants([]
	{
		Rect{ 30, 20, 30, 30 }.draw(Palette::Red);
		Rect{ 80, 20, 30, 30 }.draw(Palette::Red);
	});
	const ScopedVSConstantBuffer2D offset{ 2,
		ConstantBuffer<Parameters>{ Parameters{ Float4{ 10, 0, 0, 0 } } } };
	const ScopedPSConstantBuffer2D tint{ 2,
		ConstantBuffer<Parameters>{ Parameters{ Float4{ 1, 0, 0, 1 } } } };
	{
		const ScopedCustomShader2D shader{ vs, ps };
		for (int32 frame = 0; frame < 5; ++frame)
		{
			const auto actual = CaptureConstants([&]
			{
				Rect{ 20, 20, 30, 30 }.draw();
				Graphics2D::Flush();
				Graphics2D::Flush(); // No draw between flushes.
				CHECK(Graphics2D::GetCustomVertexShader()->id() == vs.id());
				CHECK(Graphics2D::GetCustomPixelShader()->id() == ps.id());
				Rect{ 70, 20, 30, 30 }.draw();
			});
			CheckImages(actual, reference);
			CHECK(Graphics2D::GetCustomVertexShader()->id() == vs.id());
			CHECK(Graphics2D::GetCustomPixelShader()->id() == ps.id());
		}
	}
	CHECK(Graphics2D::GetCustomVertexShader() == oldVS);
	CHECK(Graphics2D::GetCustomPixelShader() == oldPS);
}

TEST_CASE("ConstantBuffer.scopes_restore_and_move")
{
	STATIC_REQUIRE(std::is_nothrow_move_constructible_v<ScopedPSConstantBuffer2D>);
	STATIC_REQUIRE_FALSE(std::is_copy_constructible_v<ScopedPSConstantBuffer2D>);
	const ConstantBufferSceneScope scope;
	const PixelShader ps = LoadConstantPS(U"PS_TintShape");
	const VertexShader vs = HLSL{ U"example/shader/hlsl/constant_buffer.hlsl", U"VS_Offset" }
		| MSL{ U"example/shader/msl/constant_buffer.metal", U"VS_Offset" };
	REQUIRE(ps);
	REQUIRE(vs);
	REQUIRE(System::Update());
	const auto reference = CaptureConstants([]
	{
		Rect{ 30, 20, 30, 30 }.draw(Palette::Red);
		Rect{ 90, 20, 30, 30 }.draw(Palette::Lime);
		Rect{ 130, 20, 30, 30 }.draw(Palette::Lime);
		Rect{ 180, 20, 30, 30 }.draw(Palette::Blue);
		Rect{ 230, 20, 30, 30 }.draw(Palette::Red);
	});
	const auto actual = CaptureConstants([&]
	{
		ConstantBuffer<Parameters> cb{ Parameters{ Float4{ 10, 0, 0, 0 } } };
		const ScopedCustomShader2D shader{ vs, ps };
		const ScopedVSConstantBuffer2D offset{ 2, cb };
		cb->value = Float4{ 1, 0, 0, 1 };
		const ScopedPSConstantBuffer2D tint{ 2, cb };
		{
			const ScopedVSConstantBuffer2D inactiveVS;
			ScopedPSConstantBuffer2D inactivePS;
			const ScopedPSConstantBuffer2D movedInactive{ std::move(inactivePS) };
		}
		Rect{ 20, 20, 30, 30 }.draw();
		{
			std::optional<ScopedPSConstantBuffer2D> moved;
			{
				cb->value = Float4{ 0, 1, 0, 1 };
				ScopedPSConstantBuffer2D inner{ 2, cb };
				moved.emplace(std::move(inner));
			}
			{
				cb->value = Float4{ 20, 0, 0, 0 };
				const ScopedVSConstantBuffer2D innerOffset{ 2, cb };
				Rect{ 70, 20, 30, 30 }.draw();
			}
			Graphics2D::Flush();
			Rect{ 120, 20, 30, 30 }.draw();
			{
				cb->value = Float4{ 0, 0, 1, 1 };
				const ScopedPSConstantBuffer2D blue{ 2, cb };
				Rect{ 170, 20, 30, 30 }.draw();
				Graphics2D::Flush();
			}
			moved.reset();
			Graphics2D::Flush();
		}
		Rect{ 220, 20, 30, 30 }.draw();
	});
	CheckImages(actual, reference);
	// Both outer scopes restore the originally unset slots, including after a flush.
	for (const ShaderStage stage : { ShaderStage::Vertex, ShaderStage::Pixel })
	{
		const uint32 previous = SIV3D_ENGINE(Renderer2D)->beginConstantBufferScope(stage, 2, nullptr, 0);
		CHECK(previous == 0);
		SIV3D_ENGINE(Renderer2D)->endConstantBufferScope(stage, 2, previous);
	}
	Graphics2D::Flush();
}

TEST_CASE("ConstantBuffer.scope_spans_frames_and_restores_snapshot")
{
	const ConstantBufferSceneScope scope;
	const PixelShader ps = LoadConstantPS(U"PS_TintShape");
	REQUIRE(ps);
	REQUIRE(System::Update());
	const auto red = CaptureConstants([] { Rect{ 20, 20, 30, 30 }.draw(Palette::Red); });
	const auto green = CaptureConstants([] { Rect{ 20, 20, 30, 30 }.draw(Palette::Lime); });
	ConstantBuffer<Parameters> cb{ Parameters{ Float4{ 1, 0, 0, 1 } } };
	const ScopedCustomShader2D shader{ ps };
	const ScopedPSConstantBuffer2D outer{ 2, cb };
	{
		cb->value = Float4{ 0, 1, 0, 1 };
		const ScopedPSConstantBuffer2D inner{ 2, cb };
		cb->value = Float4{ 0, 0, 1, 1 };
		for (int32 frame = 0; frame < 4; ++frame)
		{
			CheckImages(CaptureConstants([] { Rect{ 20, 20, 30, 30 }.draw(); }), green);
		}
	}
	CheckImages(CaptureConstants([] { Rect{ 20, 20, 30, 30 }.draw(); }), red);
}

# if SIV3D_PLATFORM(WINDOWS) || SIV3D_PLATFORM(MACOS)

TEST_CASE("ConstantBuffer.commands_repeated_scopes")
{
	for (const ShaderStage stage : { ShaderStage::Vertex, ShaderStage::Pixel })
	{
		for (const bool bound : { false, true })
		{
			ConstantBufferCommandManager manager;
			const Parameters outer{ Float4{ -1, 0, 0, 0 } };
			if (bound) { manager.pushConstantBuffer(stage, 2, &outer, sizeof(outer)); }
			manager.flush();
			const size_t firstCommand = manager.getCommands().size();
			for (int32 i = 0; i < 100; ++i)
			{
				const Parameters value{ Float4{ static_cast<float>(i), 0, 0, 0 } };
				const uint32 previous = manager.beginConstantBufferScope(stage, 2, &value, sizeof(value));
				manager.pushDraw(6);
				manager.endConstantBufferScope(stage, 2, previous);
			}
			manager.flush();

			uint32 updates = 0, restores = 0, draws = 0;
			float current = -1;
			for (size_t i = firstCommand; i < manager.getCommands().size(); ++i)
			{
				const auto& command = manager.getCommands()[i];
				if (command.type == ConstantBufferCommandType::SetConstantBuffer)
				{
					const auto& buffers = manager.getConstantBuffers();
					const auto& cb = buffers.get(command.index);
					REQUIRE(cb.stage == stage);
					REQUIRE(cb.slot == 2);
					if (cb.size)
					{
						Parameters value;
						std::memcpy(&value, buffers.data(cb), sizeof(value));
						current = value.value.x;
					}
					else { current = -1; }
					if (current < 0) { ++restores; }
					else { ++updates; }
				}
				else if (command.type == ConstantBufferCommandType::Draw)
				{
					CHECK(current == static_cast<float>(draws));
					CHECK(manager.getDraw(command.index).indexCount == 6);
					++draws;
				}
			}
			CHECK(draws == 100);
			CHECK(updates == 100);
			// Only the final restoration is needed; none belongs between iterations.
			CHECK(restores == 1);
		}
	}
}

TEST_CASE("ConstantBuffer.commands_gradient_ramp")
{
	using Type = ConstantBufferCommandType;
	ConstantBufferCommandManager manager;
	const auto& buffers = manager.getConstantBuffers();
	const auto& commands = manager.getCommands();
	const Array<Float4> red{ Float4{ 0, 1, 1, 0 }, Float4{ 1, 0, 0, 1 } };
	const Array<Float4> green{ Float4{ 0, 1, 1, 0 }, Float4{ 0, 1, 0, 1 } };
	auto ramp = std::make_shared<const Array<Float4>>(red);
	const auto draw = [&](const auto& data)
	{
		const uint32 previous = manager.beginGradientRamp(data);
		manager.pushDraw(6);
		manager.endGradientRamp(previous);
	};
	const auto checkRamp = [&](const uint32 index, const Array<Float4>& expected)
	{
		const auto& cb = buffers.get(index);
		CHECK(cb.stage == ShaderStage::Pixel);
		CHECK(cb.slot == 2);
		REQUIRE(cb.size == expected.size_bytes());
		CHECK(std::memcmp(buffers.data(cb), expected.data(), cb.size) == 0);
	};

	SECTION("Copies share one draw and restore the outer user slot")
	{
		const size_t first = commands.size();
		const Float4 outer{ 0, 0, 1, 1 };
		const uint32 previous = manager.beginConstantBufferScope(ShaderStage::Pixel, 2, &outer, sizeof(outer));
		manager.pushDraw(3);
		const auto copy = ramp;
		draw(ramp);
		const uint32 unused = manager.beginConstantBufferScope(ShaderStage::Pixel, 2, nullptr, 0);
		manager.endConstantBufferScope(ShaderStage::Pixel, 2, unused);
		for (int32 i = 0; i < 99; ++i) { draw(copy); }
		manager.pushDraw(9);
		draw(ramp);
		manager.endConstantBufferScope(ShaderStage::Pixel, 2, previous);
		manager.flush();

		constexpr std::array counts{ 3u, 600u, 9u, 6u };
		REQUIRE(commands.size() == (first + 2 * counts.size() + 1));
		REQUIRE(buffers.size() == 5);
		for (size_t i = 0; i < counts.size(); ++i)
		{
			const auto& binding = commands[first + 2 * i];
			const auto& batch = commands[first + 2 * i + 1];
			REQUIRE(binding.type == Type::SetConstantBuffer);
			CHECK(binding.index == i);
			REQUIRE(batch.type == Type::Draw);
			CHECK(manager.getDraw(batch.index).indexCount == counts[i]);
		}
		CHECK(buffers.get(0).size == sizeof(outer));
		checkRamp(1, red);
		CHECK(buffers.get(2).snapshot == buffers.get(0).snapshot);
		CHECK(buffers.get(3).snapshot == buffers.get(1).snapshot);
		CHECK(buffers.get(4).snapshot == 0);
	}

	SECTION("Reassignment preserves draw order and reset releases the last ramp")
	{
		const std::weak_ptr<const Array<Float4>> original = ramp;
		{
			const auto copy = ramp;
			draw(ramp);
			ramp = std::make_shared<const Array<Float4>>(green);
			draw(ramp);
			draw(copy);
		}
		CHECK_FALSE(original.expired());
		manager.flush();
		REQUIRE(buffers.size() == 4);
		checkRamp(0, red);
		checkRamp(1, green);
		checkRamp(2, red);
		CHECK(buffers.get(3).snapshot == 0);

		manager.reset();
		CHECK(original.expired());
		CHECK(buffers.size() == 0);
		draw(ramp);
		manager.flush();
		REQUIRE(buffers.size() == 2);
		checkRamp(0, green);
		CHECK(buffers.get(1).snapshot == 0);
	}
}

TEST_CASE("ConstantBuffer.commands_empty_scopes_preserve_batch")
{
	for (const ShaderStage stage : { ShaderStage::Vertex, ShaderStage::Pixel })
	{
		for (const bool bound : { false, true })
		{
			ConstantBufferCommandManager manager;
			const Parameters outer{ Float4{ 1, 0, 0, 1 } }, inner{ Float4{ 0, 1, 0, 1 } };
			if (bound) { manager.pushConstantBuffer(stage, 2, &outer, sizeof(outer)); }
			manager.pushDraw(6);
			for (int32 i = 0; i < 100; ++i)
			{
				const uint32 previous = manager.beginConstantBufferScope(stage, 2, &inner, sizeof(inner));
				manager.endConstantBufferScope(stage, 2, previous);
				manager.pushDraw(6);
			}
			manager.flush();
			uint32 draws = 0;
			for (const auto& command : manager.getCommands())
			{
				if (command.type == ConstantBufferCommandType::Draw)
				{
					++draws;
					CHECK(manager.getDraw(command.index).indexCount == 606);
				}
			}
			CHECK(draws == 1);
			CHECK(manager.getConstantBuffers().size() == (bound ? 1 : 0));
		}
	}
}

TEST_CASE("ConstantBuffer.commands_resource_boundaries_and_restore")
{
	using Type = ConstantBufferCommandType;
	ConstantBufferCommandManager manager;
	const auto& commands = manager.getCommands();
	const size_t first = commands.size();
	const Texture texture{ Image{ 2, 2, Palette::White } };
	REQUIRE(texture);
	const Float4 red{ 1, 0, 0, 1 }, green{ 0, 1, 0, 1 };
	std::array<Float4, 4> data{ red };
	manager.pushConstantBuffer(ShaderStage::Pixel, 2, data.data(), sizeof(Float4), sizeof(data));
	manager.pushDraw(3);

	// Cancelling a scope must leave the pending texture change intact.
	manager.pushPSTexture(0, texture);
	data[0] = green;
	const uint32 unused = manager.beginConstantBufferScope(ShaderStage::Pixel, 2, data.data(), sizeof(Float4));
	manager.endConstantBufferScope(ShaderStage::Pixel, 2, unused);
	manager.pushDraw(6);

	const uint32 previous = manager.beginConstantBufferScope(ShaderStage::Pixel, 2, data.data(), sizeof(Float4));
	data[0] = Float4{}; // Both draws must use their saved values.
	manager.pushPSTextureUnbind(0);
	manager.pushEnginePS(PixelShader::IDType{ 1 });
	manager.pushProceduralDraw(9);
	manager.endConstantBufferScope(ShaderStage::Pixel, 2, previous);
	manager.pushDraw(12);
	manager.flush();

	constexpr std::array expected{ Type::SetConstantBuffer, Type::Draw, Type::PSTexture0, Type::Draw,
		Type::SetPS, Type::PSTexture0, Type::SetConstantBuffer, Type::DrawProcedural, Type::SetConstantBuffer, Type::Draw };
	REQUIRE(commands.size() == (first + expected.size()));
	for (size_t i = 0; i < expected.size(); ++i)
	{
		CAPTURE(i);
		REQUIRE(commands[first + i].type == expected[i]);
	}
	const auto index = [&](size_t i) { return commands[first + i].index; };
	const auto& buffers = manager.getConstantBuffers();
	REQUIRE(buffers.size() == 3);
	const auto checkBuffer = [&](const size_t i, const Float4& color, const size_t capacity)
	{
		CAPTURE(i);
		REQUIRE(index(i) < buffers.size());
		const auto& cb = buffers.get(index(i));
		CHECK(cb.stage == ShaderStage::Pixel);
		CHECK(cb.slot == 2);
		REQUIRE(cb.size == sizeof(Float4));
		CHECK(cb.capacity == capacity);
		Float4 value;
		std::memcpy(&value, buffers.data(cb), sizeof(value));
		CHECK(value == color);
	};
	checkBuffer(0, red, sizeof(data));
	CHECK(manager.getDraw(index(1)).indexCount == 3);
	CHECK(manager.getPSTexture(0, index(2)) == texture.id());
	CHECK(manager.getDraw(index(3)).indexCount == 6);
	CHECK(manager.getPS(index(4)) == PixelShader::IDType{ 1 });
	CHECK(manager.getPSTexture(0, index(5)) == Texture::IDType::Invalid());
	checkBuffer(6, green, sizeof(Float4));
	CHECK(manager.getProceduralDraw(index(7)) == 9);
	checkBuffer(8, red, sizeof(data));
	CHECK(manager.getDraw(index(9)).indexCount == 12);
}

TEST_CASE("ConstantBuffer.commands_independent_pending_slots_and_reset")
{
	ConstantBufferCommandManager manager;
	const Parameters red{ Float4{ 1, 0, 0, 1 } }, green{ Float4{ 0, 1, 0, 1 } };
	manager.pushConstantBuffer(ShaderStage::Vertex, 2, &red, sizeof(red));
	manager.pushConstantBuffer(ShaderStage::Pixel, 2, &red, sizeof(red));
	manager.pushConstantBuffer(ShaderStage::Pixel, 13, &red, sizeof(red));
	manager.pushDraw(6);
	// Cancelling one slot's change must leave other pending slots intact.
	const uint32 previous = manager.beginConstantBufferScope(ShaderStage::Vertex, 2, &green, sizeof(green));
	manager.pushConstantBuffer(ShaderStage::Pixel, 13, &green, sizeof(green));
	manager.endConstantBufferScope(ShaderStage::Vertex, 2, previous);
	manager.pushDraw(6);
	manager.pushConstantBuffer(ShaderStage::Pixel, 2, nullptr, 0);
	manager.pushDraw(6);
	manager.flush();

	std::array<std::array<Float4, Graphics::ConstantBufferSlotCount>, 2> values{};
	uint32 draws = 0, clears = 0;
	for (const auto& command : manager.getCommands())
	{
		if (command.type == ConstantBufferCommandType::SetConstantBuffer)
		{
			const auto& buffers = manager.getConstantBuffers();
			const auto& cb = buffers.get(command.index);
			Parameters value{};
			if (cb.size) { std::memcpy(&value, buffers.data(cb), sizeof(value)); }
			else { ++clears; }
			values[FromEnum(cb.stage)][cb.slot] = value.value;
		}
		else if (command.type == ConstantBufferCommandType::Draw)
		{
			CHECK(values[FromEnum(ShaderStage::Vertex)][2] == red.value);
			CHECK(values[FromEnum(ShaderStage::Pixel)][2] == ((draws < 2) ? red.value : Float4{}));
			CHECK(values[FromEnum(ShaderStage::Pixel)][13] == ((draws == 0) ? red.value : green.value));
			++draws;
		}
	}
	CHECK(draws == 3);
	CHECK(clears == 1);
	CHECK(manager.getConstantBuffers().size() == 5);

	// An explicit command flush commits a reset even without a following draw.
	manager.pushConstantBuffer(ShaderStage::Vertex, 2, nullptr, 0);
	manager.flush();
	CHECK(manager.getConstantBuffers().size() == 6);
	CHECK(manager.getConstantBuffers().get(5).size == 0);
	manager.reset();
	// Only PS slot 13 is still bound after the execution boundary.
	REQUIRE(manager.getConstantBuffers().size() == 1);
	CHECK(manager.getConstantBuffers().get(0).stage == ShaderStage::Pixel);
	CHECK(manager.getConstantBuffers().get(0).slot == 13);
	manager.pushDraw(6);
	manager.flush();
	CHECK(manager.getConstantBuffers().size() == 1);
}

# endif

TEST_CASE("ConstantBuffer.repeated_scopes_render_snapshots")
{
	const ConstantBufferSceneScope scope;
	const PixelShader ps = LoadConstantPS(U"PS_TintShape");
	const VertexShader vs = HLSL{ U"example/shader/hlsl/constant_buffer.hlsl", U"VS_Offset" }
		| MSL{ U"example/shader/msl/constant_buffer.metal", U"VS_Offset" };
	REQUIRE(vs);
	REQUIRE(ps);
	REQUIRE(System::Update());
	const auto reference = CaptureConstants([]
	{
		for (int32 i = 0; i < 24; ++i)
		{
			Rect{ (20 + i % 8 * 30 + i % 3), (20 + i / 8 * 30), 20, 20 }.draw((i % 2) ? Palette::Lime : Palette::Red);
		}
		Rect{ 20, 130, 20, 20 }.draw(Palette::Blue);
	});
	ConstantBuffer<Parameters> cb;
	for (int32 frame = 0; frame < 4; ++frame)
	{
		const auto actual = CaptureConstants([&]
		{
			for (int32 i = 0; i < 24; ++i)
			{
				const ScopedCustomShader2D shader{ vs, ps };
				cb->value = Float4{ static_cast<float>(i % 3), 0, 0, 0 };
				const ScopedVSConstantBuffer2D vsConstants{ 2, cb };
				cb->value = ((i % 2) ? Float4{ 0, 1, 0, 1 } : Float4{ 1, 0, 0, 1 });
				const ScopedPSConstantBuffer2D psConstants{ 2, cb };
				cb->value = Float4{ 0, 0, 1, 1 }; // Updating the source alone must not affect either snapshot.
				Rect{ (20 + i % 8 * 30), (20 + i / 8 * 30), 20, 20 }.draw();
			}
			Rect{ 20, 130, 20, 20 }.draw(Palette::Blue);
		});
		CheckImages(actual, reference);
	}
}

# if SIV3D_PLATFORM(WINDOWS)

namespace
{
	// A timestamp interval measures the GPU timeline, including any gaps in command delivery.
	struct ConstantBufferTimer
	{
		ID3D11DeviceContext* context;
		ComPtr<ID3D11Query> disjoint, first, last;

		explicit ConstantBufferTimer(const D3D11Device& device)
			: context{ device.getContext() }
		{
			const D3D11_QUERY_DESC frequency{ D3D11_QUERY_TIMESTAMP_DISJOINT, 0 };
			const D3D11_QUERY_DESC timestamp{ D3D11_QUERY_TIMESTAMP, 0 };
			REQUIRE(SUCCEEDED(device.getDevice()->CreateQuery(&frequency, &disjoint)));
			REQUIRE(SUCCEEDED(device.getDevice()->CreateQuery(&timestamp, &first)));
			REQUIRE(SUCCEEDED(device.getDevice()->CreateQuery(&timestamp, &last)));
		}

		void begin() const
		{
			context->Begin(disjoint.Get());
			context->End(first.Get());
		}

		Optional<double> finish() const
		{
			context->End(last.Get());
			context->End(disjoint.Get());
			context->Flush();

			const int64 deadline = (Time::GetMillisec() + 5000);
			const auto read = [&](ID3D11Query* query, auto& result)
			{
				for (;;)
				{
					const HRESULT hr = context->GetData(query, &result, sizeof(result), D3D11_ASYNC_GETDATA_DONOTFLUSH);
					if (hr == S_OK) { return; }
					REQUIRE(hr == S_FALSE);
					if (Time::GetMillisec() >= deadline) { FAIL("Timed out reading D3D11 timestamps"); }
					System::Sleep(1);
				}
			};

			D3D11_QUERY_DATA_TIMESTAMP_DISJOINT frequency{};
			read(disjoint.Get(), frequency);
			if (frequency.Disjoint) { return none; }
			REQUIRE(frequency.Frequency != 0);
			UINT64 a = 0, b = 0;
			read(first.Get(), a);
			read(last.Get(), b);
			REQUIRE(b >= a);
			return (double(b - a) * 1e6 / double(frequency.Frequency));
		}
	};

	struct ConstantBufferTimings
	{
		Array<double> record, replay, total, gpu;

		void measure(const ConstantBufferTimer& timer, const bool collect, auto&& draw)
		{
			const auto start = Time::GetNanosec();
			draw();
			const int64 recording = (Time::GetNanosec() - start);
			timer.begin();
			const auto submitted = Time::GetNanosec();
			Graphics2D::Flush();
			const int64 execution = (Time::GetNanosec() - submitted);
			const auto interval = timer.finish();
			if (collect)
			{
				record << (recording * 0.001);
				replay << (execution * 0.001);
				total << ((recording + execution) * 0.001);
				if (interval) { gpu << *interval; }
			}
		}

		void print()
		{
			REQUIRE_FALSE(gpu.empty());
			const size_t mid = (total.size() / 2);
			std::cout << " record_us=" << record.sort()[mid] << " replay_us=" << replay.sort()[mid]
				<< " total_us=" << total.sort()[mid] << " gpu_us=" << gpu.sort()[gpu.size() / 2]
				<< " gpu_samples=" << gpu.size() << '\n';
		}
	};

	void PrintConstantBufferAdapter(const D3D11Device& device)
	{
		ComPtr<IDXGIAdapter> adapter;
		REQUIRE(SUCCEEDED(device.getDXGIDevice1()->GetAdapter(&adapter)));
		DXGI_ADAPTER_DESC desc{};
		REQUIRE(SUCCEEDED(adapter->GetDesc(&desc)));
		std::cout << "D3D11 adapter=" << Unicode::ToUTF8(Unicode::FromWstring(desc.Description))
			<< " featureLevel=0x" << std::hex << device.getDevice()->GetFeatureLevel() << std::dec << '\n';
	}

	// Procedural draws never merge. Only the number of PS snapshots changes.
	void RecordConstantBufferDraws(auto& cb, const uint32 count, const bool changing)
	{
		if (changing)
		{
			for (uint32 i = 0; i < count; ++i)
			{
				(*cb)[0] = (i % 2) ? Float4{ 0, 1, 0, 1 } : Float4{ 1, 0, 0, 1 };
				const ScopedPSConstantBuffer2D constants{ 2, cb };
				Graphics2D::DrawTriangles(1);
			}
		}
		else
		{
			(*cb)[0] = Float4{ 1, 0, 0, 1 };
			const ScopedPSConstantBuffer2D constants{ 2, cb };
			for (uint32 i = 0; i < count; ++i) { Graphics2D::DrawTriangles(1); }
		}
	}
}

TEST_CASE("ConstantBuffer.D3D11.submission_benchmark", "[.benchmark]")
{
	const auto& device = Test::RequireD3D11Renderer()->getDevice();
	const ConstantBufferTimer timer{ device };
	const ConstantBufferSceneScope state;
	const bool vsync = Graphics::IsVSyncEnabled();
	const ScopeExit restore{ [=] { Graphics::SetVSyncEnabled(vsync); } };
	Graphics::SetVSyncEnabled(false);
	const std::string source = R"(
cbuffer Tint : register(b2) { float4 color; }
float4 VS(uint id : SV_VertexID) : SV_POSITION
{
    return float4(id == 2 ? 3.0 : -1.0, id == 1 ? 3.0 : -1.0, 0, 1);
}
float4 PS() : SV_TARGET { return color; }
)";
	const VertexShader vs = VertexShader::HLSL(source, U"VS");
	const PixelShader ps = PixelShader::HLSL(source, U"PS");
	REQUIRE(vs);
	REQUIRE(ps);
	const ScopedCustomShader2D shader{ vs, ps };
	const ScopedScissorRect2D scissor{ none };
	const ScopedRenderStates2D states{ BlendState::Opaque, RasterizerState::Default2D };
	const RenderTexture output{ Size{ 1, 1 } };
	REQUIRE(output);
	REQUIRE(System::Update());

	PrintConstantBufferAdapter(device);

	const auto measure = [&](auto& cb, const size_t active)
	{
		cb.setActiveSize(active);
		for (const uint32 count : { 16u, 256u, 4096u })
		{
			ConstantBufferTimings samples[2];
			constexpr int32 Warmup = 4, Samples = 15;
			for (int32 round = -Warmup; round < Samples; ++round)
			{
				for (const bool changing : { (round % 2 != 0), (round % 2 == 0) })
				{
					CAPTURE(cb.size(), active, count, round, changing);
					if (round == -1) { output.clear(Palette::Black); }
					{
						const ScopedRenderTarget2D target{ output };
						samples[changing].measure(timer, (round >= 0), [&]
						{
							RecordConstantBufferDraws(cb, count, changing);
						});
					}
					if (round == -1)
					{
						Image pixels;
						REQUIRE(output.readAsImage(pixels));
						CHECK(pixels[0][0] == (changing ? Palette::Lime : Palette::Red));
					}
					REQUIRE(System::Update());
					const auto metrics = Profiler::GetFrameMetrics();
					REQUIRE(metrics.drawCalls == count);
					REQUIRE(metrics.triangleCount == count);
				}
			}
			for (const bool changing : { false, true })
			{
				const uint32 updates = (changing ? count : 1);
				std::cout << "D3D11 CB capacity=" << cb.size() << " active=" << active
					<< " draws=" << count << " updates=" << updates << " payload=" << (updates * active);
				samples[changing].print();
			}
		}
	};
	// Keep the workload order stable for comparisons with the original per-slot uploads.
	ConstantBuffer<std::array<Float4, 1>> smallCB;
	ConstantBuffer<std::array<Float4, 256>> mediumCB;
	ConstantBuffer<std::array<Float4, 4096>> largeCB;
	measure(smallCB, 16);
	measure(mediumCB, 16);
	measure(mediumCB, 4096);
	measure(largeCB, 16);
}

TEST_CASE("ConstantBuffer.D3D11.standard_benchmark", "[.benchmark]")
{
	const auto& device = Test::RequireD3D11Renderer()->getDevice();
	const ConstantBufferTimer timer{ device };
	const ConstantBufferSceneScope state;
	const bool vsync = Graphics::IsVSyncEnabled();
	const ScopeExit restore{ [=] { Graphics::SetVSyncEnabled(vsync); } };
	Graphics::SetVSyncEnabled(false);
	const ScopedRenderStates2D states{ BlendState::Opaque, RasterizerState::Default2D };
	const RenderTexture output{ Size{ 2, 1 } };
	REQUIRE(output);
	REQUIRE(System::Update());
	PrintConstantBufferAdapter(device);

	// Both patterns use the same shader. A zero radius makes the PS b1 background observable.
	const PatternParameters yellow = Pattern::PolkaDot{ .background = Palette::Yellow, .radiusScale = 0 };
	const PatternParameters cyan = Pattern::PolkaDot{ .background = Palette::Cyan, .radiusScale = 0 };
	struct Workload
	{
		const char* name;
		bool batched = false;
		bool translate = false;
		bool add = false;
		bool multiply = false;
		bool pattern = false;
		uint32 group = 1;
		Color last = Palette::Yellow;
	};
	constexpr Workload workloads[] = {
		{ .name = "batched", .batched = true },
		{ .name = "fixed" },
		{ .name = "translate", .translate = true },
		{ .name = "add", .add = true, .last = Palette::White },
		{ .name = "multiply", .multiply = true, .last = Palette::Red },
		{ .name = "pattern", .pattern = true, .last = Palette::Cyan },
		{ .name = "mixed8", .translate = true, .add = true, .multiply = true, .pattern = true, .group = 8, .last = Palette::Blue },
		{ .name = "mixed", .translate = true, .add = true, .multiply = true, .pattern = true, .last = Palette::Blue },
	};

	for (const uint32 count : { 16u, 256u, 4096u })
	{
		ConstantBufferTimings samples[std::size(workloads)];
		constexpr int32 Warmup = 4, Samples = 15;
		for (int32 round = -Warmup; round < Samples; ++round)
		{
			// Rotate the starting workload across rounds.
			for (size_t i = 0; i < std::size(workloads); ++i)
			{
				const size_t index = ((i + static_cast<size_t>(round + Warmup)) % std::size(workloads));
				const auto& work = workloads[index];
				CAPTURE(work.name, count, round);
				if (round == -1) { output.clear(Palette::Black); }
				{
					const ScopedRenderTarget2D target{ output };
					samples[index].measure(timer, (round >= 0), [&]
					{
						for (uint32 j = 0; j < count; ++j)
						{
							// Both widths cover the entire target. Alternating them keeps the native draw count fixed.
							const ScopedScissorRect2D clip{ ((not work.batched && (j % 2)) ? 3 : 2), 1 };
							const bool change = ((j / work.group) % 2 != 0);
							const float x = ((change && work.translate) ? 1.0f : 0.0f);
							const Transformer2D transform{ Mat3x2::Translate(x, 0.0f), Transformer2D::Target::SetLocal };
							const ScopedColorAdd2D add{ ((change && work.add) ? Palette::Blue : Palette::Black),
								ScopedColorAdd2D::Target::Set };
							const ScopedColorMul2D mul{ ((change && work.multiply) ? Palette::Red : Palette::White),
								ScopedColorMul2D::Target::Set };
							Rect{ 0, 0, 1, 1 }.draw((change && work.pattern) ? cyan : yellow);
						}
					});
				}
				if (round == -1)
				{
					Image pixels;
					REQUIRE(output.readAsImage(pixels));
					CHECK(pixels[0][0] == (work.translate ? Palette::Yellow : work.last));
					CHECK(pixels[0][1] == (work.translate ? work.last : Palette::Black));
				}
				REQUIRE(System::Update());
				const auto metrics = Profiler::GetFrameMetrics();
				REQUIRE(metrics.drawCalls == (work.batched ? 1u : count));
				REQUIRE(metrics.triangleCount == (2 * count));
			}
		}

		for (size_t i = 0; i < std::size(workloads); ++i)
		{
			const auto& work = workloads[i];
			std::cout << "D3D11 standard mode=" << work.name << " rects=" << count
				<< " draws=" << (work.batched ? 1u : count);
			samples[i].print();
		}
	}
}

namespace
{
	struct D3D11ConstantBufferBindings
	{
		std::array<ID3D11Buffer*, Graphics::ConstantBufferSlotCount> vs{}, ps{};
		std::array<UINT, Graphics::ConstantBufferSlotCount> vsFirst{}, vsCount{}, psFirst{}, psCount{};

		explicit D3D11ConstantBufferBindings(ID3D11DeviceContext1* context)
		{
			context->VSGetConstantBuffers1(0, Graphics::ConstantBufferSlotCount, vs.data(), vsFirst.data(), vsCount.data());
			context->PSGetConstantBuffers1(0, Graphics::ConstantBufferSlotCount, ps.data(), psFirst.data(), psCount.data());
		}

		~D3D11ConstantBufferBindings()
		{
			for (auto* buffer : vs) { if (buffer) { buffer->Release(); } }
			for (auto* buffer : ps) { if (buffer) { buffer->Release(); } }
		}

		D3D11ConstantBufferBindings(const D3D11ConstantBufferBindings&) = delete;
		D3D11ConstantBufferBindings& operator =(const D3D11ConstantBufferBindings&) = delete;

		void restore(ID3D11DeviceContext1* context) const
		{
			for (UINT slot = 0; slot < Graphics::ConstantBufferSlotCount; ++slot)
			{
				context->VSSetConstantBuffers1(slot, 1, &vs[slot],
					(vsCount[slot] ? &vsFirst[slot] : nullptr), (vsCount[slot] ? &vsCount[slot] : nullptr));
				context->PSSetConstantBuffers1(slot, 1, &ps[slot],
					(psCount[slot] ? &psFirst[slot] : nullptr), (psCount[slot] ? &psCount[slot] : nullptr));
			}
		}
	};
}

TEST_CASE("ConstantBuffer.D3D11.page_boundaries_and_nested_ranges")
{
	auto* context = Test::RequireD3D11Renderer()->getDevice().getContext();
	const ConstantBufferSceneScope scope;
	REQUIRE(System::Update());
	const auto [vs, ps] = ActiveSizeShaders();
	REQUIRE(vs);
	REQUIRE(ps);
	const ScopedCustomShader2D shaders{ vs, ps };
	const ScopedScissorRect2D scissor{ none };
	const ScopedRenderStates2D states{ BlendState::Opaque, RasterizerState::Default2D };

	// The outer ranges and the first four inner ranges occupy 2048 B after 256 B alignment.
	// Fill that page exactly, then force a page change with a whole 64 KiB range.
	constexpr std::array<size_t, 8> Sizes{ 16, 240, 256, 272, (65536 - 2048), 256, 65536, 16 };
	constexpr int32 Width = (static_cast<int32>(Sizes.size()) + 2);
	const RenderTexture output{ Size{ Width, 1 }, Palette::Black };
	REQUIRE(output);
	const ScopedRenderTarget2D target{ output };
	ConstantBuffer<std::array<Float4, 4096>> cb;
	const auto set = [&](const size_t bytes, const Float4& value)
	{
		cb.setActiveSize(bytes);
		const size_t last = (bytes / sizeof(Float4) - 1);
		(*cb)[0] = Float4{ static_cast<float>(last), 0, 0, 0 };
		(*cb)[last] = value;
	};
	const auto draw = [](const int32 x)
	{
		const ScopedViewport2D viewport{ Rect{ x, 0, 1, 1 } };
		Graphics2D::DrawTriangles(1);
	};

	// The shader averages the two last active vectors. Keep VS red live throughout PS page changes.
	set(272, Float4{ 2, 0, 0, 1 });
	const ScopedVSConstantBuffer2D outerVS{ 2, cb };
	set(16, Float4{ 0, 0, 2, 1 });
	const ScopedPSConstantBuffer2D outerPS{ 3, cb };
	draw(0);
	for (size_t i = 0; i < Sizes.size(); ++i)
	{
		set(Sizes[i], Float4{ 0, static_cast<float>((i + 1) * 48) / 255.0f, 0, 1 });
		const ScopedPSConstantBuffer2D inner{ 3, cb };
		draw(static_cast<int32>(i + 1));
	}
	draw(Width - 1);
	Graphics2D::Flush();
	const D3D11ConstantBufferBindings restored{ context };
	CHECK(restored.vsCount[2] == 32);
	CHECK(restored.psFirst[3] != 0);
	CHECK(restored.psCount[3] == 16);

	Image actual;
	REQUIRE(output.readAsImage(actual));
	CHECK(actual[0][0] == Palette::Magenta);
	for (size_t i = 0; i < Sizes.size(); ++i)
	{
		CAPTURE(i, Sizes[i]);
		CHECK(actual[0][i + 1] == Color{ 255, ((i + 1) * 24), 0 });
	}
	CHECK(actual[0][Width - 1] == Palette::Magenta);
}

TEST_CASE("ConstantBuffer.D3D11.standard_pages_and_custom_scopes")
{
	auto* context = Test::RequireD3D11Renderer()->getDevice().getContext();
	const ConstantBufferSceneScope scope;
	REQUIRE(System::Update());
	const VertexShader vs = HLSL{ U"example/shader/hlsl/constant_buffer.hlsl", U"VS_Offset" };
	const VertexShader triangle = VertexShader::HLSL(std::string{ R"(
cbuffer Transform : register(b0) { row_major float3x4 transform; }
float4 VS(uint id : SV_VertexID) : SV_POSITION
{
    return mul(float3(id == 1 ? 1.25 : 0, id == 2 ? 1.25 : 0, 1), transform);
}
)" }, U"VS");
	const PixelShader ps = PixelShader::HLSL(std::string{ R"(
cbuffer ColorState : register(b0) { float4 patternMul; float4 colorAdd; }
cbuffer PatternState : register(b1) { float4 uv[2]; float4 background; }
cbuffer Tint : register(b2) { float4 tint; }
float4 PS() : SV_TARGET { return float4(background.r, colorAdd.g, tint.b, 1); }
)" }, U"PS");
	REQUIRE(vs);
	REQUIRE(triangle);
	REQUIRE(ps);
	const ScopedCustomShader2D shaders{ vs, ps };
	const ScopedScissorRect2D scissor{ none };
	const ScopedRenderStates2D states{ BlendState::Opaque, RasterizerState::Default2D };
	constexpr int32 Width = 513; // More than two 64 KiB pages of 256-byte ranges.
	const RenderTexture output{ Size{ Width, 4 }, Color{ 0, 0 } };
	REQUIRE(output);
	const ScopedRenderTarget2D target{ output };
	const PatternParameters red = Pattern::PolkaDot{ .background = Palette::Red };
	const PatternParameters black = Pattern::PolkaDot{ .background = Palette::Black };
	ConstantBuffer<Parameters> cb;
	cb->value = Float4{ 1, 0, 0, 0 };
	const ScopedVSConstantBuffer2D offset{ 2, cb };
	cb->value = Float4{ 0, 0, 1, 1 };
	const ScopedPSConstantBuffer2D outer{ 2, cb };

	// VS b0 and b2 select the pixel. Its RGB channels read PS b1, b0 and b2 independently.
	for (int32 x = 0; x < Width; ++x)
	{
		const Transformer2D transform{ Mat3x2::Translate(static_cast<float>(x), 0.0f), Transformer2D::Target::SetLocal };
		const ScopedColorAdd2D add{ 0.0, ((x % 2) ? 1.0 : 0.0), 0.0 };
		cb->value = Float4{ 0, 0, ((x % 5) ? 1.0f : 0.0f), 1 };
		const ScopedPSConstantBuffer2D inner{ 2, cb };
		Rect{ -1, 0, 1, 1 }.draw((x % 3) ? red : black);
	}

	// Keep VS and pattern ranges live through page changes driven only by PS b0.
	for (int32 x = 0; x < Width; ++x)
	{
		const ScopedColorAdd2D add{ 0.0, ((x % 2) ? 0.0 : 1.0), 0.0 };
		Rect{ (x - 1), 1, 1, 1 }.draw(red);
	}

	// Alternate procedural and indexed draws. Each must cover just the first pixel of its viewport.
	for (int32 x = 0; x < Width; x += 3)
	{
		{
			const ScopedViewport2D viewport{ Rect{ x, 2, 1, 1 } };
			const ScopedCustomShader2D shader{ triangle };
			const ScopedColorAdd2D add{ 0.0, 1.0, 0.0 };
			Graphics2D::DrawTriangles(1);
		}
		const ScopedViewport2D viewport{ Rect{ (x + 1), 2, 2, 1 } };
		Rect{ -1, 0, 1, 1 }.draw(red);
	}
	Graphics2D::Flush();
	const D3D11ConstantBufferBindings restored{ context };
	CHECK(restored.vsCount[2] == 16);
	CHECK(restored.psCount[2] == 16);

	// A small flush must still see the outer scopes and the restored additive color.
	Rect{ -1, 3, Width, 1 }.draw(black);
	Image actual;
	REQUIRE(output.readAsImage(actual));
	for (int32 x = 0; x < Width; ++x)
	{
		CAPTURE(x);
		REQUIRE(actual[0][x] == Color{ ((x % 3) ? 255 : 0), ((x % 2) ? 255 : 0), ((x % 5) ? 255 : 0) });
		REQUIRE(actual[1][x] == ((x % 2) ? Palette::Magenta : Palette::White));
		constexpr Color viewportPixels[] = { Palette::White, Palette::Magenta, Color{ 0, 0 } };
		REQUIRE(actual[2][x] == viewportPixels[x % 3]);
		REQUIRE(actual[3][x] == Palette::Blue);
	}
}

TEST_CASE("ConstantBuffer.external_D3D11_bindings")
{
	auto* renderer = Test::RequireD3D11Renderer();
	const ConstantBufferSceneScope scope;
	const PixelShader ps = LoadConstantPS(U"PS_TintShape");
	const VertexShader vs = HLSL{ U"example/shader/hlsl/constant_buffer.hlsl", U"VS_Offset" };
	REQUIRE(vs);
	REQUIRE(ps);
	REQUIRE(System::Update());
	const auto reference = CaptureConstants([]
	{
		Rect{ 30, 20, 30, 30 }.draw(Palette::Red);
		Rect{ 80, 20, 30, 30 }.draw(Palette::Red);
		Rect{ 20, 80, 100, 50 }.draw(Pattern::PolkaDot{});
	});
	Graphics2D::Flush();
	auto* context = renderer->getDevice().getContext();
	const D3D11ConstantBufferBindings original{ context };
	const ScopeExit restoreNative{ [&] { original.restore(context); } };

	ConstantBuffer<std::array<Float4, 4096>> foreign;
	foreign->fill(Float4{ 17, 19, 23, 29 });
	REQUIRE(foreign._update_if_dirty());
	auto* native = dynamic_cast<ConstantBuffer_D3D11*>(foreign._base());
	REQUIRE(native);
	auto* foreignBuffer = native->getBuffer();
	REQUIRE(foreignBuffer);
	std::array<ID3D11Buffer*, Graphics::ConstantBufferSlotCount> foreignBindings;
	foreignBindings.fill(foreignBuffer);
	std::array<UINT, Graphics::ConstantBufferSlotCount> foreignFirst, foreignCount;
	foreignFirst.fill(32);
	foreignCount.fill(48);

	std::array<std::optional<ScopedVSConstantBuffer2D>, Graphics::ConstantBufferSlotCount> vsConstants;
	std::array<std::optional<ScopedPSConstantBuffer2D>, Graphics::ConstantBufferSlotCount> psConstants;
	{
		ConstantBuffer<Parameters> cb;
		for (uint32 slot = 2; slot < Graphics::ConstantBufferSlotCount; ++slot)
		{
			if (slot == 5) { continue; } // A slot that has never been set by this renderer.
			cb->value = Float4{ 10, 0, 0, 0 };
			vsConstants[slot].emplace(slot, cb);
			cb->value = Float4{ 1, 0, 0, 1 };
			psConstants[slot].emplace(slot, cb);
		}
	} // Only the renderer's snapshots remain.

	for (uint32 phase = 0; phase < 3; ++phase)
	{
		// Cover persistent scopes, ended scopes, and an entirely unset user range.
		for (uint32 slot = 2; slot < Graphics::ConstantBufferSlotCount; ++slot)
		{
			if ((phase == 2) || ((phase == 1) && (slot % 2)))
			{
				vsConstants[slot].reset();
				psConstants[slot].reset();
			}
		}
		Graphics2D::Flush();
		const D3D11ConstantBufferBindings expected{ context };
		REQUIRE(expected.vs[0]);
		REQUIRE(expected.ps[0]);
		REQUIRE(expected.ps[1]);
		CHECK(expected.vs[1] == nullptr);

		for (int32 frame = 0; frame < 3; ++frame)
		{
			for (int32 pass = 0; pass < 2; ++pass)
			{
				INFO("phase=" << phase << ", frame=" << frame << ", pass=" << pass);
				// Simulate another renderer without informing Renderer2D or its state tracker.
				const UINT* first = (pass ? foreignFirst.data() : nullptr);
				const UINT* count = (pass ? foreignCount.data() : nullptr);
				context->VSSetConstantBuffers1(0, Graphics::ConstantBufferSlotCount, foreignBindings.data(), first, count);
				context->PSSetConstantBuffers1(0, Graphics::ConstantBufferSlotCount, foreignBindings.data(), first, count);
				// No scope owns slot 5; the execution boundary must clear its foreign binding.

				if (phase < 2)
				{
					const ScopedCustomShader2D shader{ vs, ps };
					Rect{ (20 + pass * 50), 20, 30, 30 }.draw();
				}
				else
				{
					Rect{ (30 + pass * 50), 20, 30, 30 }.draw(Palette::Red);
				}
				if (pass == 1) { Rect{ 20, 80, 100, 50 }.draw(Pattern::PolkaDot{}); }
				Graphics2D::Flush();

				const D3D11ConstantBufferBindings actual{ context };
				for (uint32 slot = 0; slot < 2; ++slot)
				{
					INFO("slot=" << slot);
					CHECK(actual.vs[slot] == expected.vs[slot]);
					CHECK(actual.ps[slot] == expected.ps[slot]);
					CHECK(actual.vsFirst[slot] == expected.vsFirst[slot]);
					CHECK(actual.psFirst[slot] == expected.psFirst[slot]);
					CHECK(actual.vsCount[slot] == expected.vsCount[slot]);
					CHECK(actual.psCount[slot] == expected.psCount[slot]);
				}
				// User bindings can move between pages. Check the active windows and rendered values.
				for (uint32 slot = 2; slot < Graphics::ConstantBufferSlotCount; ++slot)
				{
					INFO("slot=" << slot);
					if (vsConstants[slot])
					{
						CHECK(actual.vs[slot] != nullptr);
						CHECK(actual.ps[slot] != nullptr);
						CHECK(actual.vs[slot] != foreignBuffer);
						CHECK(actual.ps[slot] != foreignBuffer);
						CHECK((actual.vsFirst[slot] % 16) == 0);
						CHECK((actual.psFirst[slot] % 16) == 0);
						CHECK(actual.vsCount[slot] == 16);
						CHECK(actual.psCount[slot] == 16);
					}
					else
					{
						CHECK(actual.vs[slot] == nullptr);
						CHECK(actual.ps[slot] == nullptr);
					}
				}
			}
			ScreenCapture::RequestCurrentFrame();
			REQUIRE(System::Update());
			REQUIRE(ScreenCapture::HasNewFrame());
			CheckImages(ScreenCapture::GetFrame(), reference);
		}
	}
}

# endif

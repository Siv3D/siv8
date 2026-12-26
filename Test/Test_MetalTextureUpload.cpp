//-----------------------------------------------
//
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//
//-----------------------------------------------

# include "TextureMipmapTestHelper.hpp"

# if SIV3D_PLATFORM(MACOS)
# include "MetalTextureAllocationFailure.hpp"
# include <cmath>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/Renderer/Metal/CRenderer_Metal.hpp>
# include <objc/runtime.h>

namespace s3d
{
	namespace
	{
		Method GetMethod(id target, SEL selector)
		{
			Method method = class_getInstanceMethod(object_getClass(target), selector);
			REQUIRE(method);
			return method;
		}

		auto ReplaceMethod(Method method, id block)
		{
			const IMP replacement = imp_implementationWithBlock(block);
			REQUIRE(replacement);
			const IMP original = method_setImplementation(method, replacement);
			return ScopeExit{ [=]
			{
				method_setImplementation(method, original);
				imp_removeBlock(replacement);
			} };
		}

		// Route only the texture creation on this thread to a known command buffer.
		auto UseCommandBuffer(id<MTLCommandQueue> queue, id<MTLCommandBuffer> commands)
		{
			NSThread* thread = [NSThread currentThread];
			Method method = GetMethod(queue, @selector(commandBuffer));
			const auto original = reinterpret_cast<id<MTLCommandBuffer>(*)(id, SEL)>(method_getImplementation(method));
			return ReplaceMethod(method, ^id<MTLCommandBuffer>(id receiver)
			{
				if ((receiver == queue) && ([NSThread currentThread] == thread)) { return commands; }
				return original(receiver, @selector(commandBuffer));
			});
		}

		auto FailUploadBuffer(id<MTLDevice> device, const int32 failAt, int32& attempts)
		{
			int32* count = &attempts;
			NSThread* thread = [NSThread currentThread];
			Method method = GetMethod(device, @selector(newBufferWithBytes:length:options:));
			typedef id<MTLBuffer> (*NewBuffer)(id, SEL, const void*, NSUInteger, MTLResourceOptions) NS_RETURNS_RETAINED;
			const auto original = reinterpret_cast<NewBuffer>(method_getImplementation(method));
			return ReplaceMethod(method, ^id<MTLBuffer>(id receiver, const void* bytes, NSUInteger length, MTLResourceOptions options) NS_RETURNS_RETAINED
			{
				if ((receiver == device) && ([NSThread currentThread] == thread) && (++(*count) == failAt)) { return nil; }
				return original(receiver, @selector(newBufferWithBytes:length:options:), bytes, length, options);
			});
		}

		template <class Create>
		void CheckBufferFailureAndRetry(CRenderer_Metal& renderer, const int32 failAt, Create create, const std::span<const Color> expected)
		{
			id<MTLCommandQueue> queue = (__bridge id<MTLCommandQueue>)renderer.getCommandQueue();
			id<MTLCommandBuffer> commands = [queue commandBuffer];
			REQUIRE(commands);
			int32 attempts = 0;
			{
				const auto use = UseCommandBuffer(queue, commands);
				const auto fail = FailUploadBuffer((__bridge id<MTLDevice>)renderer.getDevice(), failAt, attempts);
				CHECK_FALSE(create());
			}
			CHECK(attempts == failAt);
			CHECK(commands.status == MTLCommandBufferStatusNotEnqueued);
			Test::CheckMipColors(create(), expected);
		}

		Blob BC1Block(const uint16 rgb565)
		{
			const std::array<uint8, 8> bytes{ static_cast<uint8>(rgb565), static_cast<uint8>(rgb565 >> 8) };
			return Blob{ bytes.data(), bytes.size() };
		}
	}

	TEST_CASE("FontGlyph.metal_atlas_failure_and_retry")
	{
		auto* renderer = static_cast<CRenderer_Metal*>(SIV3D_ENGINE(Renderer));
		const Font main{ 24, Typeface::ChangaOne_Italic };
		const Font fallback{ 24, Typeface::Regular };
		REQUIRE(main.addFallback(fallback));
		{
			Test::TextureAllocationFailure failure{ renderer->getDevice(), 1 };
			CHECK_FALSE(main.getGlyph(U'A').texture.texture);
			CHECK(failure.attempts == 1);
		}
		CHECK(main.getGlyph(U'A').texture.texture);
		{
			Test::TextureAllocationFailure failure{ renderer->getDevice(), 1 };
			CHECK(main.getGlyphs(U"Aあ").isEmpty());
			CHECK(failure.attempts == 1);
		}
		const auto glyphs = main.getGlyphs(U"Aあ");
		REQUIRE(glyphs.size() == 2);
		CHECK(glyphs[0].texture.texture == main.getTexture());
		CHECK(glyphs[1].texture.texture == fallback.getTexture());

		// A failed regional upload must be retried even on a cache hit.
		id<MTLCommandQueue> queue = (__bridge id<MTLCommandQueue>)renderer->getCommandQueue();
		{
			const auto use = UseCommandBuffer(queue, nil);
			CHECK(main.getGlyph(U'A').texture.texture);
			CHECK_FALSE(main.getGlyph(U'B').texture.texture);
			CHECK_FALSE(main.getGlyph(U'B').texture.texture);
		}
		REQUIRE(main.getGlyph(U'C').texture.texture);
		const auto recovered = main.getGlyph(U'B');
		REQUIRE(recovered.texture.texture == glyphs[0].texture.texture);
		const auto expected = main.generateBitmapGlyph(U'B').image;
		REQUIRE(expected);
		const auto& atlas = main.getTexture();
		const Point pos{ static_cast<int32>(std::round(recovered.texture.uvRect.left * atlas.width())),
			static_cast<int32>(std::round(recovered.texture.uvRect.top * atlas.height())) };
		const RenderTexture target{ expected.size(), atlas.format() };
		RenderTextureOps::Copy(atlas, Rect{ pos, expected.size() }, target, Rect{ expected.size() });
		Image pixels;
		REQUIRE(target.readAsImage(pixels));
		CHECK(pixels == expected);
	}

	TEST_CASE("Texture.Metal.initial_upload_buffer_failure_and_retry")
	{
		const auto pool = NS::TransferPtr(NS::AutoreleasePool::alloc()->init());
		auto& renderer = *static_cast<CRenderer_Metal*>(SIV3D_ENGINE(Renderer));
		const std::array<Color, 3> colors{ Palette::Red, Palette::Lime, Palette::Blue };
		const Image base{ 4, 4, colors[0] };
		SECTION("Base only")
		{
			CheckBufferFailureAndRetry(renderer, 1, [&] { return Texture{ base, TextureDesc::NoMipmap }; }, std::span{ colors }.first(1));
		}
		SECTION("Generated mipmaps")
		{
			const std::array<Color, 3> red{ colors[0], colors[0], colors[0] };
			CheckBufferFailureAndRetry(renderer, 1, [&] { return Texture{ base, TextureDesc::Mipmap }; }, red);
		}
		SECTION("Middle of an explicit image chain")
		{
			const Array<Image> mips{ Image{ 2, 2, colors[1] }, Image{ 1, 1, colors[2] } };
			CheckBufferFailureAndRetry(renderer, 2, [&] { return Texture{ base, mips }; }, colors);
		}
		SECTION("Middle of a BC1 chain")
		{
			const BCnData bcn{ Size{ 4, 4 }, TextureFormat::BC1_RGBA_Unorm, { BC1Block(0xF800), BC1Block(0x07E0), BC1Block(0x001F) } };
			CheckBufferFailureAndRetry(renderer, 2, [&] { return Texture{ bcn }; }, colors);
		}
	}

	TEST_CASE("Texture.Metal.initial_upload_command_failure_and_retry")
	{
		const auto pool = NS::TransferPtr(NS::AutoreleasePool::alloc()->init());
		auto& renderer = *static_cast<CRenderer_Metal*>(SIV3D_ENGINE(Renderer));
		id<MTLCommandQueue> queue = (__bridge id<MTLCommandQueue>)renderer.getCommandQueue();
		const std::array<Color, 3> colors{ Palette::Red, Palette::Lime, Palette::Blue };
		const Image base{ 4, 4, colors[0] };
		const Array<Image> mips{ Image{ 2, 2, colors[1] }, Image{ 1, 1, colors[2] } };
		const auto create = [&] { return Texture{ base, mips }; };
		SECTION("No command buffer")
		{
			const auto use = UseCommandBuffer(queue, nil);
			CHECK_FALSE(create());
		}
		SECTION("No blit encoder")
		{
			id<MTLCommandBuffer> commands = [queue commandBuffer];
			REQUIRE(commands);
			const auto use = UseCommandBuffer(queue, commands);
			Method method = GetMethod(commands, @selector(blitCommandEncoder));
			const auto original = reinterpret_cast<id<MTLBlitCommandEncoder>(*)(id, SEL)>(method_getImplementation(method));
			const auto fail = ReplaceMethod(method, ^id<MTLBlitCommandEncoder>(id receiver)
			{
				return (receiver == commands) ? nil : original(receiver, @selector(blitCommandEncoder));
			});
			CHECK_FALSE(create());
			CHECK(commands.status == MTLCommandBufferStatusNotEnqueued);
		}
		SECTION("Error after completion")
		{
			id<MTLCommandBuffer> commands = [queue commandBuffer];
			REQUIRE(commands);
			const auto use = UseCommandBuffer(queue, commands);
			{
				Method method = GetMethod(commands, @selector(status));
				const auto original = reinterpret_cast<MTLCommandBufferStatus(*)(id, SEL)>(method_getImplementation(method));
				const auto fail = ReplaceMethod(method, ^MTLCommandBufferStatus(id receiver)
				{
					const auto status = original(receiver, @selector(status));
					return ((receiver == commands) && (status == MTLCommandBufferStatusCompleted)) ? MTLCommandBufferStatusError : status;
				});
				CHECK_FALSE(create());
			}
			CHECK(commands.status == MTLCommandBufferStatusCompleted);
		}
		Test::CheckMipColors(create(), colors);
	}
}
# endif

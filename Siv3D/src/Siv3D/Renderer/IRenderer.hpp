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
# include <Siv3D/Common.hpp>
# include <Siv3D/GPUMemoryInfo.hpp>
# include <Siv3D/Optional.hpp>
# include <Siv3D/PointsAndVectors.hpp>

namespace s3d
{
	struct SceneStyle;
	struct SceneConfig;
	struct LetterboxComposition;

	class SIV3D_NOVTABLE ISiv3DRenderer
	{
	public:

		[[nodiscard]]
		static ISiv3DRenderer* Create();

		virtual ~ISiv3DRenderer() = default;

		virtual StringView getName() const = 0;

		[[nodiscard]]
		virtual Optional<GPUMemoryInfo> getGPUMemoryInfo() const noexcept { return none; }

		virtual void init() = 0;

		virtual void waitForFrame() = 0;

		virtual void beginFrame() = 0;

		virtual void flush() = 0;

		virtual bool present() = 0;

		virtual SceneStyle& getSceneStyle() noexcept = 0;

		virtual void configureScene(const SceneConfig& config) = 0;

		virtual SceneConfig getSceneConfig() const noexcept = 0;

		virtual void setSceneSampleCount(uint32 sampleCount) = 0;

		virtual uint32 getSceneSampleCount() const noexcept = 0;

		virtual const Size& getSceneSize() const noexcept = 0;

		virtual const Size& getSceneBufferSize() const noexcept = 0;

		virtual LetterboxComposition getLetterboxComposition() const noexcept = 0;

		virtual void updateSceneSize() = 0;

		virtual void setVSyncEnabled(bool enabled) = 0;

		virtual bool isVSyncEnabled() const = 0;

		[[nodiscard]]
		virtual bool captureScreenshot() = 0;

		// getScreenCapture() の画像を更新せず、指定した画像に読み出す。
		[[nodiscard]]
		virtual bool captureScreenshot(Image& destination) = 0;

		virtual const Image& getScreenCapture() const = 0;
	};
}

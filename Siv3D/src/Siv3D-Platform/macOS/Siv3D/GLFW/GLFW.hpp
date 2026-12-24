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
# define GLFW_INCLUDE_NONE
# define GLFW_EXPOSE_NATIVE_COCOA
# include <ThirdParty/GLFW/glfw3.h>
# include <ThirdParty/GLFW/glfw3native.h>

extern "C"
{
	// The engine owns the windowed placement. Restore it before GLFW drops the monitor.
	void glfwPreserveVideoMode_Siv3D(GLFWwindow* window, void (*onMonitorChange)(GLFWwindow*, int));
	void glfwHandleMonitorChange_Siv3D(GLFWmonitor* monitor, int action);

	// Main thread. Disabling cancels composition and leaves physical keys active.
	void glfwSetTextInputEnabled_Siv3D(GLFWwindow* window, int enabled);

	// The callback borrows the string. The UTF-16 selection is relative to marked text.
	// A location of kCFNotFound denotes a commit or an editing command.
	void glfwSetTextInputCallback_Siv3D(GLFWwindow* window, void* receiver, void (*callback)(void*, CFStringRef, CFRange));
	void glfwSetTextInputRect_Siv3D(GLFWwindow* window, int x, int y, int width, int height);

	// Main-thread controls for the engine-owned fullscreen UI.
	void glfwSetFullscreenToggleEnabled_Siv3D(GLFWwindow* window, int enabled);
	int glfwIsFullscreenToggleEnabled_Siv3D(GLFWwindow* window);
	int glfwTakeFullscreenToggleRequest_Siv3D(GLFWwindow* window);
}

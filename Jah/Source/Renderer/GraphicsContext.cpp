#include "Renderer/GraphicsContext.h"
#include "Core/Core.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>

namespace Jah {

	GraphicsContext::GraphicsContext(GLFWwindow* window)
		: m_Window(window)
	{
		JAH_ASSERT(window, "Window is NULL!");
	}

	static void APIENTRY OpenGLMessageCallback(GLenum source, GLenum type, GLuint id, GLenum severity,
		GLsizei length, const GLchar* message, const void* userParam)
	{
		switch (severity)
		{
			case GL_DEBUG_SEVERITY_HIGH: JAH_CORE_ERROR("[OpenGL] {}", message); return;
			case GL_DEBUG_SEVERITY_MEDIUM: JAH_CORE_WARN("[OpenGL] {}", message); return;
			case GL_DEBUG_SEVERITY_LOW: JAH_CORE_INFO("[OpenGL] {}", message); return;
			case GL_DEBUG_SEVERITY_NOTIFICATION: return;
		}
	}

	void GraphicsContext::Init()
	{
		glfwMakeContextCurrent(m_Window);
		int status = gladLoadGLLoader((GLADloadproc)glfwGetProcAddress);
		JAH_ASSERT(status, "Failed to initialize Glad!")

		JAH_CORE_INFO("OpenGL Info:");
		JAH_CORE_INFO("  Vendor: {0}", (const char*)glGetString(GL_VENDOR));
		JAH_CORE_INFO("  Renderer: {0}", (const char*)glGetString(GL_RENDERER));
		JAH_CORE_INFO("  Version: {0}", (const char*)glGetString(GL_VERSION));

		#ifdef JAH_DEBUG
			glEnable(GL_DEBUG_OUTPUT);
			glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
			glDebugMessageCallback(OpenGLMessageCallback, nullptr);
		#endif
	}

	void GraphicsContext::SwapBuffers()
	{
		glfwSwapBuffers(m_Window);
	}

}
///////////////////////////////////////////////////////////////////////////////
// maincode.cpp
///////////////////////////////////////////////////////////////////////////////

#include <iostream>
#include <cstdlib>          // ? FIX: EXIT_SUCCESS / EXIT_FAILURE

#include <GL/glew.h>
#include "GLFW/glfw3.h"

#include <glm/glm.hpp>
#include <glm/gtx/transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "SceneManager.h"
#include "ViewManager.h"
#include "ShapeMeshes.h"
#include "ShaderManager.h"

// Namespace for declaring global variables
namespace
{
	const char* const WINDOW_TITLE = "7-1 FinalProject and Milestones";

	GLFWwindow* g_Window = nullptr;

	SceneManager* g_SceneManager = nullptr;
	ShaderManager* g_ShaderManager = nullptr;
	ViewManager* g_ViewManager = nullptr;
}

// Function declarations
bool InitializeGLFW();
bool InitializeGLEW();

int main(int argc, char* argv[])
{
	if (InitializeGLFW() == false)
		return EXIT_FAILURE;

	g_ShaderManager = new ShaderManager();
	g_ViewManager = new ViewManager(g_ShaderManager);

	g_Window = g_ViewManager->CreateDisplayWindow(WINDOW_TITLE);

	if (InitializeGLEW() == false)
		return EXIT_FAILURE;

	g_ShaderManager->LoadShaders(
		"shaders/vertexShader.glsl",
		"shaders/fragmentShader.glsl");

	g_ShaderManager->use();

	g_SceneManager = new SceneManager(g_ShaderManager);
	g_SceneManager->PrepareScene();

	while (!glfwWindowShouldClose(g_Window))
	{
		glEnable(GL_DEPTH_TEST);

		glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		g_ViewManager->PrepareSceneView();
		g_SceneManager->RenderScene();

		glfwSwapBuffers(g_Window);
		glfwPollEvents();
	}

	delete g_SceneManager;
	delete g_ViewManager;
	delete g_ShaderManager;

	glfwTerminate();
	return EXIT_SUCCESS;
}

bool InitializeGLFW()
{
	if (!glfwInit())
		return false;

#ifdef __APPLE__
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#else
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#endif

	return true;
}

bool InitializeGLEW()
{
	if (glewInit() != GLEW_OK)
	{
		std::cerr << "Failed to initialize GLEW\n";
		return false;
	}

	std::cout << "OpenGL initialized: "
		<< glGetString(GL_VERSION) << std::endl;

	return true;
}
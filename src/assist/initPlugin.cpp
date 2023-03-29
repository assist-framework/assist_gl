#define GL_GLEXT_PROTOTYPES 1
#include <GL/glew.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <GL/glut.h>

#include <assist/core/helper/PluginRepository.h>
#include <memory>
#include <string.h>
#include <thread>
#include <iostream>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/Context.h>
#include "gl/GLRenderingFrame.h"

#include <GL/freeglut_std.h>
#include <GL/freeglut_ext.h>


#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#define IMGUI_DEFINE_MATH_OPERATORS
#include <imgui_internal.h>
#include <assist/core/visual/FlowView.h>
#include <assist/core/visual/MenuBar.h>



namespace assist::gl {

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void)
{
	core::helper::Scheduler::executeAsync(
	[]()
	{
		assist::gl::GLRenderingFrame* ID  = core::Context::getRootContext()->internalData().get_or_create<assist::gl::GLRenderingFrame>();
		core::Context::getRootContext()->internalData().get_or_create<assist::core::visual::MainViewDrawingContainer>()->addPotentialObject(ID,std::string("GL Render"));
	});
}



}


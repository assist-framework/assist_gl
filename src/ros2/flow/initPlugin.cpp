#define GL_GLEXT_PROTOTYPES 1
#include <GL/glew.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <GL/glut.h>

#include <ros2/flow/helper/PluginRepository.h>
#include <memory>
#include <string.h>
#include <thread>
#include <iostream>
#include <ros2/flow/helper/Scheduler.h>
#include <ros2/flow/Context.h>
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
#include <ros2/flow/visual/FlowView.h>
#include <ros2/flow/visual/MenuBar.h>



namespace ros2::flow::gl {

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
//    static int * flow_plugin;
//
//    char *myargv [1];
//    int myargc=1;
//    myargv [0]=strdup ("robot_gui");
//
//    glutInit(&myargc, myargv);
////    glutInitWindowSize(640, 480);
////    glutInitDisplayString("rgba depth>=16 double samples");
//    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH);
//
//    glewInit();
//
//
//    ros2::flow::helper::Scheduler::addScheduler(flow_plugin,
//                                                [=]() { glutMainLoopEvent(); },
//                                                100);





	ros2::flow::visual::CustomViewPluginMethods drawFunc = [](visual::FlowView* ctx ) -> void
	{
		auto ID  = ctx->getContext()->internalData().get_or_create<ros2::flow::gl::GLRenderingFrame>();
		ID->draw(ctx);
	};

	ros2::flow::visual::CustomViewPluginMethods func = [drawFunc](visual::FlowView* ctx ) -> void {

		ctx->addMainGuiItem(std::string("GL Render"),drawFunc);
	};

	flow::Context::getRootContext()->internalData().get_or_create<ros2::flow::visual::MainViewDrawingContainer>()->addCustomMethod(std::string("GL Render"),func);

}



}


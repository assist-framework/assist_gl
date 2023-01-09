#pragma once

#include <ros2/flow/visual/ImGuiWindow.h>
#include <ros2/flow/type/Vec.h>
#include <ros2/flow/gl/VisualFactory.h>
#include <ros2/flow/components/GLCamera.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_internal.h>

namespace ros2::flow::gl
{

class GLRenderingFrame : public visual::GuiInternalData
{
public:
	GLRenderingFrame()
	: d_camera(initParams(&d_camera,"camera","camera"))
	, m_mouseClicked(false)
	{
		initVisual();
		initTexture();
	}

	virtual ~GLRenderingFrame()
	{
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
		glDeleteFramebuffers(1, &m_frameBuff);
	}

	void initVisual()
	{

		glGenFramebuffers(1, &m_frameBuff);

		glBindFramebuffer(GL_FRAMEBUFFER, m_frameBuff);

		glEnableClientState(GL_VERTEX_ARRAY);

		glMatrixMode   ( GL_MODELVIEW );  // Select The Model View Matrix
		glLoadIdentity ( );    // Reset The Model View Matrix

		glClearColor (0,0,0,0);

		Vector4 light_ambient(0.2, 0.2, 0.2, 1.0);
		Vector4 light0_color(0.75, 0.75, 0.9, 1.0);
		Vector4 light1_color(0.4, 0.4 ,0.4 ,1.0);

		glDepthFunc(GL_LEQUAL);
		glClearDepth(1);
		glEnable(GL_DEPTH_TEST);
		glEnable(GL_LINE_SMOOTH);
		glEnable(GL_POINT_SMOOTH);


		GLfloat    vzero[4] = {0, 0, 0, 0};
		GLfloat    vone[4] = {1, 1, 1, 1};

		GLfloat    light_ambient_ptr[4] = {(GLfloat) light_ambient[0],(GLfloat)  light_ambient[1],(GLfloat)  light_ambient[2],(GLfloat) light_ambient[3]};
		GLfloat    light0_color_ptr[4] = {(GLfloat) light0_color[0],(GLfloat)  light0_color[1],(GLfloat)  light0_color[2],(GLfloat) light0_color[3]};

		GLfloat    light1_color_ptr[4] = {(GLfloat) light1_color[0],(GLfloat)  light1_color[1],(GLfloat)  light1_color[2],(GLfloat) light1_color[3]};

		// Set light model
		glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER, GL_FALSE);
		glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_FALSE);
		glLightModelfv(GL_LIGHT_MODEL_AMBIENT, light_ambient_ptr);

		// Setup 'light 0'
		glEnable(GL_LIGHT0);
		glLightfv(GL_LIGHT0, GL_AMBIENT, vzero);
		glLightfv(GL_LIGHT0, GL_DIFFUSE, light0_color_ptr);
		glLightfv(GL_LIGHT0, GL_SPECULAR, light0_color_ptr);

		// Setup 'light 1'
		glEnable(GL_LIGHT1);
		glLightfv(GL_LIGHT1, GL_AMBIENT, vzero);
		glLightfv(GL_LIGHT1, GL_DIFFUSE, light1_color_ptr);
		glLightfv(GL_LIGHT1, GL_SPECULAR, light1_color_ptr);

		// Enable color tracking
		glMaterialfv(GL_FRONT, GL_AMBIENT, vone);
		glMaterialfv(GL_FRONT, GL_DIFFUSE, vone);
		glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
		glEnable(GL_COLOR_MATERIAL);
		glShadeModel(GL_SMOOTH);

		// disable specular
		glMaterialfv(GL_FRONT, GL_SPECULAR, vone);
		glMateriali(GL_FRONT, GL_SHININESS, 100);

		glEnableClientState(GL_VERTEX_ARRAY);
	}

	void initTexture()
	{
		glGenTextures(1, &m_imageTexture);

		glBindTexture(GL_TEXTURE_2D, m_imageTexture);
		// Setup filtering parameters for display
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

		// Upload pixels into texture
#if defined(GL_UNPACK_ROW_LENGTH) && !defined(__EMSCRIPTEN__)
		glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
#endif
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1),

		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB ,800, 800, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);

	}

	virtual void draw(Context *ctx) override
	{
		if(m_open)
		{
			ImGui::Begin("OpenGL rendering", &m_open);

			if(ImGui::Button("ResetView"))
			{
				flow::gl::BoundingBox bbox;
				for(auto it = ctx->getData().begin(); it!=ctx->getData().end(); ++it)
				{
					VisualModelContainer *visuModel;
					if (visuModel = (*it)->internalData().get<VisualModelContainer>())
					{
						visuModel->getVisualModel()->computeBBox(&bbox);
					}
				}
				d_camera.beginEdit().resetCamera(bbox);
			}
			ImGui::SameLine();
			if(ImGui::Button("SaveView"))
			{
				d_camera.beginEdit().saveView();
			}
			ImGui::SameLine();
			if(ImGui::Button("ReloadView"))
			{
				d_camera.beginEdit().loadView();
			}
			ImGui::SameLine();
			std::stringstream cameraString;
			cameraString<<d_camera.getValue().getCameraPose();
			ImGui::Text(cameraString.str().c_str());


			ImGui::BeginChild("Render",ImVec2(0, 0), false, ImGuiWindowFlags_NoMove /* Don't move when mouse is dragged over the image, to allow camera motion */);

			ImVec2 wsize = ImGui::GetWindowSize();


			glBindFramebuffer(GL_FRAMEBUFFER, m_frameBuff);
			glBindTexture(GL_TEXTURE_2D, m_imageTexture);

			GLuint clearColor[4] = {0, 0, 0, 0};
			glClearBufferuiv(GL_COLOR, 0, clearColor);
			glClearTexImage(m_imageTexture, 0, GL_RGB, GL_UNSIGNED_BYTE, &clearColor);
//			initVisual();
//			initTexture();

			d_camera.beginEdit().setCamera();

			for(auto it = ctx->getData().begin(); it!=ctx->getData().end(); ++it)
			{
				VisualModelContainer* visuModelCont;
				BaseVisualModel* visuModel;
				if(visuModelCont = (*it)->internalData().get<VisualModelContainer>())
				{
					visuModelCont->getVisualModel()->draw();
				}
				else if ( visuModel = flow::gl::VisualFactory::getFactory()->create(*it) )
				{
					(*it)->internalData().set<VisualModelContainer>(new VisualModelContainer(visuModel));
					visuModel->draw();
				}

			}
			glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_imageTexture, 0);

			ImGui::Image((ImTextureID)m_imageTexture, wsize, ImVec2(0, 1), ImVec2(1, 0)); //Draw opengl texture

			//Capture mouse event for GL camera settings
			ImGui::SetItemUsingMouseWheel();

			if(m_mouseClicked || ImGui::IsItemHovered()) //Mouse is on the image
			{
				if(ImGui::IsMouseClicked(ImGuiMouseButton_Left))
				{
					m_mouseClicked = true;
					d_camera.beginEdit().mouseLeftPressed(ImGui::GetMousePos().x,ImGui::GetMousePos().y);
				}
				else if(ImGui::IsMouseClicked(ImGuiMouseButton_Right))
				{
					m_mouseClicked = true;
					d_camera.beginEdit().mouseRightPressed(ImGui::GetMousePos().x, ImGui::GetMousePos().y);
				}
				else if (ImGui::IsMouseDragging(ImGuiMouseButton_Left))
					d_camera.beginEdit().mouseMoveEvent(ImGui::GetMouseDragDelta(ImGuiMouseButton_Left).x,ImGui::GetMouseDragDelta(ImGuiMouseButton_Left).y);
				else if (ImGui::IsMouseDragging(ImGuiMouseButton_Right))
					d_camera.beginEdit().mouseMoveEvent(ImGui::GetMouseDragDelta(ImGuiMouseButton_Right).x,ImGui::GetMouseDragDelta(ImGuiMouseButton_Right).y);
				else if (ImGui::IsMouseReleased(ImGuiMouseButton_Left))
				{
					m_mouseClicked = false;
					d_camera.beginEdit().mouseReleased();
				}

				float MW = ImGui::GetIO().MouseWheel;

				if(MW != 0.0) d_camera.beginEdit().wheelEvent(ImGui::GetIO().MouseWheel);


			}

			glBindTexture(GL_TEXTURE_2D, 0);
			glBindFramebuffer(GL_FRAMEBUFFER, 0);

			ImGui::EndChild();

			ImGui::End();
		}
	}

	void open() { m_open = true; }

	Params<gl::GLCamera> d_camera;

private:

	bool m_open;
	GLuint m_frameBuff;
	GLuint m_imageTexture;

	bool m_mouseClicked;

};

}


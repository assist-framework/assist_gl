#pragma once

#include <ros2/flow/visual/ImGuiWindow.h>
#include <ros2/flow/type/Vec.h>
#include <ros2/flow/gl/VisualFactory.h>
#include <ros2/flow/components/GLCamera.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_internal.h>
#include <ros2/flow/visual/FlowView.h>

namespace ros2::flow::gl
{

class GLRenderingFrame : public visual::MainGuiItem
{
public:
	GLRenderingFrame()
	: d_camera(initParams(&d_camera,"camera","camera"))
	, d_backgroundColor(initParams(&d_backgroundColor,Vec3f(0.2,0.2,0.2),"backgroundColor","camera"))
	, m_mouseClicked(false)
	{


	}

	virtual ~GLRenderingFrame()
	{
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
		glDeleteFramebuffers(1, &m_frameBuff);
	}

	void initVisual()
	{

		glGenFramebuffers(1, &m_frameBuff);
	    glGenRenderbuffers(1, &m_depthBuff);
		glGenTextures(1, &m_imageTexture);


		glBindFramebuffer(GL_FRAMEBUFFER, m_frameBuff);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        static	 GLfloat	specref[4];
        static	 GLfloat	ambientLight[4];
        static	 GLfloat	diffuseLight[4];
        static	 GLfloat	specular[4];
        static	 GLfloat	lightPosition[4], lightPosition2[4];
        static	 GLfloat	lmodel_ambient[]	= {0.0f, 0.0f, 0.0f, 0.0f};
        static	 GLfloat	lmodel_twoside[]	= {GL_FALSE};
        static	 GLfloat	lmodel_local[]		= {GL_FALSE};
        bool		initialized			= false;

        lightPosition[0] = -0.7f;
        lightPosition[1] = 0.3f;
        lightPosition[2] = 0.0f;
        lightPosition[3] = 1.0f;

        ambientLight[0] = 0.5f;
        ambientLight[1] = 0.5f;
        ambientLight[2] = 0.5f;
        ambientLight[3] = 1.0f;

        diffuseLight[0] = 0.9f;
        diffuseLight[1] = 0.9f;
        diffuseLight[2] = 0.9f;
        diffuseLight[3] = 1.0f;

        specular[0] = 1.0f;
        specular[1] = 1.0f;
        specular[2] = 1.0f;
        specular[3] = 1.0f;

        specref[0] = 1.0f;
        specref[1] = 1.0f;
        specref[2] = 1.0f;
        specref[3] = 1.0f;



        glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);

        // Set light model
        glLightModelfv(GL_LIGHT_MODEL_LOCAL_VIEWER, lmodel_local);
        glLightModelfv(GL_LIGHT_MODEL_TWO_SIDE, lmodel_twoside);
        glLightModelfv(GL_LIGHT_MODEL_AMBIENT, lmodel_ambient);

        // Setup 'light 0'
        glLightfv(GL_LIGHT0, GL_AMBIENT, ambientLight);
        glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuseLight);
        glLightfv(GL_LIGHT0, GL_SPECULAR, specular);
        glLightfv(GL_LIGHT0, GL_POSITION, lightPosition);


        // Enable color tracking
        glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

        // All materials hereafter have full specular reflectivity with a high shine
        glMaterialfv(GL_FRONT, GL_SPECULAR, specref);
        glMateriali(GL_FRONT, GL_SHININESS, 128);

        glShadeModel(GL_SMOOTH);


        glEnableClientState(GL_VERTEX_ARRAY);

        glEnable(GL_LIGHT0);
        glEnable(GL_NORMALIZE);
		glEnable(GL_BLEND);
		glEnable(GL_DEPTH_TEST);
		glDepthMask(GL_TRUE);
		glDepthFunc(GL_LEQUAL);

    }

	void preDraw()
	{
		glBindFramebuffer(GL_FRAMEBUFFER, m_frameBuff);
		glBindTexture(GL_TEXTURE_2D, m_imageTexture);
		glBindRenderbuffer(GL_RENDERBUFFER, m_depthBuff);
		glRenderbufferStorage( GL_RENDERBUFFER, GL_DEPTH_COMPONENT32, 1280, 720 );
		glBindRenderbuffer( GL_RENDERBUFFER, 0 );
		glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER, m_depthBuff);
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_imageTexture, 0);

		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		glClearDepth(1.0);
		glEnableClientState(GL_VERTEX_ARRAY);

		glEnable(GL_LIGHT0);
		glEnable(GL_NORMALIZE);
		glEnable(GL_BLEND);
		glEnable(GL_DEPTH_TEST);
		glDepthMask(GL_TRUE);
		glDepthFunc(GL_LEQUAL);
		glStencilFunc(GL_NOTEQUAL, 0x1, 0x1);
		glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
		glEnable(GL_MULTISAMPLE);
		GLubyte clearColorByte[3] = {(unsigned char) (d_backgroundColor.beginEdit()[0]*255),(unsigned char) (d_backgroundColor.beginEdit()[1]*255),(unsigned char) (d_backgroundColor.beginEdit()[2]*255)};
		GLuint clearColor[4] = {0,0,0,std::numeric_limits<GLuint>::max()};



		glClearBufferuiv(GL_COLOR, 0, clearColor);
		glClearTexImage(m_imageTexture, 0, GL_RGB, GL_UNSIGNED_BYTE, &clearColorByte);

	}

	void initTexture()
	{

		glBindTexture(GL_TEXTURE_2D, m_imageTexture);
		// Setup filtering parameters for display
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

		// Upload pixels into texture
#if defined(GL_UNPACK_ROW_LENGTH) && !defined(__EMSCRIPTEN__)
		glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
#endif
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1),

		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA ,1280, 720, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);

	}

	virtual void draw(visual::FlowView* ctx) override
	{
		static bool firstcall = true;
//		if(m_open)
//		{
//			ImGui::Begin("OpenGL rendering", &m_open);

		if(firstcall)
		{
			firstcall = false;
			initVisual();
			initTexture();
		}

		if(ImGui::Button("ResetView"))
		{
			flow::gl::BoundingBox bbox;
			for(auto it = ctx->getContext()->getData().begin(); it!=ctx->getContext()->getData().end(); ++it)
			{
				BaseVisualModel *visuModel;
				if (visuModel = (*it)->internalData().get<BaseVisualModel>())
				{
					visuModel->computeBBox(&bbox);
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


		ImGui::ColorEdit3("Background color", d_backgroundColor.beginEdit().data(),ImGuiColorEditFlags_NoInputs);




		ImGui::BeginChild("Render",ImVec2(0, 0), false, ImGuiWindowFlags_NoMove /* Don't move when mouse is dragged over the image, to allow camera motion */);

		ImVec2 wsize = ImGui::GetWindowSize();




//		initVisual();

		preDraw();



		d_camera.beginEdit().setCamera();

		for(auto it = ctx->getContext()->getData().begin(); it!=ctx->getContext()->getData().end(); ++it)
		{
			BaseVisualModel* visuModelCont;
			BaseVisualModel* visuModel;
			if(visuModelCont = (*it)->internalData().get<BaseVisualModel>())
			{
				visuModelCont->draw();
			}
			else if ( visuModel = flow::gl::VisualFactory::getFactory()->create(*it) )
			{
				(*it)->internalData().set<BaseVisualModel>(visuModel);
				visuModel->draw();
			}

		}
//		glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER, m_depthBuff);


		glPopMatrix();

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
		glBindRenderbuffer(GL_RENDERBUFFER, 0);

//		glUniform3f(offsetUniform, 0.0f, 0.0f, -1.0f);
		ImGui::EndChild();

//			ImGui::End();
//		}
	}

	void open() { m_open = true; }

	Params<gl::GLCamera> d_camera;
	Params<Vec3f> d_backgroundColor;

private:

	bool m_open;
	GLuint m_frameBuff;
	GLuint m_depthBuff;
	GLuint m_imageTexture;

	bool m_mouseClicked;

};

}


#pragma once

#include <GL/glew.h>
#include <GL/gl.h>
#include <GL/glu.h>

#include <assist/core/visual/ImGuiWindow.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_internal.h>
#include <assist/core/visual/FlowView.h>
#include <assist/core/visual/custom_gui/BaseCustomGUI.h>

#include <assist/core/type/Vec.h>
#include <assist/gl/visual/VisualFactory.h>
#include <assist/gl/camera/CameraContainer.h>
#include <assist/core/type/DataListOption.h>
#include <assist/core/helper/AdvancedTimer.h>

namespace assist::gl
{


class GLRenderingFrame : public visual::BaseCustomGUI
{
public:
	GLRenderingFrame()
	: m_screenSizes({"Full-size", "Half-size", "Minimum-size"})
	, d_camera(initParams(&d_camera,"camera","camera"))
	, d_backgroundColor(initParams(&d_backgroundColor,Vec3f(0.2,0.2,0.2),"backgroundColor","camera"))
	, d_renderingSize(initParams(&d_renderingSize,core::ListOption<std::string>(&m_screenSizes),"renderingSize","camera"))
	, m_mouseClicked(false)
	, m_init(false)
	{
		d_renderingSize.addCallback(std::bind(&GLRenderingFrame::reinitVisual,this));

//		d_camera.beginEdit().setCamera(BaseCamera::SPtr(new AbsoluteCamera()));
	}

	virtual ~GLRenderingFrame()
	{
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
		glDeleteFramebuffers(1, &m_frameBuff);
	}

	void reinitVisual()
	{
		if(!m_init) return;

		glDeleteTextures(1,{&m_imageTexture});
		glDeleteRenderbuffers(1,{&m_depthBuff});
		glDeleteFramebuffers(1,{&m_frameBuff});

		ImVec2 screenSize;

		if(d_renderingSize.getValue().toString() == std::string("Full-size"))
			screenSize = m_currScreenSize;
		else if (d_renderingSize.getValue().toString() == std::string("Half-size"))
			screenSize = m_currScreenSize/2.0;
		else
			screenSize = m_currScreenSize/4.0;

		initVisual(screenSize);
	}

	void initVisual(ImVec2 screenSize)
	{

		if(!d_camera.beginEdit().getCamera()) d_camera.beginEdit().setDefault();

		glGenFramebuffers(1, &m_frameBuff);
	    glGenRenderbuffers(1, &m_depthBuff);
		glGenTextures(1, &m_imageTexture);


		glBindFramebuffer(GL_FRAMEBUFFER, m_frameBuff);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);


		glBindRenderbuffer(GL_RENDERBUFFER, m_depthBuff);
		glRenderbufferStorage( GL_RENDERBUFFER, GL_DEPTH_COMPONENT32, screenSize.x, screenSize.y );


		glBindTexture(GL_TEXTURE_2D, m_imageTexture);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
#if defined(GL_UNPACK_ROW_LENGTH) && !defined(__EMSCRIPTEN__)
		glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
#endif
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA ,  screenSize.x, screenSize.y, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);


		static	 GLfloat	specref[4];
        static	 GLfloat	ambientLight[4];
        static	 GLfloat	diffuseLight[4];
        static	 GLfloat	specular[4];
        static	 GLfloat	lightPosition[4], lightPosition2[4];
        static	 GLfloat	lmodel_ambient[]	= {0.0f, 0.0f, 0.0f, 0.0f};
        static	 GLfloat	lmodel_twoside[]	= {GL_FALSE};
        static	 GLfloat	lmodel_local[]		= {GL_FALSE};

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

//         Setup 'light 0'
        glLightfv(GL_LIGHT1, GL_AMBIENT, ambientLight);
        glLightfv(GL_LIGHT1, GL_DIFFUSE, diffuseLight);
        glLightfv(GL_LIGHT1, GL_SPECULAR, specular);
		///TODO: when using sofa, if GL_LIGHT0 is used, reinit brake the ogl models colors
        glLightfv(GL_LIGHT1, GL_POSITION, lightPosition);


        // Enable color tracking
        glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

        // All materials hereafter have full specular reflectivity with a high shine
        glMaterialfv(GL_FRONT, GL_SPECULAR, specref);
        glMateriali(GL_FRONT, GL_SHININESS, 128);

        glShadeModel(GL_SMOOTH);


        glEnableClientState(GL_VERTEX_ARRAY);

        glEnable(GL_LIGHT1);
        glEnable(GL_LIGHTING);
        glEnable(GL_NORMALIZE);
		glEnable(GL_BLEND);
		glEnable(GL_DEPTH_TEST);
		glDepthMask(GL_TRUE);
		glDepthFunc(GL_LEQUAL);

		glBindTexture(GL_TEXTURE_2D, 0);
		glBindRenderbuffer(GL_RENDERBUFFER, 0);
		glBindFramebuffer(GL_FRAMEBUFFER, 0);

		d_camera.beginEdit()->setViewPort(screenSize);


	}

	void preDraw()
	{
		glBindFramebuffer(GL_FRAMEBUFFER, m_frameBuff);
		glBindRenderbuffer(GL_RENDERBUFFER, m_depthBuff);
		glBindTexture(GL_TEXTURE_2D, m_imageTexture);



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
//		glEnable(GL_MULTISAMPLE);
		GLubyte clearColorByte[3] = {(unsigned char) (d_backgroundColor.beginEdit()[0]*255),(unsigned char) (d_backgroundColor.beginEdit()[1]*255),(unsigned char) (d_backgroundColor.beginEdit()[2]*255)};
		GLuint clearColor[4] = {0,0,0,std::numeric_limits<GLuint>::max()};


		glClearBufferuiv(GL_COLOR, 0, clearColor);
		glClearTexImage(m_imageTexture, 0, GL_RGB, GL_UNSIGNED_BYTE, &clearColorByte);


	}

	void postDraw()
	{
		glBindTexture(GL_TEXTURE_2D, 0);
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
		glBindRenderbuffer(GL_RENDERBUFFER, 0);

		m_lastScreenSize = m_currScreenSize;


	}

	virtual void draw(visual::FlowView* ctx) override
	{
		core::helper::AdvancedTimer::stepBegin("GL Render");
		if(ImGui::Button("ResetView") || d_camera.getValue().needReset())
		{
			assist::gl::BoundingBox bbox;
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
			d_camera.beginEdit()->saveView();
		}
		ImGui::SameLine();
		if(ImGui::Button("ReloadView"))
		{
			d_camera.beginEdit()->loadView();
		}

		ImGui::SameLine();

		ImGui::PushItemWidth(ImGui::CalcTextSize("Minimum-size").x * 1.5);


		unsigned item_current_idx = d_renderingSize.getValue().getSelectedIndex();
		bool hasSelected = visual::ImGuiMainWindow::WindowFrame::comboSelection(*d_renderingSize.getValue().getVector(),item_current_idx,std::string("Render size"));
		if(hasSelected && (d_renderingSize.getValue().getSelectedIndex() != item_current_idx))
		{
			d_renderingSize.beginEdit().setSelectedIndex(item_current_idx);
			d_renderingSize.endEdit();
		}
		ImGui::PopItemWidth();

		ImGui::SameLine();
		ImGui::PushItemWidth(ImGui::CalcTextSize("AbsoluteCamera").x * 1.5);


		item_current_idx = (d_camera.beginEdit().getCamera().get() ? d_camera.beginEdit().getId() : 0);
		hasSelected = visual::ImGuiMainWindow::WindowFrame::comboSelection(CameraFactory::getRegisteredKeys(),item_current_idx,std::string("Camera type"));
		if(hasSelected && (d_camera.beginEdit().getId() != item_current_idx))
		{
			d_camera.beginEdit().updateCamera(CameraFactory::createCamera(CameraFactory::getRegisteredKeys()[item_current_idx]));
			d_camera.endEdit();
		}

		ImGui::PopItemWidth();

		ImGui::SameLine();
		ImGui::ColorEdit3("Background color", d_backgroundColor.beginEdit().data(),ImGuiColorEditFlags_NoInputs);




		ImGui::BeginChild("Render",ImVec2(0, 0), false, ImGuiWindowFlags_NoMove /* Don't move when mouse is dragged over the image, to allow camera motion */);
		m_currScreenSize = ImGui::GetWindowSize();


		if(!m_init)
		{
			m_init = true;

			ImVec2 screenSize;
			if(d_renderingSize.getValue().toString() == std::string("Full-size"))
				screenSize = m_currScreenSize;
			else if (d_renderingSize.getValue().toString() == std::string("Half-size"))
				screenSize = m_currScreenSize/2.0;
			else
				screenSize = m_currScreenSize/4.0;
			initVisual(screenSize);
        } else if (m_currScreenSize.x != m_lastScreenSize.x || m_currScreenSize.y != m_lastScreenSize.y) {
            reinitVisual();
        }


		preDraw();

        auto models = collectVisualModelFromContext(ctx->getContext());
		d_camera.beginEdit()->setCamera();
        assist::gl::BoundingBox bbox;
        computeBBox(models,&bbox);
		d_camera.beginEdit()->setBBox(bbox);
        renderObjects(models);

//		glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER, m_depthBuff);

		ImGui::Image((ImTextureID)m_imageTexture, m_currScreenSize, ImVec2(0, 1), ImVec2(1, 0)); //Draw opengl texture

		glPopMatrix();
		//Capture mouse event for GL camera settings
		ImGui::SetItemUsingMouseWheel();

		if(m_mouseClicked || ImGui::IsItemHovered()) //Mouse is on the image
		{
			if(ImGui::IsMouseClicked(ImGuiMouseButton_Left))
			{
				m_mouseClicked = true;
				d_camera.beginEdit()->mouseLeftPressed(ImGui::GetMousePos().x,ImGui::GetMousePos().y);
			}
			else if(ImGui::IsMouseClicked(ImGuiMouseButton_Right))
			{
				m_mouseClicked = true;
				d_camera.beginEdit()->mouseRightPressed(ImGui::GetMousePos().x, ImGui::GetMousePos().y);
			}
			else if (ImGui::IsMouseDragging(ImGuiMouseButton_Left))
				d_camera.beginEdit()->mouseMoveEvent(ImGui::GetMouseDragDelta(ImGuiMouseButton_Left).x,ImGui::GetMouseDragDelta(ImGuiMouseButton_Left).y);
			else if (ImGui::IsMouseDragging(ImGuiMouseButton_Right))
				d_camera.beginEdit()->mouseMoveEvent(ImGui::GetMouseDragDelta(ImGuiMouseButton_Right).x,ImGui::GetMouseDragDelta(ImGuiMouseButton_Right).y);
			else if (ImGui::IsMouseReleased(ImGuiMouseButton_Left))
			{
				m_mouseClicked = false;
				d_camera.beginEdit()->mouseReleased();
			}

			float MW = ImGui::GetIO().MouseWheel;

			if(MW != 0.0)
            {
                if(ImGui::IsKeyDown(ImGuiKey_LeftCtrl)||ImGui::IsKeyDown(ImGuiKey_LeftCtrl))
                    d_camera.beginEdit()->wheelEvent(ImGui::GetIO().MouseWheel,true);
                else
                    d_camera.beginEdit()->wheelEvent(ImGui::GetIO().MouseWheel,false);

            }


		}

		postDraw();
//		glUniform3f(offsetUniform, 0.0f, 0.0f, -1.0f);
		ImGui::EndChild();
		core::helper::AdvancedTimer::stepEnd("GL Render");


	}

    inline std::vector<BaseVisualModel*> collectVisualModelFromContext(assist::core::Context * ctx) {
        std::vector<BaseVisualModel*> res;
        for(auto it = ctx->getData().begin(); it!=ctx->getData().end(); ++it) {
            if(BaseVisualModel* visuModelCont = (*it)->internalData().get<BaseVisualModel>()) {
                res.push_back(visuModelCont);
            } else if (BaseVisualModel* visuModel = assist::gl::VisualFactory::getFactory()->create(*it) ) {
                res.push_back(visuModel);
            }
        }

        for(auto it_task = ctx->getTasks().begin(); it_task!=ctx->getTasks().end(); ++it_task) {
            //Shouldn't we try to draw tasks as well ?
//            if(BaseVisualModel* visuModelCont = (*it_task)->internalData().get<BaseVisualModel>()) {
//                res.push_back(visuModelCont);
//            } else if (BaseVisualModel* visuModel = assist::gl::VisualFactory::getFactory()->create(*it) ) {
//                res.push_back(visuModel);
//            }

            for (auto it=(*it_task)->getOutputData().cbegin();it!=(*it_task)->getOutputData().cend();it++) {
                if(BaseVisualModel* visuModelCont = (*it)->internalData().get<BaseVisualModel>()) {
                    res.push_back(visuModelCont);
                } else if (BaseVisualModel* visuModel = assist::gl::VisualFactory::getFactory()->create(*it) ) {
                    res.push_back(visuModel);
                }
            }
        }

        return res;
    }

    inline void computeBBox(const std::vector<BaseVisualModel*> & models,assist::gl::BoundingBox * bbox) {
        for(auto it = models.cbegin(); it!=models.cend(); ++it) {
            (*it)->computeBBox(bbox);
        }
    }


    inline void renderObjects(const std::vector<BaseVisualModel*> & models) {
        for(auto it = models.cbegin(); it!=models.cend(); ++it) {
            (*it)->draw();
        }
    }

	void open() { m_open = true; }


	BaseCamera::SPtr getCamera()
	{
		return d_camera.beginEdit().getCamera();
	}

private:
	std::vector<std::string> m_screenSizes;
	core::Params<gl::CameraContainer> d_camera;
//	gl::BaseCamera* d_camera;
	core::Params<Vec3f> d_backgroundColor;

	core::Params<core::ListOption<std::string> > d_renderingSize;
	bool m_open;
	GLuint m_frameBuff;
	GLuint m_depthBuff;

	GLuint m_imageTexture;
	ImVec2 m_lastScreenSize;
	ImVec2 m_currScreenSize;

	bool m_mouseClicked;
	bool m_init;

};

}


#pragma once

#include <GL/glew.h>
#include <GL/gl.h>
#include <GL/glu.h>

#include <assist/core/type/Vec.h>
#include <assist/gl/visual/VisualFactory.h>
#include <assist/core/Context.h>
#include <assist/gl/camera/BaseCamera.h>
#include <assist/gl/camera/CameraFactory.h>

namespace assist::gl {

class GLRendering {
public:

    GLRendering() {
        m_camera = CameraFactory::createCamera(CameraFactory::getRegisteredKeys()[0]);
    }

    void initVisual() {
		static	 GLfloat	specref[4];
        static	 GLfloat	ambientLight[4];
        static	 GLfloat	diffuseLight[4];
        static	 GLfloat	specular[4];
        static	 GLfloat	lightPosition[4];
//        , lightPosition2[4];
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
	}

    void clear() {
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
	}

    inline void draw(assist::core::Context * ctx) {
        if (! m_camera) {
            std::cerr << "No camera in the opengl render ==> nothing to do ... " << std::endl;
            return;
        }

        auto models = collectVisualModelFromContext(ctx);
        computeBBox(models);

        renderObjects(models);
	}

    void setCamera(BaseCamera::SPtr c) {
        c->set(m_camera.get());//store previous position
        m_camera = c;
    }

    inline void mouseLeftPressed() {
        if (m_camera)
            m_camera->mouseLeftPressed();
    }

    void mouseRightPressed() {
        if (m_camera)
            m_camera->mouseRightPressed();
    }

    void mouseLeftReleased() {
        if (m_camera)
            m_camera->mouseLeftReleased();
    }

    void mouseRightReleased() {
        if (m_camera)
            m_camera->mouseRightReleased();
    }

    void mouseMoveEvent(int x, int y) {
        if (m_camera)
            m_camera->mouseMoveEvent(x,y);
    }

    void wheelEvent(double delta,bool ctrlPressed) {
        if (m_camera)
            m_camera->wheelEvent(delta,ctrlPressed);
    }

    void rotateCamera(int dx, int dy) {
        if (m_camera)
            m_camera->rotateCamera(dx,dy);
    }

    void translateCamera(int dx, int dy) {
        if (m_camera)
            m_camera->translateCamera(dx,dy);
    }

    void zoomCamera(int dy) {
        if (m_camera)
            m_camera->zoomCamera(dy);
    }

    void setViewPort(unsigned x,unsigned y) {
        if (m_camera)
            m_camera->setViewPort(x,y);
    }

    inline Vec3d getCameraPos() { return m_camera->getPosition(); }

    inline Quat getCameraOri() { return m_camera->getOrientation(); }

    inline void setCameraPos(const Vec3d & p) { m_camera->setPosition(p); }

    inline void setCameraOri(const Quat & q) { m_camera->setOrientation(q); }

    inline void resetView() {
        if (m_camera)
            m_camera->resetCamera();
    }

private:

    inline std::vector<BaseVisualModel*> collectVisualModelFromContext(assist::core::Context * ctx) {
        std::vector<BaseVisualModel*> res;
        for(auto it = ctx->getData().begin(); it!=ctx->getData().end(); ++it) {
            if(BaseVisualModel* visuModelCont = (*it)->internalData().get<BaseVisualModel>()) {
                res.push_back(visuModelCont);
            } else if (BaseVisualModel* visuModel = assist::gl::VisualFactory::getFactory()->create(*it) ) {
                (*it)->internalData().set<BaseVisualModel>(visuModel);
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
                    (*it)->internalData().set<BaseVisualModel>(visuModel);
                    res.push_back(visuModel);
                }
            }
        }

        return res;
    }

    inline void renderObjects(const std::vector<BaseVisualModel*> & models) {
        m_camera->draw();

        for(auto it = models.cbegin(); it!=models.cend(); ++it) {
            (*it)->draw(m_camera.get());
        }
    }

    inline void computeBBox(const std::vector<BaseVisualModel*> & models) {
        m_camera->clearBBox();
        for(auto it = models.cbegin(); it!=models.cend(); ++it) {
            (*it)->computeBBox(m_camera.get());
        }
    }



private:
    BaseCamera::SPtr m_camera;

};

}


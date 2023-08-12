#pragma once

#include <GL/glew.h>
#include <GL/gl.h>
#include <GL/glu.h>

#include <assist/core/type/Vec.h>
#include <assist/gl/visual/VisualFactory.h>
#include <assist/core/Context.h>
#include <assist/gl/camera/BaseCamera.h>
#include <assist/gl/camera/CameraFactory.h>
#include <assist/gl/interaction/BaseInteraction.h>
#include <assist/gl/interaction/InteractionFactory.h>


namespace assist::gl {

class GLContext {
public:

    GLContext(assist::core::Context * ctx)
    : m_camera(NULL)
    , m_interaction(NULL)
    , m_context(ctx) {
        if (! CameraFactory::getMap().empty())
            setCamera(CameraFactory::getMap().cbegin()->second->create());

        if (! InteractionFactory::getMap().empty())
            setInteraction(InteractionFactory::getMap().cbegin()->second->create());
    }

    const std::set<BaseVisualModel*> & getVisualModelFromContext() { return m_models; }

    static void initVisual() {
        static	 GLfloat	specref[4];
        static	 GLfloat	ambientLight[4];
        static	 GLfloat	diffuseLight[4];
        static	 GLfloat	specular[4];
//        static	 GLfloat	lightPosition[4];
//        , lightPosition2[4];
        static	 GLfloat	lmodel_ambient[]	= {0.0f, 0.0f, 0.0f, 0.0f};
        static	 GLfloat	lmodel_twoside[]	= {GL_FALSE};
        static	 GLfloat	lmodel_local[]		= {GL_FALSE};

//        lightPosition[0] = -0.7f;
//        lightPosition[1] = 0.3f;
//        lightPosition[2] = 0.0f;
//        lightPosition[3] = 1.0f;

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
//        glLightfv(GL_LIGHT1, GL_POSITION, lightPosition);


        // Enable color tracking
        glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

        // All materials hereafter have full specular reflectivity with a high shine
        glMaterialfv(GL_FRONT, GL_SPECULAR, specref);
        glMateriali(GL_FRONT, GL_SHININESS, 128);

        glShadeModel(GL_SMOOTH);


        glEnableClientState(GL_VERTEX_ARRAY);


        glEnable(GL_NORMALIZE);
        glEnable(GL_BLEND);
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        glDepthFunc(GL_LEQUAL);
    }

    BaseCamera::SPtr getCamera() {
        return m_camera;
    }

    void resetCamera() {
        if (m_camera)
            m_camera->resetCamera();
    }

    void setCamera(BaseCamera::SPtr c) {
        if (c==NULL) return;

        if (m_camera) {
            c->set(m_camera.get());//store previous position
        }

        m_camera = c;
        m_camera->setContext(this);
        update();
    }

    void setInteraction(BaseInteraction::SPtr c) {
        if (c==NULL) return;

        m_interaction = c;
        c->setContext(this);
    }

    inline void mouseLeftPressed() {
        if (m_camera)
            m_camera->mouseLeftPressed();
    }

    void wheelEvent(double delta,bool ctrlPressed) {
        if (m_interaction)
            m_interaction->wheelEvent(delta,ctrlPressed);
    }

    void mouseRightPressed() {
        if (m_interaction)
            m_interaction->mouseRightPressed();
    }

    void mouseLeftReleased() {
        if (m_interaction)
            m_interaction->mouseLeftReleased();
    }

    void mouseRightReleased() {
        if (m_interaction)
            m_interaction->mouseRightReleased();
    }

    void mouseMoveEvent(int x, int y) {
        if (m_interaction)
            m_interaction->mouseMoveEvent(x,y);
    }

    BaseCamera::SPtr createCamera(unsigned id) {
//        if (id < CameraFactory::getRegisteredKeys().size())
//            return CameraFactory::createCamera(CameraFactory::getRegisteredKeys()[id]);
//        auto it = m_avail_camera.begin();
//        id -= CameraFactory::getRegisteredKeys().size();
//        while (id>0) it++;
//        return *it;

        if (id<m_camera_creator.size())
            return m_camera_creator[id]();
        return NULL;
    }

//    std::vector<std::string> getCameraAvalaible() {
//        std::vector<std::string> res = CameraFactory::getRegisteredKeys();
//        for (auto it=m_avail_camera.cbegin();it!=m_avail_camera.cend();it++) {
//            res.push_back((*it)->getName());
//        }

//        return res;
//    }

    void update() {
        m_models.clear();

        if (m_camera)
            m_models.insert(m_camera.get());

//        for(auto it = m_context->getDatas().begin(); it!=m_context->getDatas().end(); ++it) {
//            BaseVisualModel* visuModelCont = (*it)->internalData().get<BaseVisualModel>();
//            if (! visuModelCont) {
//                if (BaseVisualModel* visuModel = assist::gl::VisualFactory::getFactory()->create(*it) ) {
//                    (*it)->internalData().set<BaseVisualModel>(visuModel);
//                    m_models.insert(visuModel);
//                }
//            } else m_models.insert(visuModelCont);
//        }

        for(auto it_task = m_context->getTasks().begin(); it_task!=m_context->getTasks().end(); ++it_task) {
            //Shouldn't we try to draw tasks as well ?
            BaseVisualModel* visuModelCont = (*it_task)->internalData().get<BaseVisualModel>();
            if (! visuModelCont) {
                if (BaseVisualModel* visuModel = assist::gl::VisualFactory::getFactory()->create((*it_task))) {
                    (*it_task)->internalData().set<BaseVisualModel>(visuModel);
                    m_models.insert(visuModel);
                }
            } else m_models.insert(visuModelCont);

//            for (auto it=(*it_task)->getOutputData().cbegin();it!=(*it_task)->getOutputData().cend();it++) {
//                BaseVisualModel* visuModelCont = (*it)->internalData().get<BaseVisualModel>();
//                if(! visuModelCont) {
//                    if (BaseVisualModel* visuModel = assist::gl::VisualFactory::getFactory()->create(*it) ) {
//                        (*it)->internalData().set<BaseVisualModel>(visuModel);
//                        m_models.insert(visuModel);
//                    }
//                } else m_models.insert(visuModelCont);
//            }
        }

        m_camera_key.clear();
        m_camera_creator.clear();
        for (auto it=CameraFactory::getMap().cbegin();it!=CameraFactory::getMap().cend();it++) {
            m_camera_key.push_back(it->first);
            CameraFactory::BaseCreator * c = it->second.get();
            m_camera_creator.push_back([c](){ return c->create(); });
        }

        for(auto it_task = m_context->getTasks().begin(); it_task!=m_context->getTasks().end(); ++it_task) {
            if (std::shared_ptr<CameraContainer> c = std::dynamic_pointer_cast<CameraContainer>(*it_task)) {
                c->setCameraNode(*it_task);
                m_camera_key.push_back(c->getCamera()->getName());
                m_camera_creator.push_back([c]{ return c->getCamera(); });
            }
        }

        computeBBox();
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

    void draw() {
        if (! m_camera) return;

        m_camera->preDrawScene();

        for(auto it = m_models.cbegin(); it!=m_models.cend(); ++it) {
            if ((*it)->d_show.getValue())
                (*it)->draw(m_camera.get());
        }

        m_camera->postDrawScene();
    }

    const std::vector<std::string> & getCameraKeys(){
        return m_camera_key;
    }

    double getSimulationSize() const { return m_simulation_bbox.norm(); }

    void clearBBox() { m_simulation_bbox.clear(); }

    inline assist::gl::BoundingBox & getBBox() { return m_simulation_bbox; }

    virtual Vec2i getViewPort() const {return m_viewPort;}

    virtual void setViewPort(unsigned x,unsigned y) { m_viewPort = Vec2i(x,y); }

    virtual Vec2i getScreenSize() const {return m_screenSize;}

    virtual void setScreenSize(unsigned x,unsigned y) { m_screenSize = Vec2i(x,y); }

private:
    BaseCamera::SPtr m_camera;
    BaseInteraction::SPtr m_interaction;
    assist::core::Context * m_context;

    std::set<BaseVisualModel*> m_models;

    std::vector<std::string> m_camera_key;    
    std::vector<std::function<BaseCamera::SPtr()>> m_camera_creator;

    assist::gl::BoundingBox m_simulation_bbox;
    Vec2i m_viewPort,m_screenSize;

    inline void computeBBox() {
        if (m_camera == NULL) return;

        m_simulation_bbox.clear();
        for(auto it = m_models.cbegin(); it!=m_models.cend(); ++it) {
            if ((*it)->d_show.getValue())
                (*it)->computeBBox(m_simulation_bbox);
        }
    }


};

}


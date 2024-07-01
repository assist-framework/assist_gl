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

class SceneLights {
public:

    struct LighParams {
        LighParams(GLenum e)
        : lightnum(e)
        , use(false)
        , draw(false) {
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
        }

        GLfloat	ambientLight[4];
        GLfloat	diffuseLight[4];
        GLfloat	specular[4];
        GLfloat	lightPosition[4];
        GLenum lightnum;
        bool use;
        bool draw;
    };

    SceneLights()
    : m_lights{LighParams(GL_LIGHT0),
               LighParams(GL_LIGHT1),
               LighParams(GL_LIGHT2),
               LighParams(GL_LIGHT3),
               LighParams(GL_LIGHT4),
               LighParams(GL_LIGHT5),
               LighParams(GL_LIGHT6),
               LighParams(GL_LIGHT7)} {
        m_lmodel_ambient[0] = 0.0f;
        m_lmodel_ambient[1] = 0.0f;
        m_lmodel_ambient[2] = 0.0f;
        m_lmodel_ambient[3] = 1.0f;

//        m_lmodel_twoside[0] = GL_FALSE;
//        m_lmodel_local[0] = GL_FALSE;

//        m_specref[0] = 1.0f;
//        m_specref[1] = 1.0f;
//        m_specref[2] = 1.0f;
//        m_specref[3] = 1.0f;
    }

    LighParams & getLights(unsigned i) { return m_lights[i]; }

    void add_light() {
        for (unsigned i=0;i<8;i++) {
            if (! m_lights[i].use) {
                m_lights[i].use = true;
                return;
            }
        }
    }

    LighParams m_lights[8];
    GLfloat	m_lmodel_ambient[4];
//    GLfloat	m_lmodel_twoside[1];
//    GLfloat	m_lmodel_local[1];
//    GLfloat	m_specref[4];
};

class GLContext : public core::InternalDataContainer::InternalData {
    friend class BaseCamera;
public:

    typedef std::shared_ptr<GLContext> SPtr;

//    GLContext()
//    : m_camera(NULL)
//    , m_interaction(NULL)
//    , m_show_axis(false)
//    , m_show_bbox(false)
//    {
//        setCamera(CameraFactory::createCamera(0));

//        if (! InteractionFactory::getMap().empty())
//            setInteraction(InteractionFactory::getMap().cbegin()->second->create());

//        update();
//    }

    static GLContext::SPtr getGlContext() {
        return core::Context::getRootContext()->internalData().get_or_create<GLContext>();
    }

    static const std::vector<BaseVisualModel::WPtr> & getVisualModelFromContext() {
        return getGlContext()->m_models;
    }



//    BaseCamera::SPtr getCamera() {
//        return m_camera;
//    }

//    void resetCamera() {
//        if (m_camera)
//            m_camera->resetCamera();
//    }

//    void setCamera(BaseCamera::SPtr c) {
//        if (c==NULL) return;

//        if (m_camera) {
//            c->set(m_camera.get());//store previous position
//        }

//        m_camera = c;
//        m_camera->setContext(this);
//        update();
//    }

//    void setInteraction(BaseInteraction::SPtr c) {
//        if (c==NULL) return;

//        m_interaction = c;
//        c->setContext(this);
//    }

//    inline void mouseLeftPressed(int x, int y) {
//        m_selected_models.clear();

//        if (m_interaction)
//            m_interaction->mouseLeftPressed(x,y);
//    }

//    void wheelEvent(double delta,bool ctrlPressed) {
//        if (m_interaction)
//            m_interaction->wheelEvent(delta,ctrlPressed);
//    }

//    void mouseRightPressed(int x, int y) {
//        if (m_interaction)
//            m_interaction->mouseRightPressed(x,y);
//    }

//    void mouseLeftReleased() {
//        if (m_interaction)
//            m_interaction->mouseLeftReleased();
//    }

//    void mouseRightReleased() {
//        if (m_interaction)
//            m_interaction->mouseRightReleased();
//    }

//    void mouseMoveEvent(int x, int y) {
//        if (m_interaction)
//            m_interaction->mouseMoveEvent(x,y);
//    }

//    BaseCamera::SPtr createCamera(unsigned id) {
////        if (id < CameraFactory::getRegisteredKeys().size())
////            return CameraFactory::createCamera(CameraFactory::getRegisteredKeys()[id]);
////        auto it = m_avail_camera.begin();
////        id -= CameraFactory::getRegisteredKeys().size();
////        while (id>0) it++;
////        return *it;

//        if (id<m_camera_creator.size())
//            return m_camera_creator[id]();

//        return NULL;
//    }


////    std::vector<std::string> getCameraAvalaible() {
////        std::vector<std::string> res = CameraFactory::getRegisteredKeys();
////        for (auto it=m_avail_camera.cbegin();it!=m_avail_camera.cend();it++) {
////            res.push_back((*it)->getName());
////        }

////        return res;
////    }

//    void update() {
//        m_models.clear();

////        if (m_camera)
////            m_models.push_back(m_camera.get());

////        for(auto it = m_context->getDatas().begin(); it!=m_context->getDatas().end(); ++it) {
////            BaseVisualModel* visuModelCont = (*it)->internalData().get<BaseVisualModel>();
////            if (! visuModelCont) {
////                if (BaseVisualModel* visuModel = assist::gl::VisualFactory::getFactory()->create(*it) ) {
////                    (*it)->internalData().set<BaseVisualModel>(visuModel);
////                    m_models.insert(visuModel);
////                }
////            } else m_models.insert(visuModelCont);
////        }



//        m_camera_key.clear();
//        m_camera_creator.clear();
//        for (unsigned it=0;it<CameraFactory::getCameraKeys().size();it++) {
//            m_camera_key.push_back(CameraFactory::getCameraKeys()[it]);
//            m_camera_creator.push_back([it](){ return CameraFactory::createCamera(it); });
//        }

//        for(auto it_task = core::Context::getRootContext()->getTasks().cbegin(); it_task!=core::Context::getRootContext()->getTasks().cend(); ++it_task) {
//            if (auto task_camera = std::dynamic_pointer_cast<gl::CameraTaskNode>(*it_task)) {
//                m_camera_key.push_back(task_camera->getName());
//                m_camera_creator.push_back([task_camera]{ return task_camera->createCamera(); });
//            }
//        }


//        computeBBox();
//    }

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

//    bool getShowAxis() { return m_show_axis; }

//    void setShowAxis(bool s) { m_show_axis = s; }

//    bool getShowBBox() { return m_show_bbox; }

//    void setShowBBox(bool s) { m_show_bbox = s; }

    void draw(BaseVisualModel::DisplayFlag * flag) {
//        if (! m_camera) return;

//        m_camera->drawScene(getViewPort(), m_simulation_bbox);

//        drawDebug();

        drawLights();

        for(auto it = m_models.cbegin(); it!=m_models.cend(); ++it) {
            BaseVisualModel::SPtr model = (*it).lock();
            if (! model) continue;
            if (! model->d_show.getValue()) continue;

            model->preDraw(flag);
        }

        for(auto it = m_models.cbegin(); it!=m_models.cend(); ++it) {
            BaseVisualModel::SPtr model = (*it).lock();
            if (! model) continue;
            if (! model->d_show.getValue()) continue;

            model->draw(flag);
        }

        for(auto it = m_models.cbegin(); it!=m_models.cend(); ++it) {
            BaseVisualModel::SPtr model = (*it).lock();
            if (! model) continue;
            if (! model->d_show.getValue()) continue;

            model->drawTransparent(flag);
        }

        for(auto it = m_models.cbegin(); it!=m_models.cend(); ++it) {
            BaseVisualModel::SPtr model = (*it).lock();
            if (! model) continue;
            if (! model->d_show.getValue()) continue;

            model->posDraw(flag);
        }
    }

//    const std::vector<std::string> & getCameraKeys(){
//        return m_camera_key;
//    }

    void drawLights() {
//        glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);

        // Set light model
//        glLightModelfv(GL_LIGHT_MODEL_LOCAL_VIEWER, m_scene_lights.m_lmodel_local);
//        glLightModelfv(GL_LIGHT_MODEL_TWO_SIDE, m_scene_lights.m_lmodel_twoside);
        glLightModelfv(GL_LIGHT_MODEL_AMBIENT, m_scene_lights.m_lmodel_ambient);
//        glLightModelfv(GL_LIGHT_MODEL_SPECULAR_VECTOR_APPLE, m_scene_lights.m_specref);



        // Enable color tracking
        glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

        // All materials hereafter have full specular reflectivity with a high shine

        glShadeModel(GL_SMOOTH);

        glEnableClientState(GL_VERTEX_ARRAY);

        glEnable(GL_NORMALIZE);
        glEnable(GL_BLEND);
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        glDepthFunc(GL_LEQUAL);

        glEnable(GL_LIGHTING);
        glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_TRUE);
        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);


        for (unsigned i=0;i<8;i++) {
            if (! m_scene_lights.getLights(i).use) continue;

            auto light = m_scene_lights.getLights(i).lightnum;
            auto & specular = m_scene_lights.getLights(i).specular;
            auto & ambientLight = m_scene_lights.getLights(i).ambientLight;
            auto & diffuseLight = m_scene_lights.getLights(i).diffuseLight;
            auto & lightPosition = m_scene_lights.getLights(i).lightPosition;
    //         Setup 'light 0'
            glLightfv(light, GL_AMBIENT, ambientLight);
            glLightfv(light, GL_DIFFUSE, diffuseLight);
            glLightfv(light, GL_SPECULAR, specular);
            glLightfv(light, GL_POSITION, lightPosition);
        }
    }


//    void drawDebug() {

//        glDisable(GL_LIGHTING);
//        for (unsigned i=0;i<8;i++) {
//            if (m_scene_lights.getLights(i).draw) {
//                glPointSize(10.0);
//                glColor4f(1.0f,0.0f,0.0f,1.0f);
//                glBegin(GL_POINTS);
//                glVertex3fv(m_scene_lights.getLights(i).lightPosition);
//                glEnd();
//            }
//        }

//        if (m_show_axis) {
//            Vector3 center(0,0,0);
//            Vector3 x(1,0,0);
//            Vector3 y(0,1,0);
//            Vector3 z(0,0,1);

//            glLineWidth(4);
//            glBegin(GL_LINES);

//            glColor4f(1.0f,0.0f,0.0f,1.0f);
//            glVertex3d(center[0],center[1],center[2]);
//            glVertex3d(x[0],x[1],x[2]);

//            glColor4f(0.0f,1.0f,0.0f,1.0f);
//            glVertex3d(center[0],center[1],center[2]);
//            glVertex3d(y[0],y[1],y[2]);

//            glColor4f(0.0f,0.0f,1.0f,1.0f);
//            glVertex3d(center[0],center[1],center[2]);
//            glVertex3d(z[0],z[1],z[2]);

//            glEnd();
//        }


//        if (m_show_bbox) {
//            glColor4f(1.0f,1.0f,1.0f,1.0f);
//            glLineWidth(4);
//            glBegin(GL_LINES);

//            glColor4f(0.0f,0.0f,1.0f,1.0f);
//            glVertex3d(m_simulation_bbox.minBBox()[0],m_simulation_bbox.minBBox()[1],m_simulation_bbox.minBBox()[2]);
//            glVertex3d(m_simulation_bbox.minBBox()[0],m_simulation_bbox.minBBox()[1],m_simulation_bbox.maxBBox()[2]);

//            glColor4f(0.0f,1.0f,0.0f,1.0f);
//            glVertex3d(m_simulation_bbox.minBBox()[0],m_simulation_bbox.minBBox()[1],m_simulation_bbox.minBBox()[2]);
//            glVertex3d(m_simulation_bbox.minBBox()[0],m_simulation_bbox.maxBBox()[1],m_simulation_bbox.minBBox()[2]);

//            glColor4f(1.0f,0.0f,0.0f,1.0f);
//            glVertex3d(m_simulation_bbox.maxBBox()[0],m_simulation_bbox.minBBox()[1],m_simulation_bbox.minBBox()[2]);
//            glVertex3d(m_simulation_bbox.minBBox()[0],m_simulation_bbox.minBBox()[1],m_simulation_bbox.minBBox()[2]);


//            glColor4f(1.0f,1.0f,1.0f,1.0f);
//            glVertex3d(m_simulation_bbox.maxBBox()[0],m_simulation_bbox.minBBox()[1],m_simulation_bbox.maxBBox()[2]);
//            glVertex3d(m_simulation_bbox.maxBBox()[0],m_simulation_bbox.minBBox()[1],m_simulation_bbox.minBBox()[2]);

//            glVertex3d(m_simulation_bbox.minBBox()[0],m_simulation_bbox.maxBBox()[1],m_simulation_bbox.minBBox()[2]);
//            glVertex3d(m_simulation_bbox.minBBox()[0],m_simulation_bbox.maxBBox()[1],m_simulation_bbox.maxBBox()[2]);

//            glVertex3d(m_simulation_bbox.maxBBox()[0],m_simulation_bbox.maxBBox()[1],m_simulation_bbox.maxBBox()[2]);
//            glVertex3d(m_simulation_bbox.maxBBox()[0],m_simulation_bbox.maxBBox()[1],m_simulation_bbox.minBBox()[2]);


//            glVertex3d(m_simulation_bbox.minBBox()[0],m_simulation_bbox.minBBox()[1],m_simulation_bbox.maxBBox()[2]);
//            glVertex3d(m_simulation_bbox.maxBBox()[0],m_simulation_bbox.minBBox()[1],m_simulation_bbox.maxBBox()[2]);


//            glVertex3d(m_simulation_bbox.minBBox()[0],m_simulation_bbox.maxBBox()[1],m_simulation_bbox.maxBBox()[2]);
//            glVertex3d(m_simulation_bbox.maxBBox()[0],m_simulation_bbox.maxBBox()[1],m_simulation_bbox.maxBBox()[2]);

//            glVertex3d(m_simulation_bbox.maxBBox()[0],m_simulation_bbox.maxBBox()[1],m_simulation_bbox.minBBox()[2]);
//            glVertex3d(m_simulation_bbox.minBBox()[0],m_simulation_bbox.maxBBox()[1],m_simulation_bbox.minBBox()[2]);


//            glVertex3d(m_simulation_bbox.maxBBox()[0],m_simulation_bbox.minBBox()[1],m_simulation_bbox.minBBox()[2]);
//            glVertex3d(m_simulation_bbox.maxBBox()[0],m_simulation_bbox.maxBBox()[1],m_simulation_bbox.minBBox()[2]);

//            glVertex3d(m_simulation_bbox.maxBBox()[0],m_simulation_bbox.minBBox()[1],m_simulation_bbox.maxBBox()[2]);
//            glVertex3d(m_simulation_bbox.maxBBox()[0],m_simulation_bbox.maxBBox()[1],m_simulation_bbox.maxBBox()[2]);

//            glVertex3d(m_simulation_bbox.minBBox()[0],m_simulation_bbox.minBBox()[1],m_simulation_bbox.maxBBox()[2]);
//            glVertex3d(m_simulation_bbox.minBBox()[0],m_simulation_bbox.maxBBox()[1],m_simulation_bbox.maxBBox()[2]);


//            glEnd();
//        }
//    }

    double getSimulationSize() const { return m_simulation_bbox.norm(); }

    void clearBBox() { m_simulation_bbox.clear(); }

    inline assist::gl::BoundingBox & getBBox() { return m_simulation_bbox; }

//    virtual Vec2i getViewPort() const {return m_viewPort;}

//    virtual void setViewPort(unsigned x,unsigned y) { m_viewPort = Vec2i(x,y); }

//    virtual Vec2i getScreenSize() const {return m_screenSize;}

//    virtual void setScreenSize(unsigned x,unsigned y) { m_screenSize = Vec2i(x,y); }

    inline void computeBBox() {
//        if (m_camera == NULL) return;

        m_simulation_bbox.clear();
        for(auto it = m_models.cbegin(); it!=m_models.cend(); ++it) {
            BaseVisualModel::SPtr model = (*it).lock();
            if (! model) continue;
//            if (! model->d_show.getValue()) continue;

            model->computeBBox(m_simulation_bbox);
        }
    }

    SceneLights & getSceneLights() { return m_scene_lights; }

    const std::set<BaseCamera*> & getAvailCamera() { return m_avail_camera; }

//    bool isSelected(BaseVisualModel::SPtr v) { return m_selected_models.find(v) != m_selected_models.cend(); }

//    void selectedModel(BaseVisualModel::SPtr v) { m_selected_models.insert(v); }

//    std::set<BaseVisualModel::SPtr> & getSelectedModel() { return m_selected_models; }

//    void fit_view_to_selection() {

//    }

private:
//    BaseCamera::SPtr m_camera;
//    BaseInteraction::SPtr m_interaction;

    std::vector<BaseVisualModel::WPtr> m_models;
    std::set<BaseCamera*> m_avail_camera;

//    std::vector<std::string> m_camera_key;
//    std::vector<std::function<BaseCamera::SPtr()>> m_camera_creator;

    assist::gl::BoundingBox m_simulation_bbox;
//    Vec2i m_viewPort,m_screenSize;
    SceneLights m_scene_lights;
//    bool m_show_axis,m_show_bbox;

    void registerCamera(BaseCamera * c) {
        m_avail_camera.insert(c);
    }

    void unRegisterCamera(BaseCamera * c) {
        m_avail_camera.erase(c);
    }
};

}


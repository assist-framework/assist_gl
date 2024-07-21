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


};

class GLContext : public core::InternalDataContainer::InternalDataWithParams {
    friend class BaseCamera;
    friend class BaseInteraction;
    friend class GLContextUpdate;
public:

    Params<bool> d_GL_CULL_FACE;
    Params<bool> d_GL_NORMALIZE;
    Params<bool> d_GL_BLEND;
    Params<bool> d_GL_DEPTH_TEST;
    Params<bool> d_GL_COLOR_MATERIAL;
    Params<bool> d_GL_LINE_SMOOTH;
    Params<bool> d_GL_MULTISAMPLE;
    Params<bool> d_GL_LIGHT_MODEL_LOCAL_VIEWER;
    Params<bool> d_GL_LIGHT_MODEL_TWO_SIDE;
    Params<bool> d_GL_LIGHT_MODEL_AMBIENT;

    Params<Vec4f> d_lmodel_ambient;
    Params<float> d_lmodel_twoside;
    Params<float> d_lmodel_local;
    Params<Vec4f> d_lmodel_specref;

    GLContext()
    : d_GL_CULL_FACE(initParams(&d_GL_CULL_FACE,false,"GL_CULL_FACE","CULL FACE"))
    , d_GL_NORMALIZE(initParams(&d_GL_NORMALIZE,false,"GL_NORMALIZE","GL NORMALIZE"))
    , d_GL_BLEND(initParams(&d_GL_BLEND,false,"GL_BLEND","GL BLEND"))
    , d_GL_DEPTH_TEST(initParams(&d_GL_DEPTH_TEST, true,"GL_DEPTH_TEST","GL DEPTH TEST"))
    , d_GL_COLOR_MATERIAL(initParams(&d_GL_COLOR_MATERIAL,false,"GL_COLOR_MATERIAL","GL COLOR MATERIAL"))
    , d_GL_LINE_SMOOTH(initParams(&d_GL_LINE_SMOOTH,false,"GL_LINE_SMOOTH","GL NORMALIZE"))
    , d_GL_MULTISAMPLE(initParams(&d_GL_MULTISAMPLE,false,"GL_MULTISAMPLE","GL MULTISAMPLE"))
    , d_GL_LIGHT_MODEL_LOCAL_VIEWER(initParams(&d_GL_LIGHT_MODEL_LOCAL_VIEWER,false,"GL_LIGHT_MODEL_LOCAL_VIEWER","GL LIGHT MODEL LOCAL VIEWER"))
    , d_GL_LIGHT_MODEL_TWO_SIDE(initParams(&d_GL_LIGHT_MODEL_TWO_SIDE,false,"GL_LIGHT_MODEL_TWO_SIDE","GL LIGHT MODEL TWO SIDE"))
    , d_GL_LIGHT_MODEL_AMBIENT(initParams(&d_GL_LIGHT_MODEL_AMBIENT,false,"GL_LIGHT_MODEL_AMBIENT","GL LIGHT MODEL AMBIENT"))

    , d_lmodel_ambient(initParams(&d_lmodel_ambient,Vec4f(0,0,0,1), "model_ambient","model_ambient"))
    , d_lmodel_twoside(initParams(&d_lmodel_twoside,0.0f,"model_twoside","model_twoside"))
    , d_lmodel_local(initParams(&d_lmodel_local,0.0f,"model_local","model_local"))
    , d_lmodel_specref(initParams(&d_lmodel_specref,Vec4f(1,1,1,1), "specref","specref"))
    {}

    typedef std::shared_ptr<GLContext> SPtr;

    static GLContext::SPtr getGlContext() {
        return core::Context::getRootContext()->internalData().get_or_create<GLContext>();
    }

    static const std::vector<BaseVisualModel::WPtr> & getVisualModelFromContext() {
        return getGlContext()->m_models;
    }

    void clear() {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glClearDepth(1.0);
//        glEnableClientState(GL_VERTEX_ARRAY);
    }



    void activateGlOptions() {
//        glEnable(GL_LIGHT0);
//        glEnable(GL_LIGHT1);
//        glEnable(GL_LIGHT2);
//        glEnable(GL_LIGHT3);
//        glEnable(GL_LIGHT4);
//        glEnable(GL_LIGHT5);
//        glEnable(GL_LIGHT6);

        (d_GL_CULL_FACE.getValue()) ? glEnable(GL_CULL_FACE) : glDisable(GL_CULL_FACE);
        (d_GL_NORMALIZE.getValue()) ? glEnable(GL_NORMALIZE) : glDisable(GL_NORMALIZE);
        (d_GL_BLEND.getValue()) ? glEnable(GL_BLEND) : glDisable(GL_BLEND);
        (d_GL_DEPTH_TEST.getValue()) ? glEnable(GL_DEPTH_TEST) : glDisable(GL_DEPTH_TEST);
        (d_GL_COLOR_MATERIAL.getValue()) ? glEnable(GL_COLOR_MATERIAL) : glDisable(GL_COLOR_MATERIAL);
        (d_GL_LINE_SMOOTH.getValue()) ? glEnable(GL_LINE_SMOOTH) : glDisable(GL_LINE_SMOOTH);
        (d_GL_MULTISAMPLE.getValue()) ? glEnable(GL_MULTISAMPLE) : glDisable(GL_MULTISAMPLE);


//        glEnable(GL_DEPTH_TEST);
//        glEnable(GL_COLOR_MATERIAL);
//        glEnable(GL_LINE_SMOOTH);
//        glEnable(GL_MULTISAMPLE);
//        glEnable(GL_LIGHTING);

//        glDepthMask(GL_TRUE);
//        glDepthFunc(GL_LEQUAL);
//        glStencilFunc(GL_NOTEQUAL, 0x1, 0x1);
//        glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);

        // Enable color tracking
//        glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

        // All materials hereafter have full specular reflectivity with a high shine

        glShadeModel(GL_SMOOTH);

//        glEnableClientState(GL_VERTEX_ARRAY);
        glEnableClientState(GL_VERTEX_ARRAY);
        glEnableClientState(GL_TEXTURE_COORD_ARRAY);
        glEnableClientState(GL_NORMAL_ARRAY);
        glEnableClientState(GL_INDEX_ARRAY);

//        glEnable(GL_LIGHT0);
//        glEnable(GL_NORMALIZE);
//        glEnable(GL_BLEND);
//        glEnable(GL_DEPTH_TEST);
//        glDepthMask(GL_TRUE);
//        glDepthFunc(GL_LEQUAL);

//        glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_FALSE);
        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

        // Set light model
        (d_GL_LIGHT_MODEL_LOCAL_VIEWER.getValue()) ? glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER, GL_TRUE) : glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER, GL_FALSE);
        (d_GL_LIGHT_MODEL_TWO_SIDE.getValue()) ? glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_TRUE) : glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_FALSE);
        if (d_GL_LIGHT_MODEL_AMBIENT.getValue()) {
            glLightModelfv(GL_LIGHT_MODEL_AMBIENT, d_lmodel_ambient.getValue().data());
            glLightModelfv(GL_LIGHT_MODEL_SPECULAR_VECTOR_APPLE, d_lmodel_specref.getValue().data());
        }
    }

    void draw(DisplayFlag * flag) {
        drawLights();
//        glDisable(GL_LIGHTING);
        activateGlOptions();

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

//            activateGlOptions();
            model->draw(flag);
        }

        for(auto it = m_models.cbegin(); it!=m_models.cend(); ++it) {
            BaseVisualModel::SPtr model = (*it).lock();
            if (! model) continue;
            if (! model->d_show.getValue()) continue;

//            activateGlOptions();
            model->drawTransparent(flag);
        }

        for(auto it = m_models.cbegin(); it!=m_models.cend(); ++it) {
            BaseVisualModel::SPtr model = (*it).lock();
            if (! model) continue;
            if (! model->d_show.getValue()) continue;

//            activateGlOptions();
            model->postDraw(flag);
        }
    }

    void drawLights() {
        glDisable(GL_LIGHTING);
        for (unsigned i=0;i<8;i++) {
            if (m_scene_lights.getLights(i).draw) {
                glPointSize(10.0);
                glColor4f(1.0f,0.0f,0.0f,1.0f);
                glBegin(GL_POINTS);
                glVertex3fv(m_scene_lights.getLights(i).lightPosition);
                glEnd();
            }
        }


//        glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);
        bool active_light = false;
        for (unsigned i=0;i<8;i++) {
            auto light = m_scene_lights.getLights(i).lightnum;

            if (! m_scene_lights.getLights(i).use) {
                glDisable(light);
                continue;
            }

            active_light = true;

            auto & specular = m_scene_lights.getLights(i).specular;
            auto & ambientLight = m_scene_lights.getLights(i).ambientLight;
            auto & diffuseLight = m_scene_lights.getLights(i).diffuseLight;
            auto & lightPosition = m_scene_lights.getLights(i).lightPosition;
    //         Setup 'light 0'
            glEnable(light);
            glLightfv(light, GL_AMBIENT, ambientLight);
            glLightfv(light, GL_DIFFUSE, diffuseLight);
            glLightfv(light, GL_SPECULAR, specular);
            glLightfv(light, GL_POSITION, lightPosition);
        }

        if (active_light) glEnable(GL_LIGHTING);
        else glDisable(GL_LIGHTING);
    }

    double getSimulationSize() const { return m_simulation_bbox.norm(); }

    inline assist::gl::BoundingBox & getBBox() { return m_simulation_bbox; }

    SceneLights & getSceneLights() { return m_scene_lights; }

    const std::set<BaseCamera*> & getAvailCamera() { return m_avail_camera; }

    const std::set<BaseInteraction*> & getAvailInteraction() { return m_avail_interaction; }


    void loadFromXml(core::helper::TreeElement::SPtr loadedInternalData) override {
        for (auto it=loadedInternalData->attributes().cbegin(); it!=loadedInternalData->attributes().cend(); it++) {
            this->setAttribute(it->first, it->second);
        }

        for (auto it=loadedInternalData->childs().cbegin();it!=loadedInternalData->childs().cend();it++) {
            if (! (*it)->Attribute("id")) {
                std::cerr << "Cannot load a visual model without id" << std::endl;
                continue;
            }

            size_t id;
            (*it)->getAttribute("id",id);
            auto node = core::Context::getRootContext()->getNode(id).lock();
            if (node == NULL) {
                std::cerr << "Cannot create visual model with id " << id << std::endl;
                continue;
            }

            BaseVisualModel::SPtr vm = VisualFactory::create(node);
            if (vm == NULL) {
                std::cerr << "Cannot create visual for type " << node->getClassName() << std::endl;
                continue;
            }

            vm->loadFromXml(*it);

            node->internalData().set<BaseVisualModel>(vm);
        }
    }

    void saveToXml(core::helper::TreeElement::SPtr currXmlElem) override {
        core::helper::TreeElement::SPtr internalDataXml = core::helper::TreeElement::create(this->getClassName());

        for (auto itdp = this->getParams().cbegin(); itdp != this->getParams().cend(); itdp++)
            internalDataXml->setAttribute((*itdp)->getName(), (*itdp)->getValueString());

        for (auto it=core::Context::getRootContext()->getNodes().cbegin();it!=core::Context::getRootContext()->getNodes().cend();it++) {
            auto vm = (*it)->internalData().get<BaseVisualModel>();
            if (vm == NULL) continue;

            core::helper::TreeElement::SPtr _elem;

            if (std::dynamic_pointer_cast<core::BaseDataNode>(*it)) {
                _elem = core::helper::TreeElement::create("DataNode");
                _elem->setAttribute("className", (*it)->getClassName());
            } else {
                _elem = core::helper::TreeElement::create((*it)->getClassName());
            }

            _elem->setAttribute("id", (*it)->getId());
            if (!(*it)->getTemplateName().empty()) _elem->setAttribute("template", (*it)->getTemplateName());
            _elem->setAttribute("name", (*it)->getName());

            vm->saveToXml(_elem);

            internalDataXml->insertEndChild(_elem);
        }

        currXmlElem->insertEndChild(internalDataXml);
    }

private:
    std::vector<BaseVisualModel::WPtr> m_models;
    std::set<BaseCamera*> m_avail_camera;
    std::set<BaseInteraction*> m_avail_interaction;

    assist::gl::BoundingBox m_simulation_bbox;
    SceneLights m_scene_lights;

};

}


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

        m_lmodel_twoside[0] = GL_FALSE;
        m_lmodel_local[0] = GL_FALSE;

        m_specref[0] = 1.0f;
        m_specref[1] = 1.0f;
        m_specref[2] = 1.0f;
        m_specref[3] = 1.0f;

        m_GL_DEPTH_TEST = true;
        m_GL_LINE_SMOOTH = true;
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
    GLfloat	m_lmodel_twoside[1];
    GLfloat	m_lmodel_local[1];
    GLfloat	m_specref[4];

    bool m_GL_CULL_FACE;
    bool m_GL_NORMALIZE;
    bool m_GL_BLEND;
    bool m_GL_DEPTH_TEST;
    bool m_GL_COLOR_MATERIAL;
    bool m_GL_LINE_SMOOTH;
    bool m_GL_MULTISAMPLE;
    bool m_GL_LIGHT_MODEL_LOCAL_VIEWER;
    bool m_GL_LIGHT_MODEL_TWO_SIDE;
    bool m_GL_LIGHT_MODEL_AMBIENT;
};

class GLContext : public core::InternalDataContainer::InternalData {
    friend class BaseCamera;
    friend class BaseInteraction;
    friend class GLContextUpdate;
public:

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

        (m_scene_lights.m_GL_CULL_FACE) ? glEnable(GL_CULL_FACE) : glDisable(GL_CULL_FACE);
        (m_scene_lights.m_GL_NORMALIZE) ? glEnable(GL_NORMALIZE) : glDisable(GL_NORMALIZE);
        (m_scene_lights.m_GL_BLEND) ? glEnable(GL_BLEND) : glDisable(GL_BLEND);
        (m_scene_lights.m_GL_DEPTH_TEST) ? glEnable(GL_DEPTH_TEST) : glDisable(GL_DEPTH_TEST);
        (m_scene_lights.m_GL_COLOR_MATERIAL) ? glEnable(GL_COLOR_MATERIAL) : glDisable(GL_COLOR_MATERIAL);
        (m_scene_lights.m_GL_LINE_SMOOTH) ? glEnable(GL_LINE_SMOOTH) : glDisable(GL_LINE_SMOOTH);
        (m_scene_lights.m_GL_MULTISAMPLE) ? glEnable(GL_MULTISAMPLE) : glDisable(GL_MULTISAMPLE);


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
        (m_scene_lights.m_GL_LIGHT_MODEL_LOCAL_VIEWER) ? glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER, GL_TRUE) : glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER, GL_FALSE);
        (m_scene_lights.m_GL_LIGHT_MODEL_TWO_SIDE) ? glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_TRUE) : glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_FALSE);
        if (m_scene_lights.m_GL_LIGHT_MODEL_AMBIENT)
            glLightModelfv(GL_LIGHT_MODEL_AMBIENT, m_scene_lights.m_lmodel_ambient);

//        glLightModelfv(GL_LIGHT_MODEL_SPECULAR_VECTOR_APPLE, m_scene_lights.m_specref);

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
        glEnable(GL_LIGHTING);

//        glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);

        for (unsigned i=0;i<8;i++) {
            auto light = m_scene_lights.getLights(i).lightnum;

            if (! m_scene_lights.getLights(i).use) {
                glDisable(light);
                continue;
            }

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
    }

    double getSimulationSize() const { return m_simulation_bbox.norm(); }

    inline assist::gl::BoundingBox & getBBox() { return m_simulation_bbox; }

    SceneLights & getSceneLights() { return m_scene_lights; }

    const std::set<BaseCamera*> & getAvailCamera() { return m_avail_camera; }

    const std::set<BaseInteraction*> & getAvailInteraction() { return m_avail_interaction; }

private:
    std::vector<BaseVisualModel::WPtr> m_models;
    std::set<BaseCamera*> m_avail_camera;
    std::set<BaseInteraction*> m_avail_interaction;

    assist::gl::BoundingBox m_simulation_bbox;
    SceneLights m_scene_lights;

};

}


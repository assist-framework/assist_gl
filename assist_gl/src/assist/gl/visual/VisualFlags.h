#pragma once

#include <assist/core/model/nodes/DataNode.h>
#include <assist/gl/type/BoundingBox.h>
#include <GL/glew.h>
#include <GL/gl.h>
#include <GL/glu.h>

namespace assist::gl {

class DisplayFlag : public core::ParamsContainer {
public:

    virtual const char * getName() = 0;

    friend inline std::istream& operator>>(std::istream& in, DisplayFlag & /*map*/)
    {
        return in;
    }

    friend inline std::ostream& operator<<(std::ostream& out, const DisplayFlag & /*map*/)
    {
        return out;
    }
};


class VisualFlags {
public:

    template<class T>
    T * get() {
        auto it = m_flags.find(typeid(T).hash_code());
        if (it == m_flags.cend()) return NULL;
        return (T*) it->second.get();
    }


    template<class T,class... Args>
    T * create(Args... args) {
        auto it = m_flags.find(typeid(T).hash_code());
        if (it != m_flags.cend()) return (T*) it->second.get();

        T * res = new T(args...);
        m_flags[typeid(T).hash_code()] = std::shared_ptr<DisplayFlag>(res);
        return res;
    }

    const std::map<size_t,std::shared_ptr<DisplayFlag> > & getFlags() { return m_flags; }

private:
    std::map<size_t,std::shared_ptr<DisplayFlag> > m_flags;
};


class GeneralFlags : public DisplayFlag {
public:

    Params<bool> d_show_axis;
    Params<bool> d_show_bbox;

    Params<bool> d_GL_CULL_FACE;
    Params<bool> d_GL_NORMALIZE;
    Params<bool> d_GL_BLEND;
    Params<bool> d_GL_DEPTH_TEST;
    Params<bool> d_GL_COLOR_MATERIAL;
    Params<bool> d_GL_LINE_SMOOTH;
    Params<bool> d_GL_MULTISAMPLE;
    Params<bool> d_WIREFRAME;
//    Params<bool> d_GL_LIGHT_MODEL_AMBIENT;

    GeneralFlags()
    : d_show_axis(initParams(&d_show_axis, false, "show_axis", "Display coordinate axes in the scene"))
    , d_show_bbox(initParams(&d_show_bbox, false, "show_bbox", "Display bounding boxes around scene objects"))
    // , d_camera_light(initParams(&d_camera_light, true, "camera_light", "Activate of not lighting"))
    , d_GL_CULL_FACE(initParams(&d_GL_CULL_FACE, false, "GL_CULL_FACE", "Enable back-face culling"))
    , d_GL_NORMALIZE(initParams(&d_GL_NORMALIZE, true, "GL_NORMALIZE", "Automatically normalize normal vectors"))
    , d_GL_BLEND(initParams(&d_GL_BLEND, false, "GL_BLEND", "Enable blending (for transparency)"))
    , d_GL_DEPTH_TEST(initParams(&d_GL_DEPTH_TEST, true, "GL_DEPTH_TEST", "Enable depth testing"))
    , d_GL_COLOR_MATERIAL(initParams(&d_GL_COLOR_MATERIAL, false, "GL_COLOR_MATERIAL", "Allow material colors to be set via glColor"))
    , d_GL_LINE_SMOOTH(initParams(&d_GL_LINE_SMOOTH, false, "GL_LINE_SMOOTH", "Enable anti-aliasing for lines"))
    , d_GL_MULTISAMPLE(initParams(&d_GL_MULTISAMPLE, false, "GL_MULTISAMPLE", "Enable multisampling for smoother rendering"))

    , d_WIREFRAME(initParams(&d_WIREFRAME, false, "WIREFRAME", "Enable wireframe rendering"))
    {}

    const char * getName() override { return "General"; }

    void activateGlOptions() {
        glShadeModel(GL_SMOOTH);

        glEnableClientState(GL_VERTEX_ARRAY);
        glEnableClientState(GL_TEXTURE_COORD_ARRAY);
        glEnableClientState(GL_NORMAL_ARRAY);
        glEnableClientState(GL_INDEX_ARRAY);

        (d_GL_CULL_FACE.getValue()) ? glEnable(GL_CULL_FACE) : glDisable(GL_CULL_FACE);
        (d_GL_BLEND.getValue()) ? glEnable(GL_BLEND) : glDisable(GL_BLEND);
        (d_GL_DEPTH_TEST.getValue()) ? glEnable(GL_DEPTH_TEST) : glDisable(GL_DEPTH_TEST);
        (d_GL_LINE_SMOOTH.getValue()) ? glEnable(GL_LINE_SMOOTH) : glDisable(GL_LINE_SMOOTH);
        (d_GL_MULTISAMPLE.getValue()) ? glEnable(GL_MULTISAMPLE) : glDisable(GL_MULTISAMPLE);

        (d_WIREFRAME.getValue()) ? glPolygonMode(GL_FRONT_AND_BACK, GL_LINE) : glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        // glFrontFace(GL_CCW);  // Anti-horaire = face avant (défaut)
        // glFrontFace(GL_CW);  // Horaire = face avant

        // glMatrixMode(GL_MODELVIEW);
        // glLoadIdentity(); // Pas de transformation
    }

    void preDraw() {
        if (d_GL_NORMALIZE.getValue()) {
            glEnable(GL_NORMALIZE);
        } else {
            glDisable(GL_NORMALIZE);
        }

        if (d_GL_COLOR_MATERIAL.getValue()) {
            glEnable(GL_COLOR_MATERIAL);
            glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
        } else {
            glDisable(GL_COLOR_MATERIAL);
        }
    }


    void postDraw(const BoundingBox & bbox) {
        glDisable(GL_LIGHTING);

        if (d_show_axis.getValue()) {
            Vector3 center(0,0,0);
            Vector3 x(1,0,0);
            Vector3 y(0,1,0);
            Vector3 z(0,0,1);

            glLineWidth(4);
            glBegin(GL_LINES);

            glColor4f(1.0f,0.0f,0.0f,1.0f);
            glVertex3d(center[0],center[1],center[2]);
            glVertex3d(x[0],x[1],x[2]);

            glColor4f(0.0f,1.0f,0.0f,1.0f);
            glVertex3d(center[0],center[1],center[2]);
            glVertex3d(y[0],y[1],y[2]);

            glColor4f(0.0f,0.0f,1.0f,1.0f);
            glVertex3d(center[0],center[1],center[2]);
            glVertex3d(z[0],z[1],z[2]);

            glEnd();
        }

        if (d_show_bbox.getValue()) {
            glColor4f(1.0f,1.0f,1.0f,1.0f);
            glLineWidth(4);
            glBegin(GL_LINES);

            glColor4f(0.0f,0.0f,1.0f,1.0f);
            glVertex3d(bbox.minBBox()[0],bbox.minBBox()[1],bbox.minBBox()[2]);
            glVertex3d(bbox.minBBox()[0],bbox.minBBox()[1],bbox.maxBBox()[2]);

            glColor4f(0.0f,1.0f,0.0f,1.0f);
            glVertex3d(bbox.minBBox()[0],bbox.minBBox()[1],bbox.minBBox()[2]);
            glVertex3d(bbox.minBBox()[0],bbox.maxBBox()[1],bbox.minBBox()[2]);

            glColor4f(1.0f,0.0f,0.0f,1.0f);
            glVertex3d(bbox.maxBBox()[0],bbox.minBBox()[1],bbox.minBBox()[2]);
            glVertex3d(bbox.minBBox()[0],bbox.minBBox()[1],bbox.minBBox()[2]);


            glColor4f(1.0f,1.0f,1.0f,1.0f);
            glVertex3d(bbox.maxBBox()[0],bbox.minBBox()[1],bbox.maxBBox()[2]);
            glVertex3d(bbox.maxBBox()[0],bbox.minBBox()[1],bbox.minBBox()[2]);

            glVertex3d(bbox.minBBox()[0],bbox.maxBBox()[1],bbox.minBBox()[2]);
            glVertex3d(bbox.minBBox()[0],bbox.maxBBox()[1],bbox.maxBBox()[2]);

            glVertex3d(bbox.maxBBox()[0],bbox.maxBBox()[1],bbox.maxBBox()[2]);
            glVertex3d(bbox.maxBBox()[0],bbox.maxBBox()[1],bbox.minBBox()[2]);


            glVertex3d(bbox.minBBox()[0],bbox.minBBox()[1],bbox.maxBBox()[2]);
            glVertex3d(bbox.maxBBox()[0],bbox.minBBox()[1],bbox.maxBBox()[2]);


            glVertex3d(bbox.minBBox()[0],bbox.maxBBox()[1],bbox.maxBBox()[2]);
            glVertex3d(bbox.maxBBox()[0],bbox.maxBBox()[1],bbox.maxBBox()[2]);

            glVertex3d(bbox.maxBBox()[0],bbox.maxBBox()[1],bbox.minBBox()[2]);
            glVertex3d(bbox.minBBox()[0],bbox.maxBBox()[1],bbox.minBBox()[2]);


            glVertex3d(bbox.maxBBox()[0],bbox.minBBox()[1],bbox.minBBox()[2]);
            glVertex3d(bbox.maxBBox()[0],bbox.maxBBox()[1],bbox.minBBox()[2]);

            glVertex3d(bbox.maxBBox()[0],bbox.minBBox()[1],bbox.maxBBox()[2]);
            glVertex3d(bbox.maxBBox()[0],bbox.maxBBox()[1],bbox.maxBBox()[2]);

            glVertex3d(bbox.minBBox()[0],bbox.minBBox()[1],bbox.maxBBox()[2]);
            glVertex3d(bbox.minBBox()[0],bbox.maxBBox()[1],bbox.maxBBox()[2]);


            glEnd();
        }
    }
};


class LightFlags : public DisplayFlag {
public:

    #define N_LIGHT 8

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
                lightPosition[3] = 0.0f;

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

                attenuation = 0.0;
            }

            Vec4f ambientLight;
            Vec4f diffuseLight;
            Vec4f specular;
            Vec4f lightPosition;
            float attenuation;
            GLenum lightnum;
            bool use;
            bool draw;
        };

        SceneLights()
        : m_lights{LighParams(GL_LIGHT0),LighParams(GL_LIGHT1),LighParams(GL_LIGHT2),LighParams(GL_LIGHT3),
                   LighParams(GL_LIGHT4),LighParams(GL_LIGHT5),LighParams(GL_LIGHT6),LighParams(GL_LIGHT7)} {
            m_lights[0].use = true;
            m_lights[0].lightPosition[0] = 0.0f;
            m_lights[0].lightPosition[1] = 0.0f;
            m_lights[0].lightPosition[2] = 0.0f;
            m_lights[0].lightPosition[3] = 1.0f;
        }

        const LighParams & getLights(unsigned i) const { return m_lights[i]; }

        LighParams & getLights(unsigned i) { return m_lights[i]; }

        void add_light() {
            for (unsigned i=0;i<8;i++) {
                if (! m_lights[i].use) {
                    m_lights[i].use = true;
                    return;
                }
            }
        }

        friend inline std::istream& operator >> ( std::istream& in, SceneLights & ) { return in; }

        friend inline std::ostream& operator << (std::ostream& out, const SceneLights &) { return out; }

    private:
        LighParams m_lights[N_LIGHT];
    };


    // Params<bool> d_camera_light;

    Params<Vec4f> d_lmodel_ambient;
    Params<float> d_lmodel_twoside;
    Params<float> d_lmodel_local;
    Params<bool> d_GL_LIGHT_MODEL_TWO_SIDE;
//    Params<Vec4f> d_lmodel_specref;
    Params<bool> d_GL_LIGHT_MODEL_LOCAL_VIEWER;

    Params<SceneLights> d_scene_lights;

    LightFlags()
    : d_lmodel_ambient(initParams(&d_lmodel_ambient, Vec4f(0.f, 0.f, 0.f, 1.f), "lmodel_ambient", "Global ambient light color"))
    , d_lmodel_twoside(initParams(&d_lmodel_twoside, 0.0f, "lmodel_twoside", "Whether to apply lighting to both sides of surfaces"))
    , d_lmodel_local(initParams(&d_lmodel_local, 0.0f, "lmodel_local", "Use local viewer model for specular reflection"))
//    , d_lmodel_specref(initParams(&d_lmodel_specref, Vec4f(1.f, 1.f, 1.f, 1.f), "lmodel_specref", "Global specular reflection color"))
    , d_GL_LIGHT_MODEL_TWO_SIDE(initParams(&d_GL_LIGHT_MODEL_TWO_SIDE, false, "GL_LIGHT_MODEL_TWO_SIDE", "Enable two-sided lighting"))
    , d_GL_LIGHT_MODEL_LOCAL_VIEWER(initParams(&d_GL_LIGHT_MODEL_LOCAL_VIEWER, false, "GL_LIGHT_MODEL_LOCAL_VIEWER", "Use local viewer lighting model"))
    , d_scene_lights(initParams(&d_scene_lights, "scene_lights", "Lighting configuration for the scene"))
    {}

    const char * getName() override { return "Light"; }

    void preDraw() {
        if (d_GL_LIGHT_MODEL_TWO_SIDE.getValue()) {
            glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_TRUE);
        } else {
            glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_FALSE);
        }

        // std::cout << d_lmodel_ambient.getValue() << std::endl;
        glLightModelfv(GL_LIGHT_MODEL_AMBIENT, d_lmodel_ambient.getValue().data());

        // if (d_camera_light.getValue()) {
        //     glEnable(GL_LIGHT0);     // Activer une lumière (LIGHT0)

        //     // Couleurs de la lumière 0
        //     GLfloat lightAmbient[]  = { 0.2f, 0.2f, 0.2f, 1.0f };  // Ambiant local
        //     GLfloat lightDiffuse[]  = { 0.8f, 0.8f, 0.8f, 1.0f };  // Lumière diffuse
        //     GLfloat lightSpecular[] = { 0.0f, 0.0f, 0.0f, 1.0f };  // Pas de spéculaire
        //     GLfloat lightPosition[] = { 0.0f, 0.0f, -1.0f, 0.0f };  // Directionnelle (z vers l'écran)

        //     glLightfv(GL_LIGHT0, GL_AMBIENT,  lightAmbient);
        //     glLightfv(GL_LIGHT0, GL_DIFFUSE,  lightDiffuse);
        //     glLightfv(GL_LIGHT0, GL_SPECULAR, lightSpecular);
        //     glLightfv(GL_LIGHT0, GL_POSITION, lightPosition);
        // } else {
        //     glDisable(GL_LIGHT0);     // Activer une lumière (LIGHT0)
        // }

        for (unsigned i=0;i<N_LIGHT;i++) {
            auto light = d_scene_lights.getValue().getLights(i).lightnum;

            if (! d_scene_lights.getValue().getLights(i).use) {
                glDisable(light);
            } else {
                glEnable(light);
            }
        }

        for (unsigned i=0;i<N_LIGHT;i++) {
            if (! d_scene_lights.getValue().getLights(i).use) continue;

            auto light_pos = d_scene_lights.getValue().getLights(i).lightPosition.data();
            // if (light_pos[3] != 1.0) continue;

            auto ambient = d_scene_lights.getValue().getLights(i).ambientLight.data();
            auto diffuse = d_scene_lights.getValue().getLights(i).diffuseLight.data();
            auto specular = d_scene_lights.getValue().getLights(i).specular.data();
            auto attenuation = d_scene_lights.getValue().getLights(i).attenuation;

            auto light = d_scene_lights.getValue().getLights(i).lightnum;
            glLightfv(light, GL_POSITION, light_pos);
            glLightfv(light, GL_AMBIENT, ambient);
            glLightfv(light, GL_DIFFUSE, diffuse);
            glLightfv(light, GL_SPECULAR, specular);
            glLightf( light, GL_LINEAR_ATTENUATION, attenuation);
        }
    }

    void postDraw() {
        glDisable(GL_LIGHTING);

        for (unsigned i=0;i<8;i++) {
            if (d_scene_lights.getValue().getLights(i).draw) {
                glPointSize(10.0);
                glColor4f(1.0f,0.0f,0.0f,1.0f);
                glBegin(GL_POINTS);
                glVertex3fv(d_scene_lights.getValue().getLights(i).lightPosition.data());
                glEnd();
            }
        }
    }
};

}


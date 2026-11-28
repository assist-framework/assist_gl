#pragma once

#include <assist/core/model/nodes/DataNode.h>
#include <assist/core/model/Context.h>
#include <assist/core/type/Quat.h>
#include <assist/core/type/RigidTypes.h>
#include <assist/gl/type/BoundingBox.h>

#include <assist/gl/OpenGL.h>

#include <algorithm>
#include <array>
#include <iomanip>
#include <map>
#include <string>
#include <utility>
#include <cstdint>
#include <cmath>
#include <vector>

namespace assist::gl {

class DisplayFlag : public core::InternalData {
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


class BaseVisualModel;

class VisualFlags : public core::InternalDataOwner {
public:

    /*
     * Normal rendering pass:
     * every rendered BaseVisualModel gets a stencil ID in [1,255].
     * 0 is reserved for the background.
     */
    std::vector<BaseVisualModel *> * pickModels = nullptr;

    /*
     * Selection-mask pass:
     * only selected BaseVisualModels render and they all write stencil value 1.
     *
     * The pass deliberately ignores the depth buffer. It is used only to build
     * the 2D silhouette from which the outline is extracted.
     */
    bool selectionMaskPass = false;

    // Separate, opt-in light-depth pass. Unlike selectionMaskPass it draws
    // all opaque shadow casters without touching picking or scene geometry.
    bool shadowPass = false;

    template<class T>
    inline T * get() { return m_internal_data.get_or_create<T>(); }
};


// Models declare categories by name; the viewer consolidates them by key.
struct VisualCategory {
    std::string name;
    bool enabledByDefault = true;
};

// Serialize user preferences separately from defaults supplied by plugins.
struct ModelCategoryOverrides {
    std::map<std::string, bool> values;

    friend std::ostream& operator<<(std::ostream& out, const ModelCategoryOverrides& state) {
        out << state.values.size();
        for (const auto& entry : state.values)
            out << ' ' << std::quoted(entry.first) << ' ' << entry.second;
        return out;
    }

    friend std::istream& operator>>(std::istream& in, ModelCategoryOverrides& state) {
        size_t count = 0;
        if (!(in >> count)) return in;
        std::map<std::string, bool> values;
        for (size_t i = 0; i < count; ++i) {
            std::string name;
            bool visible = false;
            if (!(in >> std::quoted(name) >> visible)) return in;
            values[name] = visible;
        }
        state.values = std::move(values);
        return in;
    }
};

class ModelDisplayFlags : public DisplayFlag {
public:
    // Common visibility gate for every ordinary ASSIST visual model.  Plugin
    // renderers may require it as well when they participate in the same view.
    static constexpr const char* DEFAULT_VISUAL_CATEGORY = "ASSIST/Visual";

    Params<ModelCategoryOverrides> d_categories;

    ModelDisplayFlags()
        : d_categories(_init(ModelCategoryOverrides{}, "categories",
                             "Visual category visibility overrides"))
    {}

    const char* getName() override { return "Categories"; }

    // Rebuilt for each view from the currently live visual models.
    void resetRegisteredCategories() { m_defaults.clear(); }

    void registerCategory(const VisualCategory& category) {
        if (category.name.empty()) return;
        auto [it, inserted] = m_defaults.emplace(category.name, category.enabledByDefault);
        // For conflicting defaults, false wins regardless of visit order.
        if (!inserted) it->second = it->second && category.enabledByDefault;

        // Slash-separated names form a plugin-owned hierarchy. Parents are
        // viewer categories, not new model requirements, and therefore default
        // to enabled unless a plugin explicitly registers a stricter default.
        for (std::size_t slash = category.name.find('/');
             slash != std::string::npos;
             slash = category.name.find('/', slash + 1)) {
            if (slash != 0) m_defaults.emplace(category.name.substr(0, slash), true);
        }
    }

    const std::map<std::string, bool>& registeredCategories() const { return m_defaults; }

    bool isDirectlyEnabled(const std::string& name, bool fallback = true) const {
        if (name.empty()) return true;
        const auto& overrides = d_categories.getValue().values;
        if (auto it = overrides.find(name); it != overrides.end())
            return it->second;
        if (auto it = m_defaults.find(name); it != m_defaults.end())
            return it->second;
        return fallback;
    }

    bool isEnabled(const VisualCategory& category) const {
        if (category.name.empty()) return true;

        // A disabled parent hides all of its descendants. Child preferences
        // remain stored so restoring the parent restores the previous detail.
        for (std::size_t slash = category.name.find('/');
             slash != std::string::npos;
             slash = category.name.find('/', slash + 1)) {
            if (slash != 0 &&
                !isDirectlyEnabled(category.name.substr(0, slash), true))
                return false;
        }
        return isDirectlyEnabled(category.name, category.enabledByDefault);
    }

    void setEnabled(const std::string& name, bool enabled) {
        if (name.empty()) return;
        auto state = d_categories.getValue();
        state.values[name] = enabled;
        d_categories.setValue(state);
    }

    // One state change for a group operation, not one callback per category.
    void setAllEnabled(bool enabled) {
        if (m_defaults.empty()) return;
        auto state = d_categories.getValue();
        for (const auto& entry : m_defaults)
            state.values[entry.first] = enabled;
        d_categories.setValue(state);
    }

    void resetToDefaults() {
        auto state = d_categories.getValue();
        for (const auto& entry : m_defaults)
            state.values.erase(entry.first);
        d_categories.setValue(state);
    }

    bool permits(const std::vector<VisualCategory>& categories) const {
        // Models without an explicit category remain visible independently.
        if (categories.empty()) return true;
        for (const auto& category : categories)
            if (!isEnabled(category)) return false;
        return true;
    }

private:
    std::map<std::string, bool> m_defaults;
};


class GeneralFlags : public DisplayFlag {
public:

    Params<bool> d_show_axis;
    Params<bool> d_show_bbox;
    Params<bool> d_recomputeBBoxEveryFrame;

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
        : d_show_axis(_init(false, "show_axis", "Display coordinate axes in the scene"))
        , d_show_bbox(_init(false, "show_bbox", "Display bounding boxes around scene objects"))
        , d_recomputeBBoxEveryFrame(_init(false, "recompute_bbox_every_frame",
                "Recompute all model bounding boxes on every rendered frame"))
        // , d_camera_light(_init(true, "camera_light", "Activate of not lighting"))
        , d_GL_CULL_FACE(_init(false, "GL_CULL_FACE", "Enable back-face culling"))
        , d_GL_NORMALIZE(_init(true, "GL_NORMALIZE", "Automatically normalize normal vectors"))
        , d_GL_BLEND(_init(false, "GL_BLEND", "Enable blending (for transparency)"))
        , d_GL_DEPTH_TEST(_init(true, "GL_DEPTH_TEST", "Enable depth testing"))
        , d_GL_COLOR_MATERIAL(_init(false, "GL_COLOR_MATERIAL", "Allow material colors to be set via glColor"))
        , d_GL_LINE_SMOOTH(_init(false, "GL_LINE_SMOOTH", "Enable anti-aliasing for lines"))
        , d_GL_MULTISAMPLE(_init(false, "GL_MULTISAMPLE", "Enable multisampling for smoother rendering"))

        , d_WIREFRAME(_init(false, "WIREFRAME", "Enable wireframe rendering"))
    {}

    const char * getName() override { return "General"; }

    void activateGlOptions() {
        glShadeModel(GL_SMOOTH);

        glEnableClientState(GL_VERTEX_ARRAY);
        glEnableClientState(GL_NORMAL_ARRAY);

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
            Vec3d center(0,0,0);
            Vec3d x(1,0,0);
            Vec3d y(0,1,0);
            Vec3d z(0,0,1);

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

        if (d_show_bbox.getValue() &&
            std::isfinite(bbox.norm()) &&
            bbox.minBBoxPtr()[0] <= bbox.maxBBoxPtr()[0] &&
            bbox.minBBoxPtr()[1] <= bbox.maxBBoxPtr()[1] &&
            bbox.minBBoxPtr()[2] <= bbox.maxBBoxPtr()[2]) {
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


/// Poses and points of the scene a light of a view can be attached to (Lilian, 19/11/2026): data of type Rigid3d or
/// Vec3d, named "Node.data" ("Group/Node.data" inside groups).
struct LightAttachment {
    struct Pose {
        Vec3d position;
        Quatd orientation;
        bool oriented = false;   // false for a point
    };

    /// f(path, data) for every candidate of the scene
    template<class F>
    static void forEachCandidate(F && f) {
        if (auto * root = core::RootContext::getRootContext()) visit(root, "", f);
    }

    static std::vector<std::string> candidates() {
        std::vector<std::string> names;
        forEachCandidate([&](const std::string & path, const core::BaseData *) { names.push_back(path); });
        return names;
    }

    /// pose of the data named path; false if it does not exist (yet)
    static bool read(const std::string & path, Pose & pose) {
        bool found = false;
        forEachCandidate([&](const std::string & name, const core::BaseData * data) {
            if (found || name != path) return;
            const auto & t = data->getDataTypeInfo();
            const void * v = data->getValueVoid();
            if (!v) return;
            found = true;
            if (t == typeid(Rigid3d)) {
                const auto & r = *static_cast<const Rigid3d *>(v);
                pose = {r.getCenter(), r.getOrientation(), true};
            } else {
                pose = {*static_cast<const Vec3d *>(v), Quatd(), false};
            }
        });
        return found;
    }

private:
    template<class F>
    static void visit(const core::ContainerContext * context, const std::string & prefix, F & f) {
        for (auto * node : context->getNodes()) {
            if (!node) continue;
            const std::string name = prefix + node->getName();
            for (auto * c : node->getConnectable()) {
                auto * data = dynamic_cast<const core::BaseData *>(c);
                if (data && (data->getDataTypeInfo() == typeid(Rigid3d) || data->getDataTypeInfo() == typeid(Vec3d)))
                    f(name + "." + data->getName(), data);
            }
            if (auto * sub = dynamic_cast<const core::ContainerContext *>(node)) visit(sub, name + "/", f);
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
                lightPosition[0] = 0.0f;
                lightPosition[1] = 1.0f;
                lightPosition[2] = 0.0f;
                lightPosition[3] = 0.0f;

                ambientLight[0] = 1.0f;
                ambientLight[1] = 1.0f;
                ambientLight[2] = 1.0f;
                ambientLight[3] = 1.0f;

                diffuseLight[0] = 0.9f;
                diffuseLight[1] = 0.9f;
                diffuseLight[2] = 0.9f;
                diffuseLight[3] = 1.0f;

                specular[0] = 1.0f;
                specular[1] = 1.0f;
                specular[2] = 1.0f;
                specular[3] = 1.0f;

                ambientIntensity = 0.0f;
                attenuation = 0.0;
                quadraticAttenuation = 0.0f;
                spotCutoff = 180.0f;
                spotExponent = 0.0f;
                attachAxis = 0;
            }

            /// light direction in the frame of the attached pose: +X, -X, +Y, -Y, +Z, -Z
            Vec3d attachDirection() const {
                const unsigned a = std::min(attachAxis, 5u);
                Vec3d d(0, 0, 0);
                d[a / 2] = (a % 2) ? -1.0 : 1.0;
                return d;
            }

            Vec4f ambientLight;
            Vec4f diffuseLight;
            Vec4f specular;
            Vec4f lightPosition;
            float ambientIntensity;
            float attenuation;
            // attachment to a pose or a point of the scene and spot (Lilian, 19/11/2026); defaults: as before (fixed,
            // omnidirectional, no quadratic attenuation)
            float quadraticAttenuation;
            float spotCutoff;           // half angle of the cone (degrees); 180: all directions
            float spotExponent;         // 0 to 128: concentration of the light towards the axis of the cone
            std::string attach;         // "Node.data" of LightAttachment; empty: fixed light (lightPosition)
            unsigned attachAxis;        // axis of the attached pose along which the light shines (attachDirection)
            GLenum lightnum;
            bool use;
            bool draw;
        };

        // saved in the view file. Member functions, which the core tries first (to_string_safe / from_string_safe): an
        // `in >> lights` could be ambiguous with the generic operators of the core, and then nothing was read
        void toStream(std::ostream & out) const {
            out << "lights3";
            for (const auto & l : m_lights) {
                out << ' ' << l.use << ' ' << l.draw;
                for (const Vec4f * v : {&l.lightPosition, &l.ambientLight, &l.diffuseLight, &l.specular})
                    for (int k = 0; k < 4; ++k) out << ' ' << (*v)[k];
                out << ' ' << l.ambientIntensity << ' ' << l.attenuation << ' ' << l.quadraticAttenuation << ' '
                    << l.spotCutoff << ' ' << l.spotExponent << ' ' << l.attachAxis << ' ' << std::quoted(l.attach);
            }
        }

        // no `in >> word`: assist/core/type/vector.h defines an operator>> for std::string that reads up to the end
        void fromStream(std::istream & in) {
            char version[8] = {};
            if (!(in >> std::ws).read(version, 7) || std::string(version) != "lights3") return;
            SceneLights read;
            for (auto & l : read.m_lights) {
                in >> l.use >> l.draw;
                for (Vec4f * v : {&l.lightPosition, &l.ambientLight, &l.diffuseLight, &l.specular})
                    for (int k = 0; k < 4; ++k) in >> (*v)[k];
                in >> l.ambientIntensity >> l.attenuation >> l.quadraticAttenuation >> l.spotCutoff >> l.spotExponent
                   >> l.attachAxis >> std::quoted(l.attach);
            }
            if (in) *this = read;   // an unreadable value keeps the current lights
        }

        SceneLights()
            : m_lights{LighParams(GL_LIGHT0),LighParams(GL_LIGHT1),LighParams(GL_LIGHT2),LighParams(GL_LIGHT3),
                       LighParams(GL_LIGHT4),LighParams(GL_LIGHT5),LighParams(GL_LIGHT6),LighParams(GL_LIGHT7)} {
        }

        const LighParams & getLights(unsigned i) const { return m_lights[i]; }

        LighParams & getLights(unsigned i) { return m_lights[i]; }

        unsigned activeCount() const {
            unsigned count = 0;
            for (const auto & light : m_lights) if (light.use) ++count;
            return count;
        }

        static Vec4f scenePosition(const BoundingBox & box) {
            for (int i=0; i<3; ++i)
                if (!std::isfinite(box[i]) || !std::isfinite(box[i+3]) || box[i]>box[i+3])
                    return Vec4f(0,2,0,1);
            const auto center = box.center();
            const double radius = box.norm()>1e-9 ? box.norm()*0.5 : 1.0;
            return Vec4f(center[0], center[1]+2*radius, center[2], 1);
        }

        // A newly created lamp can precede SOFA geometry initialization.
        // Its fallback location must not become a permanent world-space pose.
        static bool hasUsableBox(const BoundingBox & box) {
            for (int i=0; i<3; ++i)
                if (!std::isfinite(box[i]) || !std::isfinite(box[i+3]) ||
                    box[i] > box[i+3])
                    return false;
            return std::isfinite(box.norm()) && box.norm() > 1e-9;
        }

        void add_light(const BoundingBox & box = BoundingBox()) {
            for (unsigned i=0; i<N_LIGHT; ++i) {
                if (m_lights[i].use) continue;
                m_lights[i] = LighParams(GL_LIGHT0+i);
                m_lights[i].lightPosition = scenePosition(box);
                m_lights[i].use = true;
                // Only the fallback pose is deferred; lights with a real
                // scene box and user-authored lights retain their positions.
                m_pendingPlacement[i] = !hasUsableBox(box);
                m_provisionalPosition[i] = m_lights[i].lightPosition;
                return;
            }
        }

        bool hasPendingPlacement() const {
            for (unsigned i=0; i<N_LIGHT; ++i)
                if (m_pendingPlacement[i] && m_lights[i].use) return true;
            return false;
        }

        // Called after GLContext::prepareFrame, before glLightfv(GL_POSITION).
        // A manually edited position is preserved even if the scene box was
        // initially unavailable.
        bool resolvePendingPlacement(const BoundingBox & box) {
            if (!hasUsableBox(box)) return false;
            bool moved = false;
            for (unsigned i=0; i<N_LIGHT; ++i) {
                if (!m_pendingPlacement[i]) continue;
                m_pendingPlacement[i] = false;
                auto & light = m_lights[i];
                if (!light.use) continue;

                bool stillProvisional = true;
                for (unsigned axis=0; axis<4; ++axis) {
                    if (light.lightPosition[axis] != m_provisionalPosition[i][axis]) {
                        stillProvisional = false;
                        break;
                    }
                }
                if (!stillProvisional) continue;

                light.lightPosition = scenePosition(box);
                moved = true;
            }
            return moved;
        }

    private:
        LighParams m_lights[N_LIGHT];
        // Runtime-only bookkeeping; existing saved/manual light positions are
        // not given auto-placement semantics on load.
        std::array<bool, N_LIGHT> m_pendingPlacement{};
        std::array<Vec4f, N_LIGHT> m_provisionalPosition{};
    };


    Params<bool> d_camera_light;
    Params<float> d_camera_light_intensity;

    Params<Vec4f> d_lmodel_ambient;
    Params<float> d_lmodel_ambient_intensity;
    Params<float> d_lmodel_twoside;
    Params<float> d_lmodel_local;
    Params<bool> d_GL_LIGHT_MODEL_TWO_SIDE;
    //    Params<bool> d_lmodel_specref;
    Params<bool> d_GL_LIGHT_MODEL_LOCAL_VIEWER;

    Params<SceneLights> d_scene_lights;

    // Viewer-local preferences: a scalar light-slot mask avoids changing the
    // existing SceneLights layout and preserves old scene serialization.
    // The camera-following light has no shadow-map slot.
    Params<bool> d_shadows_enabled;
    Params<int> d_shadow_resolution;
    Params<int> d_shadow_max_lights;
    Params<float> d_shadow_strength;
    Params<float> d_shadow_bias;
    Params<float> d_shadow_filter_radius;
    Params<int> d_shadow_light_mask;

    bool castsShadow(unsigned index) const {
        return index < N_LIGHT &&
            (static_cast<unsigned>(d_shadow_light_mask.getValue()) &
             (1u << index)) != 0;
    }

    void setCastsShadow(unsigned index, bool casts) {
        if (index >= N_LIGHT) return;
        unsigned mask = static_cast<unsigned>(d_shadow_light_mask.getValue());
        if (casts) mask |= 1u << index;
        else mask &= ~(1u << index);
        d_shadow_light_mask.setValue(static_cast<int>(mask & 0xffu));
    }

    // Stable per-frame priority: scene light slots in ascending order.
    // An optional renderer can consume this bounded list without touching
    // the existing fixed-function lighting path when shadows are disabled.
    std::vector<unsigned> activeShadowLights() const {
        std::vector<unsigned> indices;
        if (!d_shadows_enabled.getValue()) return indices;
        const unsigned limit = static_cast<unsigned>(
            std::clamp(d_shadow_max_lights.getValue(), 1, N_LIGHT));
        for (unsigned i = 0; i < N_LIGHT && indices.size() < limit; ++i) {
            if (castsShadow(i) && d_scene_lights.getValue().getLights(i).use)
                indices.push_back(i);
        }
        return indices;
    }

    LightFlags()
        : d_camera_light(_init(true, "camera_light", "Front light that follows the camera"))
        , d_camera_light_intensity(_init(0.85f, "camera_light_intensity", "Camera light brightness"))
        , d_lmodel_ambient(_init(Vec4f(1.f, 1.f, 1.f, 1.f), "lmodel_ambient", "Global ambient light color"))
        , d_lmodel_ambient_intensity(_init(0.15f, "lmodel_ambient_intensity", "Global ambient light intensity"))
        , d_lmodel_twoside(_init(0.0f, "lmodel_twoside", "Whether to apply lighting to both sides of surfaces"))
        , d_lmodel_local(_init(0.0f, "lmodel_local", "Use local viewer model for specular reflection"))
        //    , d_lmodel_specref(_init(Vec4f(1.f, 1.f, 1.f, 1.f), "lmodel_specref", "Global specular reflection color"))
        , d_GL_LIGHT_MODEL_TWO_SIDE(_init(false, "GL_LIGHT_MODEL_TWO_SIDE", "Enable two-sided lighting"))
        , d_GL_LIGHT_MODEL_LOCAL_VIEWER(_init(false, "GL_LIGHT_MODEL_LOCAL_VIEWER", "Use local viewer lighting model"))
        , d_scene_lights(_init("scene_lights", "Lighting configuration for the scene"))
        , d_shadows_enabled(_init(false, "shadows_enabled", "Enable scene-light shadows"))
        , d_shadow_resolution(_init(1024, "shadow_resolution", "Shadow-map side length in pixels"))
        , d_shadow_max_lights(_init(2, "shadow_max_lights", "Maximum number of shadow-casting scene lights"))
        , d_shadow_strength(_init(0.7f, "shadow_strength", "Strength of shadows in the final image"))
        , d_shadow_bias(_init(0.002f, "shadow_bias", "Depth offset to avoid shadow acne"))
        , d_shadow_filter_radius(_init(1.5f, "shadow_filter_radius", "Soft shadow filtering radius in texels"))
        , d_shadow_light_mask(_init(0xff, "shadow_light_mask", "Per-slot shadow participation bit mask"))
    {}

    const char * getName() override { return "Light"; }

    /// position of light i drawn this frame (its pose in the scene when attached); world coordinates, w as GL_POSITION
    const Vec4f & effectivePosition(unsigned i) const { return m_effective_position[std::min(i, unsigned(N_LIGHT - 1))]; }

    void preDraw(const BoundingBox & sceneBounds = BoundingBox()) {
        // Scene lamps created before any useful bbox get positioned exactly
        // once when geometry first becomes available. No per-frame reset of
        // already positioned or explicitly edited lights.
        if (d_scene_lights.getValue().hasPendingPlacement()) {
            auto & lights = d_scene_lights.beginEdit();
            if (lights.resolvePendingPlacement(sceneBounds))
                d_scene_lights.endEdit();
        }

        // Initializing late SOFA visual models may modify the GL enable bits.
        // Make the lighting state explicit immediately before light submission.
        glEnable(GL_LIGHTING);

        if (d_GL_LIGHT_MODEL_TWO_SIDE.getValue()) {
            glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_TRUE);
        } else {
            glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_FALSE);
        }

        if (d_GL_LIGHT_MODEL_LOCAL_VIEWER.getValue()) {
            glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER, GL_TRUE);
        } else {
            glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER, GL_FALSE);
        }

        // Global ambient = selected color * intensity.
        Vec4f globalAmbient = d_lmodel_ambient.getValue();
        const float globalAmbientIntensity = d_lmodel_ambient_intensity.getValue();
        globalAmbient[0] *= globalAmbientIntensity;
        globalAmbient[1] *= globalAmbientIntensity;
        globalAmbient[2] *= globalAmbientIntensity;
        glLightModelfv(GL_LIGHT_MODEL_AMBIENT, globalAmbient.data());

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

            const auto & params = d_scene_lights.getValue().getLights(i);
            // attached light: position and direction of its pose this frame; data not found (yet): fixed position
            Vec3f spotDirection(0, 0, -1);
            m_effective_position[i] = params.lightPosition;
            LightAttachment::Pose pose;
            if (!params.attach.empty() && LightAttachment::read(params.attach, pose)) {
                const Vec3d d = pose.oriented ? pose.orientation.rotate(params.attachDirection()) : params.attachDirection();
                m_effective_position[i] = Vec4f(pose.position[0], pose.position[1], pose.position[2], 1.0f);
                spotDirection = Vec3f(d[0], d[1], d[2]);
            }
            auto light_pos = m_effective_position[i].data();
            // if (light_pos[3] != 1.0) continue;

            Vec4f ambient = d_scene_lights.getValue().getLights(i).ambientLight;
            const float ambientIntensity = d_scene_lights.getValue().getLights(i).ambientIntensity;
            ambient[0] *= ambientIntensity;
            ambient[1] *= ambientIntensity;
            ambient[2] *= ambientIntensity;

            auto diffuse = d_scene_lights.getValue().getLights(i).diffuseLight.data();
            auto specular = d_scene_lights.getValue().getLights(i).specular.data();
            auto attenuation = d_scene_lights.getValue().getLights(i).attenuation;

            auto light = d_scene_lights.getValue().getLights(i).lightnum;
            glLightfv(light, GL_POSITION, light_pos);
            glLightfv(light, GL_AMBIENT, ambient.data());
            glLightfv(light, GL_DIFFUSE, diffuse);
            glLightfv(light, GL_SPECULAR, specular);
            glLightf(light, GL_CONSTANT_ATTENUATION, 1.0f);
            glLightf(light, GL_LINEAR_ATTENUATION, attenuation);
            glLightf(light, GL_QUADRATIC_ATTENUATION, std::max(0.0f, params.quadraticAttenuation));
            const float cutoff = params.spotCutoff >= 90.0f ? 180.0f : std::max(0.0f, params.spotCutoff);
            glLightfv(light, GL_SPOT_DIRECTION, spotDirection.data());
            glLightf(light, GL_SPOT_CUTOFF, cutoff);
            glLightf(light, GL_SPOT_EXPONENT, std::clamp(params.spotExponent, 0.0f, 128.0f));
        }
        // Use an unused hardware light without overwriting any scene light.
        if (d_camera_light.getValue()) {
            for (unsigned i=0; i<N_LIGHT; ++i) {
                if (d_scene_lights.getValue().getLights(i).use) continue;
                const GLenum light = GL_LIGHT0+i;
                const float intensity = std::max(0.0f, d_camera_light_intensity.getValue());
                const GLfloat direction[] = {0,0,1,0}; // Source on the viewer side; rays travel toward -Z.
                const GLfloat ambient[] = {0,0,0,1};
                const GLfloat diffuse[] = {intensity,intensity,intensity,1};
                const GLfloat specular[] = {0.25f*intensity,0.25f*intensity,0.25f*intensity,1};
                GLint mode;
                glGetIntegerv(GL_MATRIX_MODE, &mode);
                glMatrixMode(GL_MODELVIEW);
                glPushMatrix();
                glLoadIdentity();
                glLightfv(light, GL_POSITION, direction);
                glPopMatrix();
                glMatrixMode(mode);
                glLightfv(light, GL_AMBIENT, ambient);
                glLightfv(light, GL_DIFFUSE, diffuse);
                glLightfv(light, GL_SPECULAR, specular);
                glLightf(light, GL_SPOT_CUTOFF, 180.0f);
                glLightf(light, GL_CONSTANT_ATTENUATION, 1.0f);
                glLightf(light, GL_LINEAR_ATTENUATION, 0.0f);
                glLightf(light, GL_QUADRATIC_ATTENUATION, 0.0f);
                glEnable(light);
                break;
            }
        }
    }

    void postDraw(const BoundingBox & box = BoundingBox()) {
        glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT | GL_POINT_BIT);
        glDisable(GL_LIGHTING);
        glDisable(GL_TEXTURE_2D);
        const auto position = SceneLights::scenePosition(box);
        const float scale = std::isfinite(box.norm()) && box.norm()>1e-9 ? float(box.norm()*0.08) : 0.15f;

        for (unsigned i = 0; i < N_LIGHT; ++i) {
            const auto &light =
                d_scene_lights.getValue().getLights(i);

            if (!light.use || !light.draw)
                continue;

            const auto &p = light.attach.empty() ? light.lightPosition : m_effective_position[i];
            const bool directional = std::abs(p[3]) < 0.5f;

            glColor4f(1.0f, 0.85f, 0.25f, 1.0f);

            if (!directional) {
                // Positional light: draw its world-space position.
                glPointSize(10.0f);
                glBegin(GL_POINTS);
                glVertex3f(p[0], p[1], p[2]);
                glEnd();
                glLineWidth(2.0f);
                glBegin(GL_LINES);
                for (int axis=0; axis<3; ++axis) {
                    Vec3f a(p[0],p[1],p[2]), b=a;
                    a[axis]-=scale; b[axis]+=scale;
                    glVertex3fv(a.data()); glVertex3fv(b.data());
                }
                glEnd();
                continue;
            }

            // Directional light: draw a direction vector instead of a point.
            float x = p[0];
            float y = p[1];
            float z = p[2];

            const float n = std::sqrt(x*x + y*y + z*z);
            if (n < 1e-6f)
                continue;

            x /= n;
            y /= n;
            z /= n;

            // Arrow follows the propagation direction, anchored above the scene.
            Vec3f start(position[0],position[1],position[2]);
            Vec3f direction(-x,-y,-z);
            Vec3f end = start + direction*(4*scale);
            Vec3f side = std::abs(x)<0.8f ? Vec3f(0,-z,y) : Vec3f(-y,x,0);
            side /= side.norm();
            glLineWidth(2.0f);
            glBegin(GL_LINES);
            glVertex3fv(start.data()); glVertex3fv(end.data());
            auto left=end-direction*scale+side*(0.5f*scale);
            auto right=end-direction*scale-side*(0.5f*scale);
            glVertex3fv(end.data()); glVertex3fv(left.data());
            glVertex3fv(end.data()); glVertex3fv(right.data());
            glEnd();
        }
        glPopAttrib();
    }

private:
    std::array<Vec4f, N_LIGHT> m_effective_position{};
};

}

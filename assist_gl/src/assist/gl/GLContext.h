#pragma once

#include <assist/gl/OpenGL.h>
#include <assist/core/type/Vec.h>
#include <assist/gl/visual/OpenglFactory.h>
#include <assist/core/model/Context.h>
#include <assist/gl/camera/BaseCamera.h>
#include <assist/gl/camera/CameraFactory.h>
#include <assist/gl/interaction/BaseInteraction.h>
#include <assist/gl/interaction/InteractionFactory.h>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <cmath>


namespace assist::gl {

class GLContext  : public assist::core::InternalData {
    friend class BaseCamera;
    friend class BaseInteraction;
    friend class GLContextUpdate;
    friend class core::InternalDataContainer;
public:

    GLContext() = default;

    static GLContext * getGlContext() {
        return core::RootContext::getRootContext()->internalData().get_or_create<GLContext>();
    }

    std::string getGlClassName() const { return "GLContext"; }

    void visitModels(const std::function<void(BaseVisualModel *)> & visitor) {
        std::function<void(BaseVisualModel *)> visit = [&](BaseVisualModel * model) {
            visitor(model);
            for (auto * child : model->getChilds()) visit(child);
        };
        for (auto * model : getChilds()) visit(model);
    }

    void select(BaseVisualModel * model, bool toggle = false) {
        const bool selected = model && (!toggle || !model->isSelected());
        visitModels([&](BaseVisualModel * item) {
            if (!toggle) item->setSelected(false);
            if (item == model) item->setSelected(selected);
        });
    }

    BaseVisualModel * selectedModel() {
        BaseVisualModel * selected = nullptr;
        visitModels([&](BaseVisualModel * model) {
            if (model->isSelected()) selected = model;
        });
        return selected;
    }

    // A cached box is accepted only once its model has produced finite
    // geometry with a non-zero span. Null/point-sized boxes are provisional:
    // SOFA visual models may be constructed before their positions are ready.
    static bool hasFiniteBounds(const BoundingBox & b) {
        const auto * min = b.minBBoxPtr();
        const auto * max = b.maxBBoxPtr();
        for (int i = 0; i < 3; ++i)
            if (!std::isfinite(min[i]) || !std::isfinite(max[i]) || min[i] > max[i])
                return false;
        return true;
    }

    // Called from the UI: recalculate every live visual's own bbox on the
    // next render, even if its previous value was accepted into the cache.
    // Deferring the work keeps scene initialization, camera and lighting in
    // their normal GLRenderingFrame order.
    void requestBBoxRecompute() { m_recomputeBBoxOnce = true; }

    void prepareFrame(VisualFlags * flag) {
        std::vector<BaseVisualModel *> live;
        std::unordered_set<BaseVisualModel *> liveSet;
        visitModels([&](BaseVisualModel * model) {
            if (model && liveSet.insert(model).second)
                live.push_back(model);
        });

        // OpenGL-only categories from the current live visual models.
        // Empty names are not categories and do not appear in the menu.
        auto* categoryFlags = flag->get<ModelDisplayFlags>();
        categoryFlags->resetRegisteredCategories();
        bool hasDefaultVisuals = false;
        for (auto* model : live) {
            for (const auto& category : model->displayCategories())
                categoryFlags->registerCategory(category);
            const std::string name = model->getDisplayCategory();
            if (!name.empty())
                categoryFlags->registerCategory(VisualCategory{name, true});
            else if (model->displayCategories().empty() && !model->isEmpty())
                hasDefaultVisuals = true;
        }
        if (hasDefaultVisuals)
            categoryFlags->registerCategory(
                VisualCategory{ModelDisplayFlags::DEFAULT_VISUAL_CATEGORY, true});

        // FIRST initialize every newly discovered model. Computing a SOFA
        // node's bounds while its children are still uninitialized freezes
        // an empty/provisional bbox in the cache.
        for (auto * model : live) {
            if (m_modelBounds.find(model) != m_modelBounds.end()) continue;
            m_modelBounds.emplace(model, CachedBounds{});
            model->init(flag);
        }

        const bool forceRecompute =
            flag->get<GeneralFlags>()->d_recomputeBBoxEveryFrame.getValue()
            || m_recomputeBBoxOnce;
        m_recomputeBBoxOnce = false; // the manual request is one-shot
        for (auto * model : live) {
            auto & cached = m_modelBounds.at(model);
            if (!forceRecompute && !cached.pending) continue;

            BoundingBox bounds;
            model->computeBBox(bounds); // own box only; children are separate
            cached.bounds = bounds;
            const bool finite = hasFiniteBounds(bounds);
            // A point-sized box may be the uninitialized (0,0,0) geometry.
            // Retry these and invalid boxes until actual geometry appears.
            // Structural / non-rendering nodes have no bbox to wait for.
            cached.pending = !model->isEmpty() &&
                (!finite || bounds.norm() <= 1e-9);
        }

        for (auto it = m_modelBounds.begin(); it != m_modelBounds.end();) {
            if (!liveSet.count(it->first)) it = m_modelBounds.erase(it);
            else ++it;
        }

        m_bbox.clear();
        for (const auto & entry : m_modelBounds) {
            const auto & bounds = entry.second.bounds;
            if (!hasFiniteBounds(bounds)) continue;
            m_bbox.include(bounds.minBBoxPtr());
            m_bbox.include(bounds.maxBBoxPtr());
        }

        for (auto it = m_initializedCameras.begin(); it != m_initializedCameras.end();) {
            if (!m_avail_camera.count(*it)) it = m_initializedCameras.erase(it);
            else ++it;
        }

        // A provisional single point must not permanently initialize the
        // default camera at the origin. Delay initialization until a usable
        // box exists; saved camera poses are still preserved by camera::init.
        if (hasFiniteBounds(m_bbox) && m_bbox.norm() > 1e-9) {
            for (auto * cam : m_avail_camera)
                if (m_initializedCameras.insert(cam).second)
                    cam->do_init(flag);
        }
    }

    void draw(VisualFlags * flag, bool boundsPrepared = false) {
        if (!boundsPrepared) prepareFrame(flag);

        for(auto gl : getChilds()) gl->do_preDraw(flag);
        for(auto gl : getChilds()) gl->do_draw(flag);

        if (flag->shadowPass) {
            // Finish per-object rendering state (e.g. SOFA bwdDraw) without
            // allowing diagnostic postDraw geometry into the depth map.
            glDepthMask(GL_FALSE);
            for (auto gl : getChilds()) gl->do_postDraw(flag);
            return;
        }

        for(auto gl : getChilds()) gl->do_drawTransparent(flag);
        for(auto gl : getChilds()) gl->do_postDraw(flag);
    }

    double getSimulationSize() const { return m_bbox.norm(); }

    const std::set<BaseCamera*> & getAvailCamera() { return m_avail_camera; }

    const std::set<BaseInteraction*> & getAvailInteraction() { return m_avail_interaction; }

    const BoundingBox & getBBox() { return m_bbox; }

    BaseVisualModel * getChild(const std::string & classname,const std::string & name) {
        for(auto gl : getChilds()) {
            if (gl->getClassName() == classname && name == gl->getName())            {
                return gl;
            }
        }
        return NULL;
    }

    Iterable<BaseVisualModel> getChilds() {
        return core::makeFilterIterable<BaseVisualModel>(core::RootContext::getRootContext()->getNodes(),[](auto n) {
            return to_gl(n);
        });
    }

private:
    std::set<BaseCamera*> m_avail_camera;
    std::set<BaseInteraction*> m_avail_interaction;
    BoundingBox m_bbox;
    struct CachedBounds {
        BoundingBox bounds;
        bool pending = true;
    };
    std::unordered_map<BaseVisualModel *, CachedBounds> m_modelBounds;
    std::unordered_set<BaseCamera *> m_initializedCameras;
    bool m_recomputeBBoxOnce = false;
};

}

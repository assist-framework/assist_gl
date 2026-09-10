#pragma once

#include <GL/glew.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <assist/core/type/Vec.h>
#include <assist/gl/visual/OpenglFactory.h>
#include <assist/core/model/Context.h>
#include <assist/gl/camera/BaseCamera.h>
#include <assist/gl/camera/CameraFactory.h>
#include <assist/gl/interaction/BaseInteraction.h>
#include <assist/gl/interaction/InteractionFactory.h>


namespace assist::gl {

class GLContext  : public assist::core::InternalData {
    friend class BaseCamera;
    friend class BaseInteraction;
    friend class GLContextUpdate;
    friend class core::InternalDataContainer;
public:

    GLContext()
    : m_initialized(false)
    {}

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

    void draw(VisualFlags * flag) {
        if (!m_initialized) {
            for(auto gl : getChilds()) gl->do_init(flag);
            
            m_bbox.clear();
            for(auto gl : getChilds()) gl->do_computeBBox(m_bbox);

            for(auto & cam : getAvailCamera()) cam->do_init(flag);
            m_initialized = true;
        }

        m_bbox.clear();
        for(auto gl : getChilds()) gl->do_computeBBox(m_bbox);
        
        for(auto gl : getChilds()) gl->do_preDraw(flag);
        for(auto gl : getChilds()) gl->do_draw(flag);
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
    bool m_initialized;
};

}


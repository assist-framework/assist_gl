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

class GLContext : public BaseVisualModel {
    friend class BaseCamera;
    friend class BaseInteraction;
    friend class GLContextUpdate;
    friend class core::InternalDataContainer;
public:

    GLContext()
    : BaseVisualModel(NULL) {
        do_update_child_models();
    }

    virtual ~GLContext() {
        core::helper::Scheduler::removeScheduler(this);
    }

    typedef std::shared_ptr<GLContext> SPtr;

    static GLContext * getGlContext() {
        return core::Context::getRootContext()->internalData().get_or_create<GLContext>().get();
    }

//    static const std::vector<BaseVisualModel::WPtr> & getVisualModelFromContext() {
//        return getGlContext()->m_models;
//    }

    std::string getFullName() const { return "Opengl Context"; }

    void draw(const DisplayFlag * flag) {
        do_update_child_models();

        for(auto it = m_childs.cbegin(); it!=m_childs.cend(); ++it) {
            (*it)->do_preDraw(flag);
        }

        for(auto it = m_childs.cbegin(); it!=m_childs.cend(); ++it) {
            if (! (*it)->d_show.getValue()) continue;

//            activateGlOptions();
            (*it)->do_draw(flag);
        }

        for(auto it = m_childs.cbegin(); it!=m_childs.cend(); ++it) {
            if (! (*it)->d_show.getValue()) continue;

//            activateGlOptions();
            (*it)->do_drawTransparent(flag);
        }

        for(auto it = m_childs.cbegin(); it!=m_childs.cend(); ++it) {
            if (! (*it)->d_show.getValue()) continue;

//            activateGlOptions();
            (*it)->do_postDraw(flag);
        }
    }

    double getSimulationSize() const { return m_bbox.norm(); }

    const std::set<BaseCamera*> & getAvailCamera() { return m_avail_camera; }

    const std::set<BaseInteraction*> & getAvailInteraction() { return m_avail_interaction; }


    void update_child_models() override {
        for(auto it = core::Context::getRootContext()->getNodes().cbegin(); it!=core::Context::getRootContext()->getNodes().cend(); ++it) {
            auto w = (*it)->internalData().get<BaseVisualModel>();
            if (w==NULL) {
                auto widget = VisualFactory::invoke((*it),this);
                if (widget != NULL) {
                    (*it)->internalData().set<BaseVisualModel>(std::shared_ptr<BaseVisualModel>(widget));
                }
            }
        }
    }

    inline void updateBBox() {
        do_computeBBox();
    }

private:
//    std::vector<BaseVisualModel::WPtr> m_models;
    std::set<BaseCamera*> m_avail_camera;
    std::set<BaseInteraction*> m_avail_interaction;
//    assist::gl::BoundingBox m_simulation_bbox;



//    template<class MODEL>
//    static void create_visual_model(MODEL model) {
//        //Shouldn't we try to draw tasks as well ?
//        BaseVisualModel::SPtr visuModelCont = model->internalData().template get<BaseVisualModel>();
//        if (! visuModelCont) {
//            if (std::shared_ptr<BaseVisualModel> visuModel = assist::gl::VisualFactory::invoke(model)) {
//                model->internalData().template set<BaseVisualModel>(visuModel);
//            }
//        }

//        if (visuModelCont)
//            GLContext::getGlContext()->m_models.push_back(visuModelCont);
//    }

//    static void update_gl_context() {
//        GLContext::getGlContext()->m_models.clear();

//        for(auto it_task = core::Context::getRootContext()->getNodes().begin(); it_task!=core::Context::getRootContext()->getNodes().end(); ++it_task) {
//            create_visual_model(*it_task);
//        }

//        //Compute BBox
//        GLContext::getGlContext()->m_simulation_bbox.clear();
//        for(auto it = GLContext::getGlContext()->m_models.cbegin(); it!=GLContext::getGlContext()->m_models.cend(); ++it) {
//            BaseVisualModel::SPtr model = (*it).lock();
//            if (! model) continue;

//            model->computeBBox();
//            GLContext::getGlContext()->m_simulation_bbox.include(model->getBBox());
//        }
//    }

//    GLContext() {
//        core::helper::Scheduler::addScheduler(this,"gl_scheduler",[](){
//            GLContext::update_gl_context();
//        },100);
//    }
};

}


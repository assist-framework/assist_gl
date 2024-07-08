#include <assist/gl/GLContext.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/gl/visual/VisualModel.h>

namespace assist::gl {

class GLContextUpdate {
public:

    template<class MODEL>
    static void create_visual_model(MODEL model) {
        //Shouldn't we try to draw tasks as well ?
        BaseVisualModel::SPtr visuModelCont = model->internalData().template get<BaseVisualModel>();
        if (! visuModelCont) {
            if (std::shared_ptr<BaseVisualModel> visuModel = assist::gl::VisualFactory::getFactory()->create(model)) {
                model->internalData().template set<BaseVisualModel>(visuModel);
            }
        }

        if (visuModelCont)
            GLContext::getGlContext()->m_models.push_back(visuModelCont);
    }

    static void update_gl_context() {
        GLContext::getGlContext()->m_models.clear();

        for(auto it_task = core::Context::getRootContext()->getTasks().begin(); it_task!=core::Context::getRootContext()->getTasks().end(); ++it_task) {
            create_visual_model(*it_task);

//            for (auto it=(*it_task)->getParams().cbegin();it!=(*it_task)->getParams().cend();it++) {
//                create_visual_model(*it);
//            }
        }

        //Compute BBox
        GLContext::getGlContext()->m_simulation_bbox.clear();
        for(auto it = GLContext::getGlContext()->m_models.cbegin(); it!=GLContext::getGlContext()->m_models.cend(); ++it) {
            BaseVisualModel::SPtr model = (*it).lock();
            if (! model) continue;
//            if (! model->d_show.getValue()) continue;

            model->computeBBox(GLContext::getGlContext()->m_simulation_bbox);
        }

    }
};

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {

    auto context = GLContext::getGlContext();

    core::helper::Scheduler::addScheduler(context.get(),"gl_scheduler",[](){
        GLContextUpdate::update_gl_context();
    },100);
}

}


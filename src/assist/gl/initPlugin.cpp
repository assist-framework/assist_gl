#include <assist/gl/GLContext.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/gl/visual/VisualModel.h>

namespace assist::gl {

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {

    auto context = GLContext::getGlContext();

    core::helper::Scheduler::addScheduler(context.get(),"gl_scheduler",[](){
        for(auto it_task = core::Context::getRootContext()->getTasks().begin(); it_task!=core::Context::getRootContext()->getTasks().end(); ++it_task) {
            //Shouldn't we try to draw tasks as well ?
            BaseVisualModel::SPtr visuModelCont = (*it_task)->internalData().get<BaseVisualModel>();
            if (! visuModelCont) {
                if (std::shared_ptr<BaseVisualModel> visuModel = assist::gl::VisualFactory::getFactory()->create((*it_task))) {
                    (*it_task)->internalData().set<BaseVisualModel>(visuModel);
                }
            }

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
    });
}

}


#include <assist/gl/GLContext.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/gl/visual/VisualModel.h>

namespace assist::gl {

// BaseVisualModel * create_visual_params(core::BaseParams * p,BaseVisualModel * parent) {
//     return new VisualModel<core::BaseParams>(p,parent);
// }

static const bool initPluginAtLoad = []() {
    //force creation of glcontext
    //It will automatically update the context
    GLContext::getGlContext();

    // VisualFactory::add<core::BaseParams>(&create_visual_params);
    return true;
}();

}


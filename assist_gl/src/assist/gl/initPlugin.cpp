#include <assist/gl/GLContext.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/gl/visual/VisualModel.h>

namespace assist::gl {

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    //for ce creation of glcontext
    //It will automatically update the context
    GLContext::getGlContext();
}

}


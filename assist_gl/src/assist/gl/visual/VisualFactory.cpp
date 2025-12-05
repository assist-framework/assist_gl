#include <assist/gl/visual/VisualFactory.h>

namespace assist::gl {

    BaseVisualModel* default_visual(core::InternalDataOwner *) {
        return NULL;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        VisualFactory::add<core::InternalDataOwner>(&default_visual);
    }

}

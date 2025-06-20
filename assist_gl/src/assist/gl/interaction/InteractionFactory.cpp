#include <assist/gl/interaction/InteractionFactory.h>

namespace assist::gl {

static InteractionFactory * s_factory = NULL;

InteractionFactory * InteractionFactory::getFactory() {
    if (s_factory == NULL) s_factory = new InteractionFactory();
    return s_factory;
}

}

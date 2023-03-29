#include <assist/gl/camera/CameraFactory.h>

namespace assist::gl {

static CameraFactory * s_factory = NULL;

CameraFactory * CameraFactory::getFactory() {
    if (s_factory == NULL) s_factory = new CameraFactory();
    return s_factory;
}

}

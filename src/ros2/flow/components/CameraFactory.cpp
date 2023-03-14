#include <ros2/flow/components/CameraFactory.h>

namespace ros2::flow::gl {

static CameraFactory * s_factory = NULL;

CameraFactory * CameraFactory::getFactory() {
    if (s_factory == NULL) s_factory = new CameraFactory();
    return s_factory;
}

}

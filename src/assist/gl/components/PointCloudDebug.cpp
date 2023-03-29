#include <assist/gl/visual/VisualFactory.h>
#include <assist/gl/components/PointCloudDebug.h>

namespace assist::gl {

int PointCloudDebugClass = assist::gl::VisualFactory::RegisterClass()
.add<std::vector<Vector3>,PointCloudDebug>();

}

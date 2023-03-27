#include <ros2/flow/gl/VisualFactory.h>
#include <ros2/flow/components/PointCloudDebug.h>

namespace ros2::flow::gl {

int PointCloudDebugClass = flow::gl::VisualFactory::RegisterClass()
.add<std::vector<Vector3>,PointCloudDebug>();

}

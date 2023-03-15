#include <ros2/flow/gl/task/CameraViewSet.h>
#include <ros2/flow/ObjectFactory.h>


namespace ros2::flow::gl
{

	int CameraViewSetClass = RegisterObject("CameraViewSet")
			.add<CameraViewSet>();

}
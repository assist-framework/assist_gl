#pragma once

#include <ros2/flow/components/CameraFactory.h>
#include <ros2/flow/components/AbsoluteCamera.h>


namespace ros2::flow::gl
{
	int absoluteCamera = CameraFactory::RegisterClass()
						.add<AbsoluteCamera>("AbsoluteCamera");
}
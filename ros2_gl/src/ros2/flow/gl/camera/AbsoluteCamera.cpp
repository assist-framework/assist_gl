#pragma once

#include <ros2/flow/gl/camera/CameraFactory.h>
#include <ros2/flow/gl/camera/AbsoluteCamera.h>


namespace ros2::flow::gl
{
	int absoluteCamera = CameraFactory::RegisterClass()
						.add<AbsoluteCamera>("AbsoluteCamera");
}
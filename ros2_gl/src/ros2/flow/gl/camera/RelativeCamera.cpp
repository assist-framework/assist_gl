#pragma once

#include <ros2/flow/gl/camera/CameraFactory.h>
#include <ros2/flow/gl/camera/RelativeCamera.h>


namespace ros2::flow::gl
{
	int relativeCamera = CameraFactory::RegisterClass()
						.add<RelativeCamera>("RelativeCamera");
}
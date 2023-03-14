#pragma once

#include <ros2/flow/components/CameraFactory.h>
#include <ros2/flow/components/RelativeCamera.h>


namespace ros2::flow::gl
{
	int relativeCamera = CameraFactory::RegisterClass()
						.add<RelativeCamera>("RelativeCamera");
}
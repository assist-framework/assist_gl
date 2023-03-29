#pragma once

#include <assist/gl/camera/CameraFactory.h>
#include <assist/gl/camera/RelativeCamera.h>


namespace assist::gl
{
	int relativeCamera = CameraFactory::RegisterClass()
						.add<RelativeCamera>("RelativeCamera");
}
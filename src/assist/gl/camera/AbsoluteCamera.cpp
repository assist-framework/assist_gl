#pragma once

#include <assist/gl/camera/CameraFactory.h>
#include <assist/gl/camera/AbsoluteCamera.h>


namespace assist::gl
{
	int absoluteCamera = CameraFactory::RegisterClass()
						.add<AbsoluteCamera>("AbsoluteCamera");
}
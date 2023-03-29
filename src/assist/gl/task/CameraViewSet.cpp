#include <assist/gl/task/CameraViewSet.h>
#include <assist/core/ObjectFactory.h>


namespace assist::gl
{

	int CameraViewSetClass = core::RegisterObject("CameraViewSet")
			.add<CameraViewSet>();

}
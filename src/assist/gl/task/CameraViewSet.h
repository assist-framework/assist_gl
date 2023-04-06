#pragma once
#include <assist/core/model/Base.h>
#include <assist/core/model/TaskNode.h>
#include <assist/core/type/RigidTypes.h>
#include <assist/core/Context.h>
#include <assist/gl/GLRenderingFrame.h>
#include <assist/core/model/TaskPolicy.h>




namespace assist::gl
{

class CameraViewSet : virtual public core::TaskNode
{
public:

	core::DataLinkIn<Rigid3d> d_cameraPose;

	CameraViewSet()
	: d_cameraPose(initLink(&d_cameraPose,"cameraPose","Input pose of the camera"))
	{
        installTask({ &d_cameraPose}, std::bind(&CameraViewSet::execute,this));
    }


	virtual ~CameraViewSet() = default;

	virtual void execute()
	{
		assist::core::Context * context = core::Context::getRootContext();
		assist::gl::GLRenderingFrame * GLRF = context->internalData().get<assist::gl::GLRenderingFrame>();

		if(!GLRF) return;

		BaseCamera::SPtr camera = GLRF->getCamera();

		if(camera.get())
		{
			camera->setPosition(d_cameraPose.getValue().getCenter());
			camera->setOrientation(d_cameraPose.getValue().getOrientation());
		}

	};
};


}

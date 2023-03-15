#pragma once
#include <ros2/flow/model/Base.h>
#include <ros2/flow/model/TaskNode.h>
#include <ros2/flow/type/RigidTypes.h>
#include <ros2/flow/Context.h>
#include <ros2/flow/gl/GLRenderingFrame.h>




namespace ros2::flow::gl
{

class CameraViewSet : virtual public TaskNode
{
public:

	DataLinkIn<Rigid3d> d_cameraPose;

	CameraViewSet()
	: d_cameraPose(initLink(&d_cameraPose,"cameraPose","Input pose of the camera"))
	{
		d_cameraPose.addOption(LinkOption::REQUIRED);
	}


	virtual ~CameraViewSet() = default;

	virtual void execute() override
	{
		ros2::flow::Context * context = Context::getRootContext();
		ros2::flow::gl::GLRenderingFrame * GLRF = context->internalData().get<ros2::flow::gl::GLRenderingFrame>();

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

#pragma once

#include <assist/gl/type/BoundingBox.h>
#include <assist/core/type/Vec.h>
#include <assist/core/type/Quat.h>
#include <assist/core/type/RigidTypes.h>
#include <assist/gl/camera/BaseCamera.h>
#include <assist/gl/camera/CameraFactory.h>


namespace assist::gl
{

class CameraContainer
{
public:

	CameraContainer() : m_camera(NULL), m_needReset(false), m_id(0)
	{}

	~CameraContainer() = default;

	BaseCamera::SPtr getCamera(){ return m_camera; }

	void setDefault()
	{
		m_camera = CameraFactory::createCamera(CameraFactory::getRegisteredKeys()[0]);
		m_id = 0;
		m_needReset = true;
	}

	bool needReset() const { return m_needReset; }

	void setCamera(BaseCamera::SPtr _camera)
	{
		m_camera = _camera;
		computeID();
	}

	void resetCamera(BoundingBox &sceneBBox)
	{
		m_camera ->resetCamera(sceneBBox);
		m_needReset = false;
	}

	void updateCamera(BaseCamera::SPtr _camera)
	{
//		std::cout<<"Old camera : "<<(*m_camera)<<std::endl;
		(*_camera) = (*m_camera);
		setCamera(_camera);
//		std::cout<<"New camera : "<<(*m_camera)<<std::endl;
	}

	void computeID()
	{
		auto it = std::find(CameraFactory::getRegisteredKeys().cbegin(),CameraFactory::getRegisteredKeys().cend(),m_camera->getName());
		m_id = std::distance(CameraFactory::getRegisteredKeys().cbegin(), it);
	}

	unsigned getId() const { return m_id; }

	BaseCamera * operator->() {return m_camera.get();};

	friend std::ostream & operator<<(std::ostream& out ,const CameraContainer& cam)
	{
		if(cam.m_camera)
			out<<cam.m_camera->getName()<<" "<<(*cam.m_camera);
		return out;
	}

	friend std::istream& operator>>(std::istream& in ,CameraContainer& cam)
	{
		std::string name;
		std::getline(in, name, ' ');

		if(name.empty())
		{
			std::cout<<"Camera name is empty, setting to default"<<std::endl;
			cam.setDefault();
			return in;
		}

		auto camera = CameraFactory::createCamera(name);
		if(!camera)
		{
			cam.setDefault();
			return in;
		}
		cam.setCamera(camera);

		//Create the cam;
		in>>(*cam.m_camera);
		return in;
	}


private :
	BaseCamera::SPtr m_camera;
	unsigned m_needReset;
    unsigned m_id;
};

}

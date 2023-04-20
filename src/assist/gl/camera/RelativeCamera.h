#pragma once

#include <assist/gl/type/BoundingBox.h>
#include <assist/core/type/Vec.h>
#include <assist/core/type/Quat.h>
#include <assist/core/type/RigidTypes.h>
#include <assist/gl/camera/BaseCamera.h>


namespace assist::gl
{

class RelativeCamera : public BaseCamera
{
public:
	RelativeCamera() = default;

	virtual ~RelativeCamera() = default;

	virtual void resetCamera(BoundingBox &sceneBBox)
	{
		m_simulation_size = sceneBBox.norm();

		m_position = Vector3(sceneBBox.minBBoxPtr()[0] + sceneBBox.maxBBoxPtr()[0],
							 sceneBBox.minBBoxPtr()[1] + sceneBBox.maxBBoxPtr()[1],
							 sceneBBox.minBBoxPtr()[2] + sceneBBox.maxBBoxPtr()[2]) * 0.5f  ;
		m_position[2] = sceneBBox.maxBBoxPtr()[2];

		m_distance = m_simulation_size * 0.5;
		m_distanceSet = true;


		m_orientation = Quat::identity();
		m_lookAt = computeLookAt();
	}

	virtual void setBBox(BoundingBox &sceneBBox)
	{
		m_simulation_size = sceneBBox.norm();
		if(!m_distanceSet)
		{
			m_distance = m_simulation_size * 0.5;
			m_distanceSet = true;
			m_lookAt = computeLookAt();

		}
	}


	Vector3 computeLookAt()
	{
		Vector3 Z = m_orientation.rotate(Vector3(0, 0, -1));
		return  m_position + Z * m_distance;
	}

	Vector3 computeCameraPose(Vector3 _lookAt)
	{
		Vector3 Z = m_orientation.rotate(Vector3(0, 0, -1));
		return  _lookAt - Z * m_distance;
	}

    void mouseLeftPressed(int /*x*/, int /*y*/)
	{
		m_saved_lookAt =  computeLookAt();
		m_clicked_orientation = m_orientation;

		m_camera_mode = 1;
	}

    void mouseRightPressed(int /*x*/, int /*y*/)
	{
		m_saved_lookAt =  computeLookAt();
		m_clicked_orientation = m_orientation;

		m_camera_mode = 2;
	}

	void mouseReleased()
	{
		m_camera_mode = 0;
		m_lookAt = computeLookAt();
	}

	virtual void wheelEvent(double delta,bool ctrlPressed) override
	{
		m_camera_mode = 0;
		if(!ctrlPressed)
		{
			zoomCamera(delta * 50);
		}
		else
		{
			zoomFovy(delta);
		}
	}


	void mouseMoveEvent(int x, int y)
	{
		int dx = x ;
		int dy = y ;
		if (m_camera_mode == 1) rotateCamera(dx, dy);
		else if (m_camera_mode == 2) translateCamera(dx, dy);
		else if (m_camera_mode == 3) zoomCamera(dy);
	}

	void rotateCamera(int dx, int dy)
	{
		Quat qx = Quat(Vector3(0, 1, 0), dx * -0.005);
		Quat qy = Quat(Vector3(1, 0, 0), dy * -0.005);

		m_orientation = m_clicked_orientation * qx * qy;
		m_position = computeCameraPose(m_lookAt);

//		std::cout<<m_distance<<std::endl;
	}

	void translateCamera(int dx, int dy)
	{
		Vector3 X = m_orientation.rotate(Vector3(1, 0, 0)) * 0.001 * m_simulation_size;
		Vector3 Y = m_orientation.rotate(Vector3(0, 1, 0)) * 0.001 * m_simulation_size;


		m_lookAt = m_saved_lookAt- X * dx + Y * dy;
		m_position = computeCameraPose(m_lookAt);

	}

	void zoomCamera(int dy)
	{
		m_distance = m_distance * pow(0.99, dy * 0.1);
		m_position = computeCameraPose(m_lookAt);
	}


private:
	int m_camera_mode;
	Vector3 m_saved_lookAt;
	Vector3 m_lookAt;
	Quat    m_clicked_orientation;

	bool m_distanceSet;
	double m_distance;

};


}

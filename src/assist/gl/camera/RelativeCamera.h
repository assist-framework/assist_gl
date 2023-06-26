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
    RelativeCamera() {
        initName();
    }

	virtual ~RelativeCamera() = default;

    virtual void resetCamera() {
        m_position = Vector3(m_simulation_bbox.minBBoxPtr()[0] + m_simulation_bbox.maxBBoxPtr()[0],
                             m_simulation_bbox.minBBoxPtr()[1] + m_simulation_bbox.maxBBoxPtr()[1],
                             m_simulation_bbox.minBBoxPtr()[2] + m_simulation_bbox.maxBBoxPtr()[2]) * 0.5f  ;
        m_position[2] = m_simulation_bbox.maxBBoxPtr()[2];

        m_distance = m_simulation_bbox.norm() * 0.5;
		m_distanceSet = true;


		m_orientation = Quat::identity();
		m_lookAt = computeLookAt();
	}

//    void draw() override {
////        if(!m_distanceSet) {
////            m_distance = m_simulation_bbox.norm() * 0.5;
////			m_distanceSet = true;
////			m_lookAt = computeLookAt();
////		}

//        BaseCamera::draw();
//	}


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

    void mouseLeftPressed() {
		m_saved_lookAt =  computeLookAt();
		m_clicked_orientation = m_orientation;

		m_camera_mode = 1;
	}

    void mouseRightPressed() override {
		m_saved_lookAt =  computeLookAt();
		m_clicked_orientation = m_orientation;

		m_camera_mode = 2;
	}

    void mouseLeftReleased() override {
        m_camera_mode = 0;
        m_lookAt = computeLookAt();
    }

    void mouseRightReleased() override {
        m_camera_mode = 0;
        m_lookAt = computeLookAt();
    }

    void wheelEvent(double delta,bool ctrlPressed) override {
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

    void translateCamera(int dx, int dy) {
        double simulation_size = m_simulation_bbox.norm();
        Vector3 X = m_orientation.rotate(Vector3(1, 0, 0)) * 0.001 * simulation_size;
        Vector3 Y = m_orientation.rotate(Vector3(0, 1, 0)) * 0.001 * simulation_size;

		m_lookAt = m_saved_lookAt- X * dx + Y * dy;
		m_position = computeCameraPose(m_lookAt);

	}

    void zoomCamera(int dy) {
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

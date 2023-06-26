#pragma once

#include <assist/gl/type/BoundingBox.h>
#include <assist/core/type/Vec.h>
#include <assist/core/type/Quat.h>
#include <assist/core/type/RigidTypes.h>
#include <assist/gl/camera/BaseCamera.h>

namespace assist::gl {

class AbsoluteCamera : public BaseCamera
{
public:
    AbsoluteCamera() {
        initName();
    }

	virtual ~AbsoluteCamera() = default;

    void mouseLeftPressed() override {
		m_clicked_position = m_position;
		m_clicked_orientation = m_orientation;

		m_camera_mode = 1;
	}

    void mouseRightPressed() override {
        m_clicked_position = m_position;
		m_clicked_orientation = m_orientation;

		m_camera_mode = 2;
	}

    void mouseLeftReleased() override {
        m_camera_mode = 0;
    }

    void mouseRightReleased() override {
        m_camera_mode = 0;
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

	virtual void mouseMoveEvent(int x, int y) override
	{
		int dx = x ;
		int dy = y ;
		if (m_camera_mode == 1) rotateCamera(dx, dy);
		else if (m_camera_mode == 2) translateCamera(dx, dy);
		else if (m_camera_mode == 3) zoomCamera(dy);
	}

	virtual void rotateCamera(int dx, int dy) override
	{
        Vector3 Z = m_clicked_orientation.rotate(Vector3(0, 0, 1));
        Quat qx = Quat(Vector3(0, 1, 0), dx * -0.002);
		Quat qy = Quat(Vector3(1, 0, 0), dy * -0.002);

		m_orientation = m_clicked_orientation * qx * qy;
		Vector3 newZ = m_orientation.rotate(Vector3(0, 0, 1));

        double simulation_size = m_simulation_bbox.norm();
        m_position = m_clicked_position - Z*simulation_size*0.5 + newZ*simulation_size*0.5;
	}

    virtual void translateCamera(int dx, int dy) override {
        double simulation_size = m_simulation_bbox.norm();

        Vector3 X = m_orientation.rotate(Vector3(1, 0, 0)) * 0.001 * simulation_size;
        Vector3 Y = m_orientation.rotate(Vector3(0, 1, 0)) * 0.001 * simulation_size;

        m_position = m_clicked_position - X * dx + Y * dy;
	}

    virtual void zoomCamera(int dy) override {
        double simulation_size = m_simulation_bbox.norm();

        Vector3 Z = m_orientation.rotate(Vector3(0, 0, -1));

        m_position = m_position + Z*dy*simulation_size*0.0002;
	}




private:
	int m_camera_mode;
    Vector3 m_clicked_position;
    Quat    m_clicked_orientation;

};


}

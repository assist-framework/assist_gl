#pragma once

#include <ros2/flow/type/BoundingBox.h>
#include <ros2/flow/type/Vec.h>
#include <ros2/flow/type/Quat.h>


namespace ros2::flow::gl
{

class GLCamera
{
public:
	GLCamera() = default;

	virtual ~GLCamera() = default;

	void resetCamera(BoundingBox &sceneBBox)
	{
		m_simulation_size = sceneBBox.norm();

		m_lookAt = Vector3(sceneBBox.minBBoxPtr()[0] + sceneBBox.maxBBoxPtr()[0],
						   sceneBBox.minBBoxPtr()[1] + sceneBBox.maxBBoxPtr()[1],
						   sceneBBox.minBBoxPtr()[2] + sceneBBox.maxBBoxPtr()[2]) * 0.5f;

		m_distance = m_simulation_size * 1.2f;
		m_orientation = Quat::identity();
	}

	double getSimulationSize() const
	{
		return m_simulation_size;
	}

	void setCamera()
	{
		Vector3 Y = m_orientation.rotate(Vector3(0, 1, 0));
		Vector3 Z = m_orientation.rotate(Vector3(0, 0, -1));

		Vector3 camera_position = m_lookAt + Z * m_distance;
		Vector3 camera_lookAt = m_lookAt;

		glMatrixMode(GL_MODELVIEW);  // Select The Model View Matrix
		glLoadIdentity();               // Reset The Model View Matrix
		gluLookAt(camera_position[0], camera_position[1], camera_position[2],
				  camera_lookAt[0], camera_lookAt[1], camera_lookAt[2],
				  Y[0], Y[1], Y[2]);

		GLint viewport[4];
		glGetIntegerv(GL_VIEWPORT, viewport);
		unsigned width = viewport[2];
		unsigned height = viewport[3];

		flow::gl::BoundingBox bbox;
//		for (auto it = m_visuals.begin(); it != m_visuals.end(); it++)
//		{
//			it->second->computeBBox(&bbox);
//		}
//
//		if (bbox.norm() > 1.2 * getSimulationSize())
//		{
//			resetCamera(bbox);
//		}

		glViewport(0, 0, width, height);
		glMatrixMode(GL_PROJECTION);  // Select The Projection Matrix
		glLoadIdentity();                // Reset The Projection Matrix
		gluPerspective(40, (GLdouble) width / (GLdouble) height, 0.001 * getSimulationSize(),
					   100.0 * getSimulationSize());
//
//		for (auto it = m_visuals.cbegin(); it != m_visuals.cend(); it++)
//			it->second->draw();
	}


	void mouseLeftPressed(int x, int y)
	{
		m_mouse_x = x;
		m_mouse_y = y;
		m_camera_mode = 1;
	}

	void mouseRightPressed(int x, int y)
	{
		m_mouse_x = x;
		m_mouse_y = y;
		m_camera_mode = 2;
	}

	void mouseReleased()
	{
		m_camera_mode = 0;
	}

	void wheelEvent(double delta)
	{
		m_camera_mode = 0;
		zoomCamera(delta);
	}

	void mouseMoveEvent(int x, int y)
	{
		int dx = x - m_mouse_x;
		int dy = y - m_mouse_y;

		m_mouse_x = x;
		m_mouse_y = y;

		if (m_camera_mode == 1) rotateCamera(dx, dy);
		else if (m_camera_mode == 2) translateCamera(dx, dy);
		else if (m_camera_mode == 3) zoomCamera(dy);
	}

	void rotateCamera(int dx, int dy)
	{
		Quat qx = Quat(Vector3(0, 1, 0), dx * -0.005);
		Quat qy = Quat(Vector3(1, 0, 0), dy * 0.005);

		m_orientation = m_orientation * qx * qy;
	}

	void translateCamera(int dx, int dy)
	{
		Vector3 X = m_orientation.rotate(Vector3(1, 0, 0)) * 0.001 * m_simulation_size;
		Vector3 Y = m_orientation.rotate(Vector3(0, 1, 0)) * 0.001 * m_simulation_size;

		m_lookAt = m_lookAt + X * dx + Y * dy;
	}

	void zoomCamera(int dy)
	{
		m_distance = m_distance * pow(0.99, dy * 0.1);
	}


	friend std::istream& operator>>(std::istream& in ,GLCamera& cam)
	{
		in >> cam.m_lookAt;
		in >> cam.m_orientation;
		in >> cam.m_distance;
		return in;
	}

	friend std::ostream & operator<<(std::ostream& out ,const GLCamera& cam)
	{
		return out<<cam.m_lookAt<<" "<<cam.m_orientation<<" "<<cam.m_distance;
	}

private:
	int m_mouse_x;
	int m_mouse_y;
	int m_camera_mode;
	Vector3 m_lookAt;
	Quat m_orientation;
	double m_distance;
	double m_simulation_size;
};


}
#pragma once

#include <ros2/flow/type/BoundingBox.h>
#include <ros2/flow/type/Vec.h>
#include <ros2/flow/type/Quat.h>
#include <ros2/flow/type/RigidTypes.h>


namespace ros2::flow::gl
{

class AbsoluteCamera
{
public:
	AbsoluteCamera() : m_fovy(40.0)  {};

	virtual ~AbsoluteCamera() = default;

	void resetCamera(BoundingBox &sceneBBox)
	{

		m_simulation_size = sceneBBox.norm();

		m_position = Vector3(sceneBBox.minBBoxPtr()[0] + sceneBBox.maxBBoxPtr()[0],
						   sceneBBox.minBBoxPtr()[1] + sceneBBox.maxBBoxPtr()[1],
						   sceneBBox.minBBoxPtr()[2] + sceneBBox.maxBBoxPtr()[2]) * 0.5f  ;
		m_position[2] = sceneBBox.maxBBoxPtr()[2];

		m_distance = m_simulation_size /10.0;
		m_orientation = Quat::identity();
	}

	double getSimulationSize() const
	{
		return m_simulation_size;
	}

	void saveView()
	{
		m_saved_position = m_position;
		m_saved_orientation = m_orientation;
	}


	void loadView()
	{
		m_position = m_saved_position;
		m_orientation = m_saved_orientation;
	}



	void setCamera()
	{
		Vector3 Y = m_orientation.rotate(Vector3(0, 1, 0));
		Vector3 Z = m_orientation.rotate(Vector3(0, 0, -1));

		Vector3 camera_lookAt = m_position + Z;

		glMatrixMode(GL_MODELVIEW);  // Select The Model View Matrix
		glLoadIdentity();               // Reset The Model View Matrix
		gluLookAt(m_position[0], m_position[1], m_position[2],
				  camera_lookAt[0], camera_lookAt[1], camera_lookAt[2],
				  Y[0], Y[1], Y[2]);

		GLint viewport[4];
		glGetIntegerv(GL_VIEWPORT, viewport);
		unsigned width = m_viewPort[0];
		unsigned height = m_viewPort[1];



		glViewport(0, 0, width,height);
		glMatrixMode(GL_PROJECTION);  // Select The Projection Matrix
		glLoadIdentity();                // Reset The Projection Matrix
		gluPerspective(m_fovy, (GLdouble) width / (GLdouble) height,0.001 * getSimulationSize(),
                100.0 * getSimulationSize());
//
//		for (auto it = m_visuals.cbegin(); it != m_visuals.cend(); it++)
//			it->second->draw();
	}

	void setViewPort(ImVec2 _vp)
	{
		m_viewPort = Vec2i(_vp.x,_vp.y);
	}


	void mouseLeftPressed(int x, int y)
	{
		m_clicked_position = m_position;
		m_clicked_orientation = m_orientation;

		m_camera_mode = 1;
	}

	void mouseRightPressed(int x, int y)
	{
        m_clicked_position = m_position;
		m_clicked_orientation = m_orientation;

		m_camera_mode = 2;
	}

	void mouseReleased()
	{
		m_camera_mode = 0;
	}

	void wheelEvent(double delta,bool ctrlPressed)
	{
        if(!ctrlPressed)
        {
            m_camera_mode = 0;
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
        ///TODO
        Vector3 Z = m_orientation.rotate(Vector3(0, 0, -1));
        Quat qx = Quat(Vector3(0, 1, 0), dx * -0.001);
        Quat qy = Quat(Vector3(1, 0, 0), dy * 0.001);

        m_position = m_clicked_position - Z*m_simulation_size*0.01 + (qx * qy).rotate(Z*m_simulation_size*0.01);
        m_orientation = m_clicked_orientation * qy.inverse() * qx.inverse();
	}

	void translateCamera(int dx, int dy)
	{
		Vector3 X = m_orientation.rotate(Vector3(1, 0, 0)) * 0.001 * m_simulation_size;
		Vector3 Y = m_orientation.rotate(Vector3(0, 1, 0)) * 0.001 * m_simulation_size;

        m_position = m_clicked_position - X * dx + Y * dy;
	}

	void zoomCamera(int dy)
	{

        Vector3 Z = m_orientation.rotate(Vector3(0, 0, -1));

        m_position = m_position + Z*dy*m_simulation_size*0.0002;
	}



    void zoomFovy(int dy)
    {
        m_fovy=fmin(m_fovy*pow(1.1,-dy),100);

    }


//	Vec<8,double> getCameraPose() const
//	{
//		return Vec<8,double>(m_lookAt[0],m_lookAt[1],m_lookAt[2],
//							 m_orientation[0],m_orientation[1],m_orientation[2],
//				m_distance);
//
//	}
//
	friend std::istream& operator>>(std::istream& in ,AbsoluteCamera& cam)
	{
//		in >> cam.m_lookAt;
//		in >> cam.m_orientation;
//		in >> cam.m_distance;
//		in >> cam.m_simulation_size;
//		in >> cam.m_saved_lookAt;
//		in >> cam.m_saved_orientation;
//		in >> cam.m_saved_distance;
//		in >> cam.m_saved_simulation_size;
		return in;
	}

	friend std::ostream & operator<<(std::ostream& out ,const AbsoluteCamera& cam)
	{
		return out;//<<cam.m_lookAt<<" "<<cam.m_orientation<<" "<<cam.m_distance<<" "<<cam.m_simulation_size<<" "<<cam.m_saved_lookAt<<" "<<cam.m_saved_orientation<<" "<<cam.m_saved_distance<<" "<<cam.m_saved_simulation_size;
	}

private:
	int m_camera_mode;
	Vector3 m_clicked_position;
	Quat    m_clicked_orientation;

	Vec2i   m_viewPort;
	double	m_distance;
	double  m_fovy;

    Vector3 m_saved_position;
    Quat    m_saved_orientation;

	Vector3 m_position;
	Quat m_orientation;
	double m_simulation_size;
};


}
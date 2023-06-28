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

    Params<double> d_fovy;

    RelativeCamera()
    : d_fovy(initParams(&d_fovy,40.00, "fovy", "fovy of camera"))
    , m_initialized(false){}

	virtual ~RelativeCamera() = default;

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

    void mouseLeftPressed() override {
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


    void mouseMoveEvent(int x, int y) override {
		int dx = x ;
		int dy = y ;
		if (m_camera_mode == 1) rotateCamera(dx, dy);
		else if (m_camera_mode == 2) translateCamera(dx, dy);
		else if (m_camera_mode == 3) zoomCamera(dy);
	}

    void rotateCamera(int dx, int dy) override {
		Quat qx = Quat(Vector3(0, 1, 0), dx * -0.005);
		Quat qy = Quat(Vector3(1, 0, 0), dy * -0.005);

		m_orientation = m_clicked_orientation * qx * qy;
		m_position = computeCameraPose(m_lookAt);

//		std::cout<<m_distance<<std::endl;
	}

    void translateCamera(int dx, int dy) override {
        double simulation_size = m_simulation_bbox.norm();
        Vector3 X = m_orientation.rotate(Vector3(1, 0, 0)) * 0.001 * simulation_size;
        Vector3 Y = m_orientation.rotate(Vector3(0, 1, 0)) * 0.001 * simulation_size;

		m_lookAt = m_saved_lookAt- X * dx + Y * dy;
		m_position = computeCameraPose(m_lookAt);

	}

    void zoomCamera(int dy) override {
        std::cout << "ZOOM" << std::endl;
		m_distance = m_distance * pow(0.99, dy * 0.1);
		m_position = computeCameraPose(m_lookAt);
	}

    virtual void preDrawScene() {
        if (!m_initialized) resetCamera();

        Quat ori = getOrientation();
        Vector3 pos = getPosition();
        Vec2i viewPort = getViewPort();


        Vector3 Y = ori.rotate(Vector3(0, 1, 0));
        Vector3 Z = ori.rotate(Vector3(0, 0, -1));

        Vector3 camera_lookAt = pos + Z;

        glMatrixMode(GL_MODELVIEW);  // Select The Model View Matrix
        glLoadIdentity();               // Reset The Model View Matrix
        gluLookAt(pos[0], pos[1], pos[2],
                  camera_lookAt[0], camera_lookAt[1], camera_lookAt[2],
                  Y[0], Y[1], Y[2]);

//        GLint viewport[4];
//        glGetIntegerv(GL_VIEWPORT, viewport);
//        unsigned width = viewPort[0];
//        unsigned height = viewPort[1];

        glViewport(0, 0, viewPort[0],viewPort[1]);
        glMatrixMode(GL_PROJECTION);  // Select The Projection Matrix
        glLoadIdentity();                // Reset The Projection Matrix
        gluPerspective(getFovy(), (GLdouble) viewPort[0] / (GLdouble) viewPort[1],0.001 * getSimulationSize(),
                       100.0 * getSimulationSize());
    }

    void postDrawScene() {}

//    virtual void resetCamera() {
//        m_position = Vector3(m_simulation_bbox.minBBoxPtr()[0] + m_simulation_bbox.maxBBoxPtr()[0],
//                             m_simulation_bbox.minBBoxPtr()[1] + m_simulation_bbox.maxBBoxPtr()[1],
//                             m_simulation_bbox.minBBoxPtr()[2] + m_simulation_bbox.maxBBoxPtr()[2]) * 0.5f  ;
//        m_position[2] = m_simulation_bbox.maxBBoxPtr()[2];

//        m_distance = m_simulation_bbox.norm() * 0.5;
//		m_distanceSet = true;


//		m_orientation = Quat::identity();
//		m_lookAt = computeLookAt();
//	}

    virtual void resetCamera() override {
        m_position = Vector3(m_simulation_bbox.minBBoxPtr()[0] + m_simulation_bbox.maxBBoxPtr()[0],
                             m_simulation_bbox.minBBoxPtr()[1] + m_simulation_bbox.maxBBoxPtr()[1],
                             m_simulation_bbox.minBBoxPtr()[2] + m_simulation_bbox.maxBBoxPtr()[2]) * 0.5f  ;
        m_position[2] = m_simulation_bbox.maxBBoxPtr()[2];

        m_orientation = Quat::identity();

        m_distance = m_simulation_bbox.norm() * 0.5;

        m_initialized = true;
    }

    virtual void setOrientation(const Quat & _orientation) { m_orientation = _orientation; }

    virtual void setPosition(const Vector3 & _position) { m_position = _position; }

    virtual Vector3 getPosition() const {return m_position;}

    virtual Quat getOrientation() const {return m_orientation;}

    virtual Vec2i getViewPort() const {return m_viewPort;}

    virtual double getFovy() const { return d_fovy.getValue(); }

    virtual void setFovy(double _fovy) {
        d_fovy.setValue(fmin(_fovy,100.0));
    }

    void zoomFovy(int dw) {
        setFovy(d_fovy.getValue()*pow(1.1,-dw));
    }

private:
    bool m_initialized;
	int m_camera_mode;
	Vector3 m_saved_lookAt;
	Vector3 m_lookAt;
	Quat    m_clicked_orientation;

	bool m_distanceSet;
	double m_distance;

    Quat m_orientation;
    Vec3d m_position;
};


}

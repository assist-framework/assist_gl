#pragma once

#include <assist/gl/type/BoundingBox.h>
#include <assist/core/type/Vec.h>
#include <assist/core/type/Quat.h>
#include <assist/core/type/RigidTypes.h>
#include <assist/gl/camera/BaseCamera.h>
#include <assist/gl/GLContext.h>

namespace assist::gl {

class AbsoluteCamera : public BaseCamera
{
public:

    Params<double> d_fovy;
    Params<Vec3d> d_position;
    Params<Quatd> d_orientation;

    AbsoluteCamera()
    : d_fovy(initParams(&d_fovy,40.00, "fovy", "fovy of camera"))
    , d_position(initParams(&d_position, "position", "fovy of camera"))
    , d_orientation(initParams(&d_orientation, "orientation", "fovy of camera"))
    {}

	virtual ~AbsoluteCamera() = default;


	void setCameraName(const std::string & n) { m_name = n; }


    void mouseLeftPressed(int x, int y) override {
        m_x = x;
        m_y = y;

		m_clicked_position = d_position.getValue();
		m_clicked_orientation = d_orientation.getValue();

		m_camera_mode = 1;
	}

    const std::string getClassName() override { return "AbsoluteCamera"; }

    void mouseRightPressed(int x, int y) override {
        m_x = x;
        m_y = y;

        m_clicked_position = d_position.getValue();
		m_clicked_orientation = d_orientation.getValue();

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
        int dx = x-m_x;
        int dy = y-m_y;

		if (m_camera_mode == 1) rotateCamera(dx, dy);
		else if (m_camera_mode == 2) translateCamera(dx, dy);
		else if (m_camera_mode == 3) zoomCamera(dy);
	}

    virtual void rotateCamera(int dx, int dy) {
        Vector3 Z = m_clicked_orientation.rotate(Vector3(0, 0, 1));
        Quat qx = Quat(Vector3(0, 1, 0), dx * -0.002);
		Quat qy = Quat(Vector3(1, 0, 0), dy * -0.002);

		d_orientation.setValue(m_clicked_orientation * qx * qy);
		Vector3 newZ = d_orientation.getValue().rotate(Vector3(0, 0, 1));

        double simulation_size = getContext()->getSimulationSize();
        d_position.setValue(m_clicked_position - Z*simulation_size*0.5 + newZ*simulation_size*0.5);
	}

    virtual void translateCamera(int dx, int dy) {
        double simulation_size = getContext()->getSimulationSize();

        Vector3 X = d_orientation.getValue().rotate(Vector3(1, 0, 0)) * 0.001 * simulation_size;
        Vector3 Y = d_orientation.getValue().rotate(Vector3(0, 1, 0)) * 0.001 * simulation_size;

		d_position.setValue(m_clicked_position - X * dx + Y * dy);
	}

    virtual void zoomCamera(int dy) {
        double simulation_size = getContext()->getSimulationSize();

        Vector3 Z = d_orientation.getValue().rotate(Vector3(0, 0, -1));

		d_position.setValue(d_position.getValue() + Z*dy*simulation_size*0.0002);
	}

    virtual void preDrawScene() {

        Quat ori = getOrientation();
        Vector3 pos = getPosition();
        Vec2i viewPort = getContext()->getViewPort();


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
        gluPerspective(getFovy(), (GLdouble) viewPort[0] / (GLdouble) viewPort[1],0.001 * getContext()->getSimulationSize(),
                       100.0 * getContext()->getSimulationSize());
    }


    virtual void postDrawScene() override
	{

//		Quat ori = getOrientation();
//		Vector3 pos = getPosition();
////		Vec2i viewPort = getContext()->getViewPort();


//		Vector3 Y = ori.rotate(Vector3(0, 1, 0));
//		Vector3 Z = ori.rotate(Vector3(0, 0, -1));
//		Vector3 camera_lookAt = pos + Z;


//		glMatrixMode(GL_MODELVIEW);  // Select The Model View Matrix
//		glLoadIdentity();               // Reset The Model View Matrix
//		gluLookAt(pos[0], pos[1], pos[2],
//				  camera_lookAt[0], camera_lookAt[1], camera_lookAt[2],
//				  Y[0], Y[1], Y[2]);

//		glEnable(GL_LIGHT1);
//		glEnable(GL_LIGHTING);
//		GLfloat	lightPosition[4] = {10.0,10.0,10.0,1.0};
//		glLightfv(GL_LIGHT1, GL_POSITION, lightPosition);

	}

    virtual void resetCamera() override {
        auto bbox = getContext()->getBBox();

        auto & pos = d_position.beginEdit();
        pos = Vector3(bbox.minBBoxPtr()[0] + bbox.maxBBoxPtr()[0],
                      bbox.minBBoxPtr()[1] + bbox.maxBBoxPtr()[1],
                      bbox.minBBoxPtr()[2] + bbox.maxBBoxPtr()[2]) * 0.5f  ;

        pos[2] = bbox.maxBBoxPtr()[2];
        pos.end();

        d_orientation.setValue(Quat::identity());
    }

    virtual void setOrientation(const Quat & _orientation) { d_orientation.setValue(_orientation); }

    virtual void setPosition(const Vector3 & _position) { d_position.setValue(_position); }

    virtual Vector3 getPosition() const {return d_position.getValue();}

    virtual Quat getOrientation() const {return d_orientation.getValue();}

    virtual double getFovy() const { return d_fovy.getValue(); }

    virtual void setFovy(double _fovy) {
        d_fovy.setValue(fmin(_fovy,100.0));
    }

    void zoomFovy(int dw) {
        setFovy(d_fovy.getValue()*pow(1.1,-dw));
    }

    //no node associated to this camera
    inline core::BaseNode::WPtr getNode() override { return core::BaseNode::WPtr();}

private:
    int m_camera_mode;
    Vector3 m_clicked_position;
    Quat    m_clicked_orientation;

    int m_x,m_y;
};


}

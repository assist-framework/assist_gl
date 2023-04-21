#pragma once

#include <assist/gl/type/BoundingBox.h>
#include <assist/core/type/Vec.h>
#include <assist/core/type/Quat.h>
#include <assist/core/type/RigidTypes.h>
#include <assist/core/type/Vec.h>
#include <assist/gl/visual/VisualFactory.h>
#include <assist/core/helper/NameDecoder.h>
#include <GL/glu.h>
#include <memory>


namespace assist::gl
{

class BaseCamera
{
public:

    typedef std::shared_ptr<BaseCamera> SPtr;

    BaseCamera()
    : m_fovy(40.0) {}

    virtual ~BaseCamera() = default;

    virtual std::string getName() const final { return core::helper::NameDecoder::decodeClassName(typeid(*this));	}

    virtual void draw() {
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

        GLint viewport[4];
        glGetIntegerv(GL_VIEWPORT, viewport);
        unsigned width = viewPort[0];
        unsigned height = viewPort[1];



        glViewport(0, 0, width,height);
        glMatrixMode(GL_PROJECTION);  // Select The Projection Matrix
        glLoadIdentity();                // Reset The Projection Matrix
        gluPerspective(getFovy(), (GLdouble) width / (GLdouble) height,0.001 * getSimulationSize(),
                       100.0 * getSimulationSize());
    }

    virtual Quat getOrientation() const {return m_orientation;}

    virtual Vector3 getPosition() const {return m_position;}

    virtual Vec2i getViewPort() const {return m_viewPort;}

    virtual double getFovy() const { return m_fovy; }

    virtual double getSimulationSize() const {
        return m_simulation_bbox.norm();
    }


    void saveView()
    {
        m_saved_position = m_position;
        m_saved_orientation = m_orientation;
        m_saved_fovy = m_fovy;
    }


    void loadView()
    {
        m_position = m_saved_position;
        m_orientation = m_saved_orientation;
        m_fovy = m_saved_fovy;

    }


    virtual void setOrientation( Quat _orientation) { m_orientation = _orientation; }

    virtual void setPosition(Vector3 _position) { m_position = _position; }

    virtual void setViewPort(Vec2i _viewPort) { m_viewPort = _viewPort; }

    virtual void setFovy(double _fovy) { m_fovy = fmin(_fovy,100.0); }

    virtual void clearBBox() {
        m_simulation_bbox.clear();
    }

    void zoomFovy(int dw) {	setFovy(m_fovy*pow(1.1,-dw)); }


    friend std::istream& operator>>(std::istream& in ,BaseCamera& cam)
    {
        in >> cam.m_position;
        in >> cam.m_orientation;
        in >> cam.m_fovy;
        in >> cam.m_simulation_bbox;
        in >> cam.m_saved_position;
        in >> cam.m_saved_orientation;
        in >> cam.m_saved_fovy;
//		in >> cam.m_viewPort;
        return in;
    }

    friend std::ostream & operator<<(std::ostream& out ,const BaseCamera& cam)
    {

        out << cam.m_position <<' ';
        out << cam.m_orientation <<' ';
        out << cam.m_fovy <<' ';
        out << cam.m_simulation_bbox <<' ';
        out << cam.m_saved_position <<' ';
        out << cam.m_saved_orientation <<' ';
        out << cam.m_saved_fovy/* <<' '*/;
//		out << cam.m_viewPort;

        return out;
    }

    BaseCamera& operator=(const BaseCamera& cam)
    {

        m_position = cam.m_position;
        m_orientation = cam.m_orientation ;
        m_fovy = cam.m_fovy ;
        m_simulation_bbox = cam.m_simulation_bbox ;
        m_saved_position = cam.m_saved_position ;
        m_saved_orientation = cam.m_saved_orientation ;
        m_saved_fovy = cam.m_saved_fovy;
        m_viewPort = cam.m_viewPort;

        return (*this);
    }

    virtual void resetCamera() {
        m_position = Vector3(m_simulation_bbox.minBBoxPtr()[0] + m_simulation_bbox.maxBBoxPtr()[0],
                             m_simulation_bbox.minBBoxPtr()[1] + m_simulation_bbox.maxBBoxPtr()[1],
                             m_simulation_bbox.minBBoxPtr()[2] + m_simulation_bbox.maxBBoxPtr()[2]) * 0.5f  ;
        m_position[2] = m_simulation_bbox.maxBBoxPtr()[2];

        m_orientation = Quat::identity();
    }

    virtual void mouseLeftPressed(int /*x*/, int /*y*/) {}

    virtual void mouseRightPressed(int /*x*/, int /*y*/) {}

    virtual void mouseReleased() {}

    virtual void mouseMoveEvent(int /*x*/, int /*y*/) {}

    virtual void wheelEvent(double /*delta*/,bool /*ctrlPressed*/) {}

    virtual void rotateCamera(int /*dx*/, int /*dy*/) {}

    virtual void translateCamera(int /*dx*/, int /*dy*/) {}

    virtual void zoomCamera(int /*dy*/) {}

    inline assist::gl::BoundingBox & getBBox() { return m_simulation_bbox; }

protected:

    Quat m_orientation;
    Vec3d m_position;
    assist::gl::BoundingBox m_simulation_bbox;
    double m_fovy;

    Quat   m_saved_orientation;
    Vec3d  m_saved_position;
    double m_saved_fovy;

    Vec2i m_viewPort;


};

}

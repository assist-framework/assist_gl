#pragma once

#include <assist/gl/type/BoundingBox.h>
#include <assist/core/type/Vec.h>
#include <assist/core/type/Quat.h>
#include <assist/core/type/RigidTypes.h>
#include <assist/gl/camera/BaseCamera.h>
#include <assist/gl/GLContext.h>

namespace assist::gl {

class AbsoluteCamera : public BaseCamera {
public:

    Params<std::string> d_name;
    Params<double> d_fovy;
    Params<Vec3d> d_origin;
    Params<double> d_distance;
    Params<Quatd> d_orientation;

    AbsoluteCamera()
    : BaseCamera()
    , d_name(_init(std::string("AbsoluteCamera"),"name", "Name of the camera"))
    , d_fovy(_init(40.00, "fovy", "fovy of the camera"))
    , d_origin(_init("position", "Origin around which the camera turns"))
    , d_distance(_init("distance", "Distance from the origin"))
    , d_orientation(_init("orientation", "Orientation of the camera"))
    {}

    void init(VisualFlags * ) override {
        resetCamera();
    }

    virtual ~AbsoluteCamera() = default;

    const char * getName() const override { return d_name.getValue().c_str(); }

    std::string getClassName() const override { return "AbsoluteCamera"; }

    std::string getGlClassName() const override { return "AbsoluteCamera"; }

    void renderCamera(unsigned w,unsigned h) override {
        gluPerspective(getFovy(),
                       (GLdouble) w / (GLdouble) h,
                       0.001 * GLContext::getGlContext()->getSimulationSize(),
                       100.0 * GLContext::getGlContext()->getSimulationSize());


        const Quat & ori = getOrientation();

        Vector3 up = ori.rotate(Vector3(0, 1, 0));
        Vector3 front = ori.rotate(Vector3(0, 0, -1));

        Vector3 camera_lookAt = getPosition();
        Vector3 pos = camera_lookAt - front * d_distance.getValue();

        gluLookAt(pos[0], pos[1], pos[2],
                  camera_lookAt[0], camera_lookAt[1], camera_lookAt[2],
                  up[0], up[1], up[2]);
    }

    void mouseLeftPressed(int x, int y) override {
        m_clicked_pos = {x, y};

		m_clicked_position = d_origin.getValue();
		m_clicked_orientation = d_orientation.getValue();

		m_camera_mode = 1;
	}

    void mouseRightPressed(int x, int y) override {
        m_clicked_pos = {x, y};

        m_clicked_position = d_origin.getValue();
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
        if(ctrlPressed)
            zoomFovy(delta);
        else
            zoomCamera(-delta);
	}

    virtual void mouseMoveEvent(int x, int y) override {
        Vec2i dp = Vec2i{x, y} - m_clicked_pos;

		if (m_camera_mode == 1) rotateCamera(dp);
		else if (m_camera_mode == 2) translateCamera(dp);
	}

    virtual void rotateCamera(Vec2i dp) {
        Quat qx = Quat(m_clicked_orientation.inverseRotate(Vector3(0, 1, 0)), dp.x() * -0.002);
		Quat qy = Quat(Vector3(1, 0, 0), dp.y() * -0.002);

		d_orientation.setValue(m_clicked_orientation * qx * qy);
	}

    virtual void translateCamera(Vec2i dp) {
        auto coeff = 0.001 * (d_distance.getValue());
        Vector3 right = d_orientation.getValue().rotate(Vector3(1, 0, 0)) * coeff;
        Vector3 up = d_orientation.getValue().rotate(Vector3(0, 1, 0)) * coeff;
        Vector3 displacement = right * dp.x() - up * dp.y();

		d_origin.setValue(m_clicked_position - displacement);
	}

    virtual void zoomCamera(int dy) {
        auto& d = d_distance.beginEdit();
        d += 0.1f * dy * d;
        if(d < 1)
            d = 1;
        d_distance.endEdit();
	}

    void resetCamera() override {
        if (! needInit()) return;
        set_need_init(false);

        const auto & bbox = GLContext::getGlContext()->getBBox();

        auto & pos = d_origin.beginEdit();
        pos = Vector3(bbox.minBBoxPtr()[0] + bbox.maxBBoxPtr()[0],
                      bbox.minBBoxPtr()[1] + bbox.maxBBoxPtr()[1],
                      bbox.minBBoxPtr()[2] + bbox.maxBBoxPtr()[2]) * 0.5f  ;

        pos[2] = bbox.maxBBoxPtr()[2];
        pos.end();

        d_orientation.setValue(Quat::identity());
        
        d_distance.setValue(GLContext::getGlContext()->getSimulationSize());
    }
    
    virtual Vector3 getPosition() const {return d_origin.getValue();}

    virtual Quat getOrientation() const {return d_orientation.getValue();}

    virtual double getFovy() const { return d_fovy.getValue(); }

    virtual void setFovy(double _fovy) {
        d_fovy.setValue(fmin(_fovy,100.0));
    }

    void zoomFovy(int dw) {
        setFovy(d_fovy.getValue()*pow(1.1,-dw));
    }

private:
    int m_camera_mode;
    Vector3 m_clicked_position;
    Quat    m_clicked_orientation;
    Vec2i m_clicked_pos;

};


}

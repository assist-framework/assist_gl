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

class BaseCamera : public BaseVisualModel {
public:

    typedef std::shared_ptr<BaseCamera> SPtr;

    BaseCamera()
    {}

    virtual ~BaseCamera() = default;

    void computeBBox(assist::gl::BoundingBox &) override {}

    void draw(BaseCamera *) override {}

    virtual void preDrawScene() = 0;

    virtual void postDrawScene() = 0;

    virtual Quat getOrientation() const = 0;

    virtual Vector3 getPosition() const = 0;

    virtual void setOrientation(const Quat & _orientation) = 0;

    virtual void setPosition(const Vector3 & _position) = 0;

    virtual void resetCamera() = 0;

    virtual Vec2i getViewPort() const {return m_viewPort;}

    virtual Vec2i getScreenSize() const {return m_screenSize;}

    virtual double getSimulationSize() const {
        return m_simulation_bbox.norm();
    }

    virtual void setViewPort(unsigned x,unsigned y) { m_viewPort = Vec2i(x,y); }

    virtual void setScreenSize(unsigned x,unsigned y) { m_screenSize = Vec2i(x,y); }

    virtual void clearBBox() {
        m_simulation_bbox.clear();
    }

    inline void set(const BaseCamera * cam) {
        if (cam == NULL) return;
        setPosition(cam->getPosition());
        setOrientation(cam->getOrientation());
        m_simulation_bbox = cam->m_simulation_bbox ;
        m_viewPort = cam->m_viewPort;
    }



    virtual void mouseLeftPressed() {}

    virtual void mouseRightPressed() {}

    virtual void mouseLeftReleased() {}

    virtual void mouseRightReleased() {}

    virtual void mouseMoveEvent(int /*x*/, int /*y*/) {}

    virtual void wheelEvent(double /*delta*/,bool /*ctrlPressed*/) {}

    virtual void rotateCamera(int /*dx*/, int /*dy*/) {}

    virtual void translateCamera(int /*dx*/, int /*dy*/) {}

    virtual void zoomCamera(int /*dy*/) {}

    inline assist::gl::BoundingBox & getBBox() { return m_simulation_bbox; }

protected:

    assist::gl::BoundingBox m_simulation_bbox;
    Vec2i m_viewPort;
    Vec2i m_screenSize;
};

class CameraContainer {
public:

    virtual BaseCamera::SPtr getCamera() = 0;

};

}

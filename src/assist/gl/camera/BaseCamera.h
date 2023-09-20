#pragma once

#include <assist/core/type/Vec.h>
#include <assist/core/type/Quat.h>
#include <assist/core/type/Vec.h>
#include <assist/gl/visual/VisualFactory.h>

namespace assist::gl {

class GLContext;

class BaseCamera : public BaseVisualModel {
friend class GLContext;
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

    inline void set(const BaseCamera * cam) {
        if (cam == NULL) return;
        setPosition(cam->getPosition());
        setOrientation(cam->getOrientation());
    }

    virtual void mouseLeftPressed(int /*x*/, int /*y*/) {}

    virtual void mouseRightPressed(int /*x*/, int /*y*/) {}

    virtual void mouseLeftReleased() {}

    virtual void mouseRightReleased() {}

    virtual void mouseMoveEvent(int /*x*/, int /*y*/) {}

    virtual void wheelEvent(double /*delta*/,bool /*ctrlPressed*/) {}

    void setContext(GLContext * c) { m_context = c; }

    GLContext * getContext() { return m_context; }

private:
    GLContext * m_context;
};

class CameraContainer {
public:

    virtual void setCameraNode(core::BaseNode::WPtr ) = 0;

    virtual BaseCamera::SPtr getCamera() = 0;

};

}

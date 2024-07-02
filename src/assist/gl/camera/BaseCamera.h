#pragma once

#include <GL/glew.h>
#include <GL/gl.h>

#include <assist/core/type/Vec.h>
#include <assist/core/type/Quat.h>
#include <assist/core/type/Vec.h>
#include <assist/gl/visual/VisualFactory.h>

namespace assist::gl {

class GLContext;

class BaseCamera {
friend class GLContext;
public:

    typedef std::shared_ptr<BaseCamera> SPtr;
    typedef std::weak_ptr<BaseCamera> WPtr;

    BaseCamera();

    virtual ~BaseCamera();

    virtual std::string getClassName() const = 0;

    virtual const std::vector<std::shared_ptr<core::BaseParameter> > & getCameraParams() const = 0;

    std::string getName() const { return getClassName() + std::to_string(getId()); }

    virtual size_t getId() const { return (size_t) this; }

    virtual void renderCamera(unsigned w,unsigned h) = 0;

    virtual Quat getOrientation() const = 0;

    virtual Vector3 getPosition() const = 0;

//    virtual void setOrientation(const Quat & _orientation) = 0;

//    virtual void setPosition(const Vector3 & _position) = 0;

    virtual void resetCamera() = 0;

//    virtual void update_gl_matrices(const Vec2i & viewPort, const BoundingBox &simu_boox) = 0;

//    inline void set(const BaseCamera * cam) {
//        if (cam == NULL) return;
//        setPosition(cam->getPosition());
//        setOrientation(cam->getOrientation());
//    }

    virtual void mouseLeftPressed(int /*x*/, int /*y*/) {}

    virtual void mouseRightPressed(int /*x*/, int /*y*/) {}

    virtual void mouseLeftReleased() {}

    virtual void mouseRightReleased() {}

    virtual void mouseMoveEvent(int /*x*/, int /*y*/) {}

    virtual void wheelEvent(double /*delta*/,bool /*ctrlPressed*/) {}

//    void setContext(GLContext * c) { m_context = c; }

//    GLContext * getContext() { return m_context; }

//    double * getModelViewMatrix() { return m_viewmatrix; }

//    double * getProjectionMatrix() { return m_projmatrix; }

//    GLint * getViewPort() { return m_viewport; }

//protected:
//    GLContext * m_context;

//    double m_viewmatrix[16];
//    double m_projmatrix[16];
//    GLint m_viewport[4];
};

//class CameraTaskNode : public core::TaskNode {
//public:

//    virtual void setCameraNode(core::BaseNode::WPtr ) = 0;

//    virtual BaseCamera::SPtr getCamera() = 0;

//    virtual BaseCamera::SPtr createCamera() = 0;

//};

}

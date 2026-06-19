#pragma once

#include <GL/glew.h>
#include <GL/gl.h>

#include <assist/core/type/Vec.h>
#include <assist/core/type/Quat.h>
#include <assist/core/type/Vec.h>
#include <assist/gl/visual/OpenglFactory.h>

namespace assist::gl {

class GLContext;

class BaseCamera : public BaseVisualModel {
    friend class CameraFactory;
public:

    typedef std::shared_ptr<BaseCamera> SPtr;
    typedef std::weak_ptr<BaseCamera> WPtr;

    BaseCamera();

    virtual ~BaseCamera();

    virtual const char * getName() const override = 0;

    virtual void renderCamera(unsigned w,unsigned h) = 0;

    virtual void resetCamera() = 0;

    virtual void window_size_changed(int /*x*/, int /*y*/) {}

    virtual void mouseLeftPressed(int /*x*/, int /*y*/) {}

    virtual void mouseRightPressed(int /*x*/, int /*y*/) {}

    virtual void mouseMiddlePressed(int /*x*/, int /*y*/) {}

    virtual void mouseLeftReleased() {}

    virtual void mouseRightReleased() {}

    virtual void mouseMiddleReleased() {}

    virtual void mouseMoveEvent(int /*x*/, int /*y*/) {}

    virtual void wheelEvent(double /*delta*/,bool /*ctrlPressed*/) {}

    std::string getFullName() const { return getName(); }

    Iterable<BaseVisualModel> getChilds() override {
        return core::makeEmptyIterable<BaseVisualModel>();
    }

    bool needInit() { return m_need_init; }

    void set_need_init(bool b) { m_need_init = b; }

private:
    bool m_need_init;

};



}

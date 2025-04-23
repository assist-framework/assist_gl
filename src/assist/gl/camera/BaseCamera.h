#pragma once

#include <GL/glew.h>
#include <GL/gl.h>

#include <assist/core/type/Vec.h>
#include <assist/core/type/Quat.h>
#include <assist/core/type/Vec.h>
#include <assist/gl/visual/VisualFactory.h>

namespace assist::gl {

class GLContext;

class BaseCameraParams {
public:
    typedef std::shared_ptr<BaseCameraParams> SPtr;

    virtual unsigned size() = 0;

    virtual core::BaseParams::SPtr get(unsigned i) = 0;
};

template<class T>
class CameraParams : public BaseCameraParams {
public:
    CameraParams(const std::vector<std::shared_ptr<T> > & v) : m_data(v) {}

    unsigned size() override { return m_data.size(); }

    core::BaseParams::SPtr get(unsigned i) override { return m_data[i]; }

    static BaseCameraParams::SPtr create(const std::vector<std::shared_ptr<T> > & v) { return BaseCameraParams::SPtr(new CameraParams(v)); }

private:
    const std::vector<std::shared_ptr<T> > & m_data;
};

class BaseCamera {
    friend class CameraFactory;
public:

    typedef std::shared_ptr<BaseCamera> SPtr;
    typedef std::weak_ptr<BaseCamera> WPtr;

    BaseCamera();

    virtual ~BaseCamera();

    virtual std::string getClassName() const = 0;

    virtual BaseCameraParams::SPtr getCameraParams() const = 0;

    std::string getName() const { return getClassName() + std::to_string(getCameraId()); }

    virtual size_t getCameraId() const = 0;

    virtual void renderCamera(unsigned w,unsigned h) = 0;

    virtual Quat getOrientation() const = 0;

    virtual Vector3 getPosition() const = 0;

    virtual void resetCamera() = 0;

    virtual void mouseLeftPressed(int /*x*/, int /*y*/) {}

    virtual void mouseRightPressed(int /*x*/, int /*y*/) {}

    virtual void mouseLeftReleased() {}

    virtual void mouseRightReleased() {}

    virtual void mouseMoveEvent(int /*x*/, int /*y*/) {}

    virtual void wheelEvent(double /*delta*/,bool /*ctrlPressed*/) {}

    // virtual void loadFromXml(core::helper::TreeElement::SPtr ) {}

    // virtual void saveToXml(core::helper::TreeElement::SPtr ) {}

};



}

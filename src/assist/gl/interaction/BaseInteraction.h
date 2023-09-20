#pragma once

#include <assist/gl/type/BoundingBox.h>
#include <assist/core/type/Vec.h>
#include <assist/core/type/Quat.h>
#include <assist/core/type/RigidTypes.h>
#include <assist/core/type/Vec.h>
#include <assist/gl/visual/VisualFactory.h>
#include <assist/core/helper/NameDecoder.h>
#include <memory>

namespace assist::gl {

class GLContext;

class BaseInteraction  {
public:

    typedef std::shared_ptr<BaseInteraction> SPtr;

    BaseInteraction()
    {}

    virtual ~BaseInteraction() {}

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

}

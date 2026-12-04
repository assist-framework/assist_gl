#pragma once

#include <assist/gl/type/BoundingBox.h>
#include <assist/core/type/Vec.h>
#include <assist/core/type/Quat.h>
#include <assist/core/type/RigidTypes.h>
#include <assist/core/type/Vec.h>
#include <assist/gl/visual/OpenglFactory.h>
#include <assist/core/helper/NameDecoder.h>
#include <memory>
#include <string>
#include <vector>

namespace assist::gl {

class GLContext;

// Optional capability: use the rendered view, not ambient OpenGL/UI matrices.
class ViewportInteraction {
public:
    virtual ~ViewportInteraction() = default;
    virtual void setInteractionView(const double * view, const double * projection,
                                    const int * viewport) = 0;
    virtual void drawInView() = 0;
};

class BaseInteraction  {
    friend class InteractionFactory;
public:

    typedef std::shared_ptr<BaseInteraction> SPtr;

    BaseInteraction();

    virtual ~BaseInteraction();

    std::string getName() const { return getClassName() + std::to_string(getInteractionId()); }

    virtual std::string getClassName() const = 0;

    virtual Iterable<core::BaseParams> getInteractionParams() const = 0;

    virtual size_t getInteractionId() const = 0;

    virtual void mouseLeftPressed(int /*x*/, int /*y*/) {}

    virtual void mouseRightPressed(int /*x*/, int /*y*/) {}

    virtual void mouseMiddlePressed(int /*x*/, int /*y*/) {}

    virtual void mouseLeftReleased() {}

    virtual void mouseRightReleased() {}

    virtual void mouseMiddleReleased() {}

    virtual void mouseMoveEvent(int /*x*/, int /*y*/) {}

    virtual void wheelEvent(double /*delta*/,bool /*ctrlPressed*/) {}

    virtual void draw() {}

    // Persistent interactions (fixed points, anchors, ...) keep affecting the
    // scene after another input tool is selected. The viewer owns those tools,
    // but their editing markers are shown only while that tool is selected.
    virtual bool hasPersistentState() const { return false; }

    virtual std::vector<std::string> getPersistentItems() const { return {}; }

    virtual void removePersistentItem(std::size_t /*index*/) {}

    virtual void setPersistentVisualsVisible(bool /*visible*/) {}

};

}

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
    friend class InteractionFactory;
public:

    typedef std::shared_ptr<BaseInteraction> SPtr;

    BaseInteraction();

    ~BaseInteraction();

    std::string getName() const { return getClassName() + std::to_string(getInteractionId()); }

    virtual std::string getClassName() const = 0;

    virtual const std::vector<std::shared_ptr<core::BaseParams> > & getInteractionParams() const = 0;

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

    // virtual void loadFromXml(TreeElement::SPtr ) {}

    // virtual void saveToXml(TreeElement::SPtr ) {}

};

}

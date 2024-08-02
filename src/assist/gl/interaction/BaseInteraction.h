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

    std::string getName() const { return getClassName() + std::to_string(getId()); }

    virtual std::string getClassName() const = 0;

    virtual const std::vector<std::shared_ptr<core::BaseParameter> > & getInteractionParams() const = 0;

    virtual size_t getId() const { return (size_t) this; }

    virtual void mouseLeftPressed(int /*x*/, int /*y*/) {}

    virtual void mouseRightPressed(int /*x*/, int /*y*/) {}

    virtual void mouseLeftReleased() {}

    virtual void mouseRightReleased() {}

    virtual void mouseMoveEvent(int /*x*/, int /*y*/) {}

    virtual void wheelEvent(double /*delta*/,bool /*ctrlPressed*/) {}

    virtual void loadFromXml(core::helper::TreeElement::SPtr ) {}

    virtual void saveToXml(core::helper::TreeElement::SPtr ) {}

//    void setContext(GLContext * c) { m_context = c; }

    inline bool isDynamic() const { return m_dynamic; }

private:
    bool m_dynamic;
};

}

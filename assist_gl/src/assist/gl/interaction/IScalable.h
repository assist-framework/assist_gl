#pragma once
#include <assist/core/type/Vec.h>
namespace assist::gl {
class IScalable {
public:
    virtual ~IScalable() = default;
    virtual bool canScale() const = 0;
    virtual Vec3d scalePivot() const = 0;
    virtual bool beginScale() = 0;
    // Positive absolute factors relative to the start of the gesture.
    virtual void previewScale(const Vec3d& absoluteFactors) = 0;
    virtual void endScale(bool commit) = 0;
};
} // namespace assist::gl

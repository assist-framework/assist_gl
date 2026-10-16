#pragma once

#include <assist/core/type/Vec.h>

namespace assist::gl {

// Optional, scene-independent rotation capability of a selected visual.
// Rotation previews are ABSOLUTE relative to the beginning of a drag.
class IRotatable {
public:
    virtual ~IRotatable() = default;
    virtual bool canRotate() const = 0;
    virtual Vec3d rotationPivot() const = 0;
    virtual bool beginRotation() = 0;
    // Normalized world-space axis, signed absolute rotation angle (radians).
    virtual void previewRotation(const Vec3d& axis, double absoluteAngle) = 0;
    virtual void endRotation(bool commit) = 0;
};

} // namespace assist::gl

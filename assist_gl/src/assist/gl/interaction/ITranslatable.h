#pragma once

#include <assist/core/type/Vec.h>

namespace assist::gl {

// Optional view-level capability: a renderer can implement it by multiple
// inheritance, without adding translation APIs to every BaseVisualModel.
// Positions and mapping ownership remain the responsibility of each plugin.
class ITranslatable {
public:
    virtual ~ITranslatable() = default;

    // Return false for readonly, derived/mapped, or unsupported models.
    virtual bool canTranslate() const = 0;

    // World-space pivot of the selected model (not the scene BBox).
    virtual Vec3d translationPivot() const = 0;

    // Capture the source state. No modification until previewTranslation.
    virtual bool beginTranslation() = 0;

    // Absolute world delta relative to the beginning of the drag.
    // Multiple calls must not cumulatively apply the full delta.
    virtual void previewTranslation(const Vec3d& absoluteDelta) = 0;

    // Commit or cancel the session. Cancel restores the initial pose.
    virtual void endTranslation(bool commit) = 0;
};

} // namespace assist::gl

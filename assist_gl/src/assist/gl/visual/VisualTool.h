#pragma once

#include <assist/core/type/Vec.h>

namespace assist::gl {

// Optional capability carried directly by a BaseVisualModel implementation.
// A viewer receives BaseVisualModel* and discovers this mixin with dynamic_cast.
// Neither rendering factories nor interaction factories register capabilities.
class VisualTool {
public:
    enum class Mode : unsigned {
        None = 0u,
        Translate = 1u,
        Rotate = 2u,
        Scale = 4u
    };

    using Capabilities = unsigned;

    static constexpr Capabilities capability(Mode mode) {
        return static_cast<Capabilities>(mode);
    }

    virtual ~VisualTool() = default;

    // Return only supported, currently editable modes; mapped/read-only
    // renderers must reject unsupported operations instead of editing outputs.
    virtual Capabilities transformCapabilities() const = 0;

    bool canTransform(Mode mode) const {
        return mode != Mode::None &&
               (transformCapabilities() & capability(mode)) != 0u;
    }

    // World-space center of the selected visual object, not the whole scene.
    virtual Vec3d transformPivot() const = 0;

    // Each gesture starts a single transform transaction.
    virtual bool beginTransform(Mode mode) = 0;

    // Absolute previews relative to gesture start, not incremental values.
    // A model implementing only one capability may leave the others untouched.
    virtual void previewTranslation(const Vec3d& /*absoluteWorldDelta*/) {}
    virtual void previewRotation(const Vec3d& /*unitWorldAxis*/, double /*absoluteRadians*/) {}
    virtual void previewScale(const Vec3d& /*absolutePositiveFactors*/) {}

    // Commit or restore this gesture. The scene provider owns its data.
    virtual void endTransform(bool commit) = 0;
};

} // namespace assist::gl

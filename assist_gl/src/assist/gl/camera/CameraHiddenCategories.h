#pragma once

#include <string>
#include <vector>

namespace assist::gl {

// Optional interface of a camera: visual categories hidden while a view renders through it (for instance a marker
// that must not be seen from a camera at the tip of a tool). Separate from BaseCamera so that its virtual table is
// unchanged; the view finds it by dynamic_cast (Lilian, 17/11/2026).
class CameraHiddenCategories {
public:
    virtual ~CameraHiddenCategories() = default;
    virtual std::vector<std::string> hiddenCategories() const = 0;
};

} // namespace assist::gl

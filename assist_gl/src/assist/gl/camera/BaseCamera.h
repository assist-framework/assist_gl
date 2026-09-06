#pragma once

#include <GL/glew.h>
#include <GL/gl.h>

#include <algorithm>
#include <cmath>

#include <assist/core/type/Vec.h>
#include <assist/core/type/Quat.h>
#include <assist/gl/type/BoundingBox.h>
#include <assist/gl/visual/OpenglFactory.h>

namespace assist::gl {

class GLContext;

class BaseCamera : public BaseVisualModel {
    friend class CameraFactory;

public:

    typedef std::shared_ptr<BaseCamera> SPtr;
    typedef std::weak_ptr<BaseCamera> WPtr;

    BaseCamera();

    virtual ~BaseCamera();

    virtual const char * getName() const override = 0;

    virtual void renderCamera(unsigned w, unsigned h) = 0;

    virtual void resetCamera() = 0;

    /*
     * Center the camera on bbox and adapt its distance so that bbox fits in
     * the current viewport.
     *
     * Concrete cameras may override this. The default implementation does
     * nothing so that other existing camera classes remain source-compatible.
     */
    virtual void fitBoundingBox(const BoundingBox & /*bbox*/) {}

    virtual void window_size_changed(int x, int y)
    {
        m_viewportWidth = std::max(1, x);
        m_viewportHeight = std::max(1, y);
    }

    virtual void mouseLeftPressed(int /*x*/, int /*y*/) {}

    virtual void mouseRightPressed(int /*x*/, int /*y*/) {}

    virtual void mouseMiddlePressed(int /*x*/, int /*y*/) {}

    virtual void mouseLeftReleased() {}

    virtual void mouseRightReleased() {}

    virtual void mouseMiddleReleased() {}

    virtual void mouseMoveEvent(int /*x*/, int /*y*/) {}

    virtual void wheelEvent(double /*delta*/, bool /*ctrlPressed*/) {}

    std::string getFullName() const { return getName(); }

    Iterable<BaseVisualModel> getChilds() override
    {
        return core::makeEmptyIterable<BaseVisualModel>();
    }

protected:

    double getAspectRatio() const
    {
        return static_cast<double>(m_viewportWidth) /
               static_cast<double>(m_viewportHeight);
    }

    /*
     * Compute a conservative distance that guarantees that the bounding
     * sphere of bbox fits in both the vertical and horizontal field of view.
     *
     * margin > 1 leaves some space around the selected object.
     */
    double computeFitDistance(const BoundingBox &bbox,
                              double fovyDegrees,
                              double margin = 1.15) const
    {
        const auto *bmin = bbox.minBBoxPtr();
        const auto *bmax = bbox.maxBBoxPtr();

        const double hx = 0.5 * std::abs(bmax[0] - bmin[0]);
        const double hy = 0.5 * std::abs(bmax[1] - bmin[1]);
        const double hz = 0.5 * std::abs(bmax[2] - bmin[2]);

        const double radius = std::sqrt(hx * hx + hy * hy + hz * hz);

        if (radius <= 1e-12)
            return 1.0;

        constexpr double pi = 3.14159265358979323846;

        const double verticalHalfAngle =
            std::clamp(fovyDegrees, 1.0, 179.0) * pi / 360.0;

        const double aspect = std::max(1e-6, getAspectRatio());

        const double horizontalHalfAngle =
            std::atan(std::tan(verticalHalfAngle) * aspect);

        /*
         * The limiting field of view is the smaller half-angle.
         * For a sphere of radius r centered on the view axis:
         *
         *     distance >= r / sin(halfAngle)
         */
        const double limitingHalfAngle =
            std::max(1e-6,
                     std::min(verticalHalfAngle, horizontalHalfAngle));

        return margin * radius / std::sin(limitingHalfAngle);
    }

private:
    int m_viewportWidth = 1;
    int m_viewportHeight = 1;
};

}

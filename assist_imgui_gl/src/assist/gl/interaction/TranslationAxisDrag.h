#pragma once

namespace assist::gl {

// Project a screen-space drag onto the (unit) screen direction of an axis.
// This helper is independent of OpenGL and can be tested without a GUI.
inline double projectedAxisDrag(double deltaX, double deltaY,
                                double axisX, double axisY,
                                double worldUnitsPerPixel)
{
    return (deltaX * axisX + deltaY * axisY) * worldUnitsPerPixel;
}

} // namespace assist::gl

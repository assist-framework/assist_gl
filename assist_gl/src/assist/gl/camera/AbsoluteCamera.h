#pragma once

#include <algorithm>
#include <cmath>

#include <assist/gl/type/BoundingBox.h>
#include <assist/core/type/Vec.h>
#include <assist/core/type/Quat.h>
#include <assist/core/type/RigidTypes.h>
#include <assist/gl/camera/BaseCamera.h>
#include <assist/gl/GLContext.h>

namespace assist::gl {

class AbsoluteCamera : public BaseCamera {
public:

    Params<std::string> d_name;
    Params<double> d_fovy;
    Params<Vec3d> d_origin;
    Params<double> d_distance;
    Params<Quatd> d_orientation;

    AbsoluteCamera()
        : BaseCamera()
        , d_name(_init(std::string("AbsoluteCamera"),
                       "name",
                       "Name of the camera"))
        , d_fovy(_init(40.00,
                       "fovy",
                       "fovy of the camera"))
        , d_origin(_init("position",
                         "Origin around which the camera turns"))
        , d_distance(_init("distance",
                           "Distance from the origin"))
        , d_orientation(_init("orientation",
                              "Orientation of the camera"))
    {}

    ~AbsoluteCamera() override = default;

    const char * getName() const override
    {
        return d_name.getValue().c_str();
    }

    std::string getClassName() const override
    {
        return "AbsoluteCamera";
    }

    std::string getGlClassName() const override
    {
        return "AbsoluteCamera";
    }

    void init(VisualFlags * /*cam*/) override {
        if (d_origin.getNbModification() == 0 || d_orientation.getNbModification() == 0 || d_distance.getNbModification() == 0) {
            resetCamera(); // reset only if not saved
        }
    }

    void renderCamera(unsigned w, unsigned h) override
    {
        window_size_changed(
            static_cast<int>(w),
            static_cast<int>(h));

        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();

        gluPerspective(
            getFovy(),
            static_cast<GLdouble>(w) /
                static_cast<GLdouble>(std::max(1u, h)),
            0.001 * std::max(1.0, GLContext::getGlContext()->getSimulationSize()),
            100.0 * std::max(1.0, GLContext::getGlContext()->getSimulationSize()));

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();

        const Quat &ori = getOrientation();

        Vec3d up =
            ori.rotate(Vec3d(0, 1, 0));

        Vec3d front =
            ori.rotate(Vec3d(0, 0, -1));

        Vec3d camera_lookAt =
            getPosition();

        // When the scene is still producing its first valid bounds, no
        // resetCamera() has run yet. Use a non-degenerate temporary view;
        // do not modify the saved/initial camera parameters.
        const double distance = (d_distance.getNbModification() == 0)
            ? 1.0 : std::max(1e-6, d_distance.getValue());
        Vec3d pos =
            camera_lookAt -
            front * distance;

        gluLookAt(
            pos[0], pos[1], pos[2],
            camera_lookAt[0],
            camera_lookAt[1],
            camera_lookAt[2],
            up[0], up[1], up[2]);

        glMatrixMode(GL_MODELVIEW);
    }

    void fitBoundingBox(const BoundingBox &bbox) override
    {
        const auto *bmin = bbox.minBBoxPtr();
        const auto *bmax = bbox.maxBBoxPtr();

        const Vec3d center(
            0.5 * (bmin[0] + bmax[0]),
            0.5 * (bmin[1] + bmax[1]),
            0.5 * (bmin[2] + bmax[2]));

        /*
         * d_origin is the look-at point of AbsoluteCamera.
         * Keep the current orientation and simply move the orbit center.
         */
        d_origin.setValue(center);

        /*
         * Use the bounding sphere so the complete object remains visible
         * whatever the current orientation is.
         */
        d_distance.setValue(
            computeFitDistance(bbox, getFovy()));
    }

    void mouseLeftPressed(int x, int y) override
    {
        m_clicked_pos = {x, y};

        m_clicked_position = d_origin.getValue();
        m_clicked_orientation = d_orientation.getValue();

        m_camera_mode = 1;
    }

    void mouseRightPressed(int x, int y) override
    {
        m_clicked_pos = {x, y};

        m_clicked_position = d_origin.getValue();
        m_clicked_orientation = d_orientation.getValue();

        m_camera_mode = 2;
    }

    void mouseLeftReleased() override
    {
        m_camera_mode = 0;
    }

    void mouseRightReleased() override
    {
        m_camera_mode = 0;
    }

    void wheelEvent(double delta, bool ctrlPressed) override
    {
        m_camera_mode = 0;

        if (ctrlPressed)
            zoomFovy(delta);
        else
            zoomCamera(-delta);
    }

    void mouseMoveEvent(int x, int y) override
    {
        Vec2i dp = Vec2i{x, y} - m_clicked_pos;

        if (m_camera_mode == 1)
            rotateCamera(dp);
        else if (m_camera_mode == 2)
            translateCamera(dp);
    }

    virtual void rotateCamera(Vec2i dp)
    {
        Quat qx = Quat(
            m_clicked_orientation.inverseRotate(
                Vec3d(0, 1, 0)),
            dp.x() * -0.002);

        Quat qy = Quat(
            Vec3d(1, 0, 0),
            dp.y() * -0.002);

        d_orientation.setValue(
            m_clicked_orientation * qx * qy);
    }

    virtual void translateCamera(Vec2i dp)
    {
        const auto coeff =
            0.001 * d_distance.getValue();

        Vec3d right =
            d_orientation.getValue().rotate(
                Vec3d(1, 0, 0)) * coeff;

        Vec3d up =
            d_orientation.getValue().rotate(
                Vec3d(0, 1, 0)) * coeff;

        Vec3d displacement =
            right * dp.x() - up * dp.y();

        d_origin.setValue(
            m_clicked_position - displacement);
    }

    virtual void zoomCamera(int dy)
    {
        auto &d = d_distance.beginEdit();

        d += 0.1 * dy * d;

        if (d < 1e-6)
            d = 1e-6;

        d_distance.endEdit();
    }

    void resetCamera() override
    {
        const auto &bbox = GLContext::getGlContext()->getBBox();

        const auto *bmin = bbox.minBBoxPtr();
        const auto *bmax = bbox.maxBBoxPtr();

        const bool hasBounds = bmin[0] <= bmax[0] &&
                               bmin[1] <= bmax[1] &&
                               bmin[2] <= bmax[2];
        d_origin.setValue(hasBounds
                ? Vec3d(0.5 * (bmin[0] + bmax[0]),
                        0.5 * (bmin[1] + bmax[1]),
                        0.5 * (bmin[2] + bmax[2]))
                : Vec3d(0.0, 0.0, 0.0));

        d_orientation.setValue(Quat::identity());
        d_distance.setValue(std::max(
            1.0, GLContext::getGlContext()->getSimulationSize()));
    }

    virtual Vec3d getPosition() const
    {
        return d_origin.getValue();
    }

    virtual Quat getOrientation() const
    {
        return d_orientation.getValue();
    }

    virtual double getFovy() const
    {
        return d_fovy.getValue();
    }

    virtual void setFovy(double fovy)
    {
        d_fovy.setValue(
            std::clamp(fovy, 1.0, 100.0));
    }

    void zoomFovy(int dw)
    {
        setFovy(
            d_fovy.getValue() *
            std::pow(1.1, -dw));
    }

private:
    int m_camera_mode = 0;

    Vec3d m_clicked_position;
    Quat m_clicked_orientation;
    Vec2i m_clicked_pos;
};

}

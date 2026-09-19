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

class RelativeCamera : public BaseCamera {
public:

    Params<std::string> d_name;
    Params<double> d_fovy;

    RelativeCamera()
        : BaseCamera()
        , d_name(_init(std::string("RelativeCamera"),
                       "name",
                       "Name of the camera"))
        , d_fovy(_init(40.00,
                       "fovy",
                       "fovy of camera"))
    {
        RelativeCamera::resetCamera();
    }

    ~RelativeCamera() override = default;

    const char * getName() const override
    {
        return d_name.getValue().c_str();
    }

    std::string getGlClassName() const override
    {
        return "RelativeCamera";
    }

    std::string getClassName() const override
    {
        return "RelativeCamera";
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
            0.001 * GLContext::getGlContext()->getSimulationSize(),
            100.0 * GLContext::getGlContext()->getSimulationSize());

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();

        const Quat &ori = getOrientation();
        const Vec3d &pos = getPosition();

        Vec3d Y =
            ori.rotate(Vec3d(0, 1, 0));

        Vec3d Z =
            ori.rotate(Vec3d(0, 0, -1));

        Vec3d camera_lookAt =
            pos + Z;

        gluLookAt(
            pos[0], pos[1], pos[2],
            camera_lookAt[0],
            camera_lookAt[1],
            camera_lookAt[2],
            Y[0], Y[1], Y[2]);

        glMatrixMode(GL_MODELVIEW);
    }

    void fitBoundingBox(const BoundingBox &bbox) override
    {
        const auto *bmin = bbox.minBBoxPtr();
        const auto *bmax = bbox.maxBBoxPtr();

        m_lookAt = Vec3d(
            0.5 * (bmin[0] + bmax[0]),
            0.5 * (bmin[1] + bmax[1]),
            0.5 * (bmin[2] + bmax[2]));

        /*
         * Preserve the current orientation and choose only a new distance.
         */
        m_distance =
            computeFitDistance(bbox, getFovy());

        m_position =
            computeCameraPose(m_lookAt);

        /*
         * Keep drag state coherent if Alt+C is pressed after an interaction.
         */
        m_saved_lookAt = m_lookAt;
        m_clicked_orientation = m_orientation;
        m_camera_mode = 0;
    }

    Vec3d computeLookAt() const
    {
        Vec3d Z =
            m_orientation.rotate(
                Vec3d(0, 0, -1));

        return m_position + Z * m_distance;
    }

    Vec3d computeCameraPose(const Vec3d &lookAt) const
    {
        Vec3d Z =
            m_orientation.rotate(
                Vec3d(0, 0, -1));

        return lookAt - Z * m_distance;
    }

    void mouseLeftPressed(int x, int y) override
    {
        m_x = x;
        m_y = y;

        m_saved_lookAt = computeLookAt();
        m_clicked_orientation = m_orientation;

        m_camera_mode = 1;
    }

    void mouseRightPressed(int x, int y) override
    {
        m_x = x;
        m_y = y;

        m_saved_lookAt = computeLookAt();
        m_clicked_orientation = m_orientation;

        m_camera_mode = 2;
    }

    void mouseLeftReleased() override
    {
        m_camera_mode = 0;
        m_lookAt = computeLookAt();
    }

    void mouseRightReleased() override
    {
        m_camera_mode = 0;
        m_lookAt = computeLookAt();
    }

    void wheelEvent(double delta, bool ctrlPressed) override
    {
        m_camera_mode = 0;

        if (!ctrlPressed)
            zoomCamera(delta * 50);
        else
            zoomFovy(delta);
    }

    void mouseMoveEvent(int x, int y) override
    {
        const int dx = x - m_x;
        const int dy = y - m_y;

        if (m_camera_mode == 1)
            rotateCamera(dx, dy);
        else if (m_camera_mode == 2)
            translateCamera(dx, dy);
        else if (m_camera_mode == 3)
            zoomCamera(dy);
    }

    void rotateCamera(int dx, int dy)
    {
        Quat qx =
            Quat(Vec3d(0, 1, 0),
                 dx * -0.005);

        Quat qy =
            Quat(Vec3d(1, 0, 0),
                 dy * -0.005);

        m_orientation =
            m_clicked_orientation * qx * qy;

        /*
         * Rotate around the saved look-at point.
         */
        m_lookAt = m_saved_lookAt;
        m_position = computeCameraPose(m_lookAt);
    }

    void translateCamera(int dx, int dy)
    {
        const double simulation_size =
            GLContext::getGlContext()->getSimulationSize();

        Vec3d X =
            m_orientation.rotate(
                Vec3d(1, 0, 0)) *
            0.001 * simulation_size;

        Vec3d Y =
            m_orientation.rotate(
                Vec3d(0, 1, 0)) *
            0.001 * simulation_size;

        m_lookAt =
            m_saved_lookAt -
            X * dx +
            Y * dy;

        m_position =
            computeCameraPose(m_lookAt);
    }

    void zoomCamera(int dy)
    {
        m_distance =
            m_distance *
            std::pow(0.99, dy * 0.1);

        m_distance =
            std::max(1e-6, m_distance);

        m_position =
            computeCameraPose(m_lookAt);
    }

    void resetCamera() override
    {
        const auto &bbox =
            GLContext::getGlContext()->getBBox();

        const auto *bmin = bbox.minBBoxPtr();
        const auto *bmax = bbox.maxBBoxPtr();

        m_lookAt = Vec3d(
            0.5 * (bmin[0] + bmax[0]),
            0.5 * (bmin[1] + bmax[1]),
            0.5 * (bmin[2] + bmax[2]));

        m_orientation = Quat::identity();

        m_distance =
            GLContext::getGlContext()->getSimulationSize() *
            0.5;

        /*
         * With identity orientation, front is (0,0,-1), so this places the
         * camera in front of m_lookAt at exactly m_distance.
         */
        m_position =
            computeCameraPose(m_lookAt);

        m_saved_lookAt = m_lookAt;
        m_clicked_orientation = m_orientation;
        m_camera_mode = 0;
    }

    virtual Vec3d getPosition() const
    {
        return m_position;
    }

    virtual Quat getOrientation() const
    {
        return m_orientation;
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

    Vec3d m_saved_lookAt;
    Vec3d m_lookAt;

    Quat m_clicked_orientation;

    double m_distance = 1.0;

    Quat m_orientation;
    Vec3d m_position;

    int m_x = 0;
    int m_y = 0;
};

}

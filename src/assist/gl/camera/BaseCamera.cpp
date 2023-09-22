#include <assist/gl/camera/BaseCamera.h>
#include <assist/gl/GLContext.h>

namespace assist::gl {

void BaseCamera::drawScene(const Vec2i & viewPort, double simu_size) {
    const Quat & ori = getOrientation();
    const Vector3 & pos = getPosition();

    Vector3 Y = ori.rotate(Vector3(0, 1, 0));
    Vector3 Z = ori.rotate(Vector3(0, 0, -1));

    Vector3 camera_lookAt = pos + Z;

    glViewport(0, 0, viewPort[0],viewPort[1]);
    glMatrixMode(GL_PROJECTION);  // Select The Projection Matrix
    glLoadIdentity();                // Reset The Projection Matrix
    gluPerspective(getFovy(),
                   (GLdouble) viewPort[0] / (GLdouble) viewPort[1],
                   0.001 * simu_size,
                   100.0 * simu_size);

    glMatrixMode(GL_MODELVIEW);  // Select The Model View Matrix
    glLoadIdentity();               // Reset The Model View Matrix
    gluLookAt(pos[0], pos[1], pos[2],
              camera_lookAt[0], camera_lookAt[1], camera_lookAt[2],
              Y[0], Y[1], Y[2]);

//        GLint viewport[4];
//        glGetIntegerv(GL_VIEWPORT, viewport);
//        unsigned width = viewPort[0];
//        unsigned height = viewPort[1];



    glGetDoublev(GL_MODELVIEW_MATRIX,m_viewmatrix);
    glGetDoublev(GL_PROJECTION_MATRIX,m_projmatrix);
    glGetIntegerv(GL_VIEWPORT,m_viewport);

//    glMatrixMode(GL_MODELVIEW);  // Select The Model View Matrix
}

}

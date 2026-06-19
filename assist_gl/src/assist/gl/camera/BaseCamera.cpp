#include <assist/gl/camera/BaseCamera.h>
#include <assist/gl/GLContext.h>

namespace assist::gl {

BaseCamera::BaseCamera()
: BaseVisualModel()
, m_need_init(true)
//, m_internal_data(this)
{
    GLContext::getGlContext()->m_avail_camera.insert(this);
}

BaseCamera::~BaseCamera() {
    GLContext::getGlContext()->m_avail_camera.erase(this);
}

//void BaseCamera::drawScene(const Vec2i & viewPort, const BoundingBox &simu_boox) {
//    update_gl_matrices(viewPort,simu_boox);

//    glMatrixMode(GL_PROJECTION);  // Select The Projection Matrix
//    glLoadIdentity();                // Reset The Projection Matrix
//    glMultMatrixd(m_projmatrix);

//    glMatrixMode(GL_MODELVIEW);  // Select The Model View Matrix
//    glLoadIdentity();               // Reset The Model View Matrix
//    glMultMatrixd(m_viewmatrix);

//}

}

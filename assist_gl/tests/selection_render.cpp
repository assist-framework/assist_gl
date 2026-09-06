// Standalone regression test; requires EGL with a desktop OpenGL compatibility context.
#include <EGL/egl.h>
#include <assist/gl/visual/VisualModel.h>
#include <assist/gl/visual/SelectionOutline.h>
#include <cassert>
#include <iostream>

class Triangle : public assist::gl::VisualModel<assist::core::BaseNode> {
public:
    Triangle() : VisualModel(nullptr) {}
    using BaseVisualModel::do_draw;
    void draw(assist::gl::VisualFlags *) override {
        glBegin(GL_TRIANGLES);
        glVertex3f(-0.7f,-0.7f,0); glVertex3f(0.7f,-0.7f,0); glVertex3f(0,0.7f,0);
        glEnd();
    }
};
int main() {
    std::vector<unsigned char> mask(25,0); mask[12]=1;
    auto outline=assist::gl::selectionOutline(mask,5,5,1);
    int pixels=0; for(auto r:outline) pixels+=r.width;
    assert(pixels==8);
    assert(assist::gl::selectionOutline({},0,0).empty());
    EGLDisplay display=eglGetDisplay(EGL_DEFAULT_DISPLAY);
    EGLint major,minor; assert(eglInitialize(display,&major,&minor));
    assert(eglBindAPI(EGL_OPENGL_API));
    EGLint attributes[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_BIT,
        EGL_DEPTH_SIZE,24,EGL_STENCIL_SIZE,8,EGL_NONE};
    EGLConfig config; EGLint count;
    assert(eglChooseConfig(display,attributes,&config,1,&count) && count);
    EGLint surfaceAttributes[]={EGL_WIDTH,32,EGL_HEIGHT,32,EGL_NONE};
    auto surface=eglCreatePbufferSurface(display,config,surfaceAttributes);
    auto context=eglCreateContext(display,config,EGL_NO_CONTEXT,nullptr);
    assert(eglMakeCurrent(display,surface,surface,context));
    glViewport(0,0,32,32); glEnable(GL_DEPTH_TEST);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);
    Triangle triangle;
    assist::gl::VisualFlags flags; flags.selectionOutline=true;
    triangle.setSelected(true); triangle.do_draw(&flags);
    unsigned char stencil=0; glReadPixels(16,16,1,1,GL_STENCIL_INDEX,GL_UNSIGNED_BYTE,&stencil);
    assert(stencil==1);
    Triangle occluder;
    glPushMatrix(); glTranslatef(0,0,-0.2f); occluder.do_draw(&flags); glPopMatrix();
    glReadPixels(16,16,1,1,GL_STENCIL_INDEX,GL_UNSIGNED_BYTE,&stencil);
    assert(stencil==0); // Visible unselected geometry removes the selected mask behind it.
    triangle.setSelected(false);
    glClear(GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);
    triangle.do_draw(&flags,true);
    glReadPixels(16,16,1,1,GL_STENCIL_INDEX,GL_UNSIGNED_BYTE,&stencil); assert(stencil==1);
    glClear(GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);
    triangle.d_show.setValue(false); triangle.do_draw(&flags,true);
    glReadPixels(16,16,1,1,GL_STENCIL_INDEX,GL_UNSIGNED_BYTE,&stencil); assert(stencil==0);
    triangle.d_show.setValue(true); flags.selectionOutline=false;
    GLuint hits[32]; glSelectBuffer(32,hits); glRenderMode(GL_SELECT); glInitNames(); glPushName(0);
    std::vector<assist::gl::BaseVisualModel*> models; flags.pickModels=&models;
    triangle.do_draw(&flags);
    auto hitCount=glRenderMode(GL_RENDER);
    assert(hitCount==1 && hits[3]==1 && models[0]==&triangle);
    assert(glGetError()==GL_NO_ERROR);
    eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);
    eglDestroyContext(display,context); eglDestroySurface(display,surface); eglTerminate(display);
    std::cout << "Outline mask, inherited selection, hidden model and primitive picking passed\n";
}

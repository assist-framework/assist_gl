// Standalone EGL regression: EGL_PLATFORM=surfaceless ./camera_light
#include <EGL/egl.h>
#include <assist/gl/visual/VisualFlags.h>
#include <cassert>
#include <iostream>

int main() {
    using namespace assist::gl;
    LightFlags flags;
    assert(flags.d_camera_light.getValue());
    assert(flags.d_scene_lights.getValue().activeCount()==0);
    BoundingBox box; box.include(-2,0,0); box.include(2,0,0); // Flat bounds are valid for placement.
    auto position=LightFlags::SceneLights::scenePosition(box);
    assert(position[0]==0 && position[1]==4 && position[3]==1);
    auto fallback=LightFlags::SceneLights::scenePosition(BoundingBox());
    assert(fallback[1]==2 && fallback[3]==1);
    EGLDisplay display=eglGetDisplay(EGL_DEFAULT_DISPLAY);
    EGLint major,minor; assert(eglInitialize(display,&major,&minor));
    assert(eglBindAPI(EGL_OPENGL_API));
    EGLint attrs[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_BIT,EGL_NONE};
    EGLConfig config; EGLint count; assert(eglChooseConfig(display,attrs,&config,1,&count) && count);
    EGLint size[]={EGL_WIDTH,16,EGL_HEIGHT,16,EGL_NONE};
    auto surface=eglCreatePbufferSurface(display,config,size);
    auto context=eglCreateContext(display,config,EGL_NO_CONTEXT,nullptr);
    assert(eglMakeCurrent(display,surface,surface,context));
    auto & lights=flags.d_scene_lights.beginEdit(); lights.add_light(box); flags.d_scene_lights.endEdit();
    for (int angle : {0,45,180}) {
        glMatrixMode(GL_MODELVIEW); glLoadIdentity(); glTranslatef(3,-2,-8); glRotatef(angle,0,1,0);
        GLfloat before[16],after[16],world[4],head[4]; glGetFloatv(GL_MODELVIEW_MATRIX,before);
        glMatrixMode(GL_PROJECTION); // preDraw must preserve the caller's matrix mode as well.
        flags.preDraw();
        GLint mode; glGetIntegerv(GL_MATRIX_MODE,&mode); assert(mode==GL_PROJECTION);
        glGetFloatv(GL_MODELVIEW_MATRIX,after);
        for(int i=0;i<16;++i) assert(before[i]==after[i]);
        glGetLightfv(GL_LIGHT0,GL_POSITION,world); glGetLightfv(GL_LIGHT1,GL_POSITION,head);
        for(int row=0;row<4;++row) {
            float expected=0; for(int col=0;col<4;++col) expected+=before[col*4+row]*position[col];
            assert(std::abs(world[row]-expected)<1e-5f);
        }
        assert(head[0]==0 && head[1]==0 && head[2]==1 && head[3]==0);
        assert(glIsEnabled(GL_LIGHT0) && glIsEnabled(GL_LIGHT1));
    }
    flags.d_camera_light.setValue(false); flags.preDraw();
    assert(glIsEnabled(GL_LIGHT0) && !glIsEnabled(GL_LIGHT1));
    assert(glGetError()==GL_NO_ERROR);
    eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);
    eglDestroyContext(display,context); eglDestroySurface(display,surface); eglTerminate(display);
    std::cout << "Camera light, world-space light, matrix preservation, toggle and scene defaults passed\n";
}

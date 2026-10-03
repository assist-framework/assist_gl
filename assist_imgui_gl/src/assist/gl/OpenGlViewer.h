#pragma once

#include <GL/glew.h>
#include <GL/gl.h>
#include <GL/glu.h>

#include <assist/visual/imgui.h>
#include <assist/visual/custom_gui/BaseCustomGUI.h>
#include <assist/gl/GLContext.h>
#include <assist/gl/GLMenu.h>
#include <assist/gl/GLRenderingFrame.h>

//#define RENDER_BUFFER

namespace assist::gl {

class OpenGlViewer : public visual::BaseCustomGUI {
public:
    OpenGlViewer()
    : m_menu(this) {
        m_local_interaction = NULL;
        m_local_camera = CameraFactory::create("AbsoluteCamera");
        m_opengl.setCamera(m_local_camera.get());
    }

//    void setBackground(const Vec3f & back) {
//        m_background = back;
//    }

    void draw(visual::MainWindow * /*mw*/) override {
        auto view_size = m_menu.do_split_menu_draw();

        m_viewportTopLeft = ImGui::GetCursorScreenPos();

        ImGui::BeginChild("OpenGL", ImVec2(view_size.x, 0), false);

        if (getInteraction())
            getInteraction()->draw();

        auto screenSize = view_size * m_opengl.get_rendering_factor();
        m_opengl.preDraw(screenSize.x,screenSize.y);
        m_menu.pre_draw_gl();
        m_opengl.doDraw();
        m_menu.post_draw_gl();
        m_opengl.postDraw();

        ImGui::EndChild();

        // Reserve the entire Alt+left gesture for picking, including its release.
        if (ImGui::GetIO().KeyAlt && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
            m_selectionGesture = true;
        if (!m_selectionGesture) handleMouseEvents(ImGui::GetMousePos()-m_viewportTopLeft);
        if (ImGui::IsMouseReleased(ImGuiMouseButton_Left)) m_selectionGesture = false;
    }

    void handleMouseEvents(const ImVec2 & mouse_pos) {
//        auto mouse_pos = ImGui::GetMousePos();

//        if (mouse_pos.x<getViewPortTopLeft().x) return;
//        if (mouse_pos.y<getViewPortTopLeft().y) return;

        //Capture mouse event for GL camera settings
        // ImGui::SetItemUsingMouseWheel();
        ImGui::SetItemKeyOwner(ImGuiKey_MouseWheelY);

        if(ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
            m_opengl.mouseLeftPressed(mouse_pos.x,mouse_pos.y);
        } else if(ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
            m_opengl.mouseRightPressed(mouse_pos.x,mouse_pos.y);
        } else if(ImGui::IsMouseClicked(ImGuiMouseButton_Middle)) {
            m_opengl.mouseMiddlePressed(mouse_pos.x,mouse_pos.y);
        } else if (ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
            m_opengl.mouseMoveEvent(mouse_pos.x,mouse_pos.y);
        } else if (ImGui::IsMouseDragging(ImGuiMouseButton_Right)) {
            m_opengl.mouseMoveEvent(mouse_pos.x,mouse_pos.y);
        } else if (ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
            m_opengl.mouseLeftReleased();
        } else if (ImGui::IsMouseReleased(ImGuiMouseButton_Right)) {
            m_opengl.mouseRightReleased();
        } else if (ImGui::IsMouseReleased(ImGuiMouseButton_Middle)) {
            m_opengl.mouseMiddleReleased();
        } else {
            m_opengl.mouseMoveEvent(mouse_pos.x,mouse_pos.y);
        }

        float MW = ImGui::GetIO().MouseWheel;
        if(MW != 0.0) m_opengl.wheelEvent(ImGui::GetIO().MouseWheel);
    }

    const ImVec2 & getViewPortTopLeft() { return m_viewportTopLeft; }

    BaseCamera * getCamera() { return m_opengl.getCamera(); }

    BaseInteraction * getInteraction() { return m_opengl.getInteraction();}

    void clearCamera() {
        m_local_camera = NULL;
        m_opengl.setCamera(NULL);
    }

    void setDynamicCamera(std::shared_ptr<BaseCamera> lc) {
        m_local_camera = lc;
        m_opengl.setCamera(lc.get());
    }

    void setModelCamera(BaseCamera * lc) {
        m_local_camera = NULL;
        m_opengl.setCamera(lc);
    }

    void clearInteraction() {
        m_local_interaction = NULL;
        m_opengl.setInteraction(NULL);
    }

    void setDynamicInteraction(std::shared_ptr<BaseInteraction> li) {
        m_local_interaction = li;
        m_opengl.setInteraction(li.get());
    }

    void setModelInteraction(BaseInteraction * li) {
        m_local_interaction = NULL;
        m_opengl.setInteraction(li);
    }

    bool isDynamicCamera() { return m_local_camera != NULL; }

    bool isDynamicInteraction() { return m_local_interaction != NULL; }

    GLRenderingFrame * getFrame() { return &m_opengl; }

    GLMenu * getMenu() { return &m_menu; }

private:
    bool m_selectionGesture = false;
    ImVec2 m_viewportTopLeft;
    GLRenderingFrame m_opengl;
    GLMenu m_menu;

    std::shared_ptr<BaseCamera> m_local_camera; //in cast the camera was created by the factory --> keep the pointer
    std::shared_ptr<BaseInteraction> m_local_interaction; //in cast the camera was created by the factory

};

}


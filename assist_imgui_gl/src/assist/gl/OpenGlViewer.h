#pragma once

#include <GL/glew.h>
#include <GL/gl.h>
#include <GL/glu.h>

#include <assist/visual/imgui.h>
#include <assist/visual/custom_gui/BaseCustomGUI.h>
#include <assist/gl/GLContext.h>
#include <assist/gl/GLMenu.h>
#include <assist/gl/GLRenderingFrame.h>
#include <assist/gl/interaction/TranslateGizmo.h>
#include <assist/gl/interaction/TransformInteraction.h>
#include <algorithm>
#include <vector>

//#define RENDER_BUFFER

namespace assist::gl {

class OpenGlViewer : public visual::BaseCustomGUI {
public:
    OpenGlViewer()
    : m_menu(this) {
        // The default interaction exists, but has NO active gizmo until
        // Ctrl+T/R/S (or a mode button) explicitly enables a transform.
        // A user-selected SofaSpring replaces it normally.
        m_local_interaction = std::make_shared<MoveObjectInteraction>();
        m_opengl.setInteraction(m_local_interaction.get());
        m_absoluteCamera = CameraFactory::create("AbsoluteCamera");
        m_local_camera = m_absoluteCamera;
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

        // Ctrl+P cycles through the available scene cameras, then the saved
        // absolute/orbit camera. Scope the shortcut to the active OpenGL view.
        {
            const auto& io = ImGui::GetIO();
            const auto origin = m_opengl.imageRectOrigin();
            const auto size = m_opengl.imageRectSize();
            const bool overImage = ImGui::IsWindowHovered() &&
                ImGui::IsMouseHoveringRect(origin,
                    ImVec2(origin.x + size.x, origin.y + size.y));
            const bool focused = ImGui::IsWindowFocused(
                ImGuiFocusedFlags_RootAndChildWindows);
            if ((overImage || focused) && io.KeyCtrl && !io.KeyShift &&
                !io.KeyAlt && !io.KeySuper && !io.WantTextInput &&
                !ImGui::IsAnyItemActive() && ImGui::IsKeyPressed(ImGuiKey_P)) {
                selectNextAvailableCamera();
            }
        }

        // Move Object is the initial (inactive) Interaction. Ctrl+T/R/S
        // activates a mode only for this viewer. Choosing SofaSpring/another
        // interaction suspends the gizmo and leaves its own controls intact.
        auto* move = dynamic_cast<MoveObjectInteraction*>(getInteraction());
        if (move && !m_translateGizmo.dragging()) {
            const auto& io = ImGui::GetIO();
            const auto origin = m_opengl.imageRectOrigin();
            const auto size = m_opengl.imageRectSize();
            const bool overImage = ImGui::IsWindowHovered() &&
                ImGui::IsMouseHoveringRect(
                    origin, ImVec2(origin.x + size.x, origin.y + size.y));
            const bool viewportFocused = ImGui::IsWindowFocused(
                ImGuiFocusedFlags_RootAndChildWindows);
            // Only handle the explicitly modified shortcuts; never steal
            // T/R/S from scene editing or controls from SofaSpring.
            if ((overImage || viewportFocused) && io.KeyCtrl &&
                !io.WantTextInput && !ImGui::IsAnyItemActive() &&
                !io.KeyAlt && !io.KeyShift && !io.KeySuper) {
                if (ImGui::IsKeyPressed(ImGuiKey_T))
                    move->setMode(VisualTool::Mode::Translate);
                else if (ImGui::IsKeyPressed(ImGuiKey_R))
                    move->setMode(VisualTool::Mode::Rotate);
                else if (ImGui::IsKeyPressed(ImGuiKey_S))
                    move->setMode(VisualTool::Mode::Scale);
                else if (ImGui::IsKeyPressed(ImGuiKey_Z))
                    m_translateGizmo.undoLastTranslation();
            }
        }
        m_translateGizmo.setMode(move ? move->mode() : TranslateGizmo::Mode::None);

        // Draw and interact with the selected object's handles. The mouse is
        // captured for the whole gesture, even after leaving the viewport.
        const bool toolCapturedMouse = m_translateGizmo.drawAndHandle(m_opengl);

        ImGui::EndChild();

        // Reserve the entire Alt+left gesture for picking, including its release.
        if (ImGui::GetIO().KeyAlt && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
            m_selectionGesture = true;
        if (!m_selectionGesture && !toolCapturedMouse)
            handleMouseEvents(ImGui::GetMousePos()-m_viewportTopLeft);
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
        if (lc && lc->getClassName() == "AbsoluteCamera")
            m_absoluteCamera = lc; // Retain its position/orbit across toggles.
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

    TranslateGizmo* getTranslateGizmo() { return &m_translateGizmo; }

    GLMenu * getMenu() { return &m_menu; }

private:
    void selectNextAvailableCamera() {
        // Existing scene cameras in the same order exposed by the Camera menu.
        // The saved absolute camera is also available even though it is owned
        // by the viewer rather than registered with the scene.
        std::vector<BaseCamera*> available;
        if (auto* context = GLContext::getGlContext()) {
            for (auto* camera : context->getAvailCamera()) {
                if (camera &&
                    std::find(available.begin(), available.end(), camera) == available.end())
                    available.push_back(camera);
            }
        }
        if (m_absoluteCamera &&
            std::find(available.begin(), available.end(), m_absoluteCamera.get()) == available.end())
            available.push_back(m_absoluteCamera.get());

        if (available.empty()) return;

        const auto current = std::find(available.begin(), available.end(), getCamera());
        const auto next = current == available.end() ? available.begin()
                          : (current + 1 == available.end() ? available.begin() : current + 1);
        if (*next == m_absoluteCamera.get())
            setDynamicCamera(m_absoluteCamera);
        else
            setModelCamera(*next);
    }

    bool m_selectionGesture = false;
    ImVec2 m_viewportTopLeft;
    GLRenderingFrame m_opengl;
    GLMenu m_menu;
    TranslateGizmo m_translateGizmo;

    std::shared_ptr<BaseCamera> m_absoluteCamera; // Preserves orbit when switching views
    std::shared_ptr<BaseCamera> m_local_camera; // factory-created camera owner
    std::shared_ptr<BaseInteraction> m_local_interaction; //in cast the camera was created by the factory

};

}


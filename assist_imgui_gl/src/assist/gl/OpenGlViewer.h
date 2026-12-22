#pragma once

#include <assist/gl/OpenGL.h>

#include <assist/visual/imgui.h>
#include <assist/visual/custom_gui/BaseCustomGUI.h>
#include <assist/gl/GLContext.h>
#include <assist/gl/GLMenu.h>
#include <assist/gl/GLRenderingFrame.h>
#include <assist/gl/interaction/TranslateGizmo.h>
#include <assist/gl/interaction/TransformInteraction.h>
#include <algorithm>
#include <functional>
#include <vector>

//#define RENDER_BUFFER

namespace assist::gl {

class OpenGlViewer : public visual::BaseCustomGUI {
public:
    OpenGlViewer()
    : m_menu(this) {
        // Move Object is ready from the first selection; Ctrl+T/R/S and the
        // mode buttons can then switch away from the default translation.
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

    // Specialized viewers may replace the general-purpose Open/Rendering menu
    // while retaining the same camera, picking and OpenGL rendering path.
    virtual ImVec2 drawViewerControls() { return m_menu.do_split_menu_draw(); }

    // Optional scene-specific overlay. Return true while its gesture owns the
    // mouse so the camera and regular object gizmo do not move underneath it.
    void setViewportOverlay(std::function<bool(GLRenderingFrame&)> overlay) {
        m_viewportOverlay = std::move(overlay);
    }

    void draw(visual::MainWindow * /*mw*/) override {
        auto view_size = drawViewerControls();

        m_viewportTopLeft = ImGui::GetCursorScreenPos();

        ImGui::BeginChild("OpenGL", ImVec2(view_size.x, 0), false);

        m_retained_interactions.erase(
            std::remove_if(m_retained_interactions.begin(),
                           m_retained_interactions.end(),
                [](const std::shared_ptr<BaseInteraction>& interaction) {
                    return !interaction || !interaction->hasPersistentState();
                }),
            m_retained_interactions.end());

        // Persistent tool markers remain visible in the OpenGL view after
        // another mouse tool is selected. The Tools panel still only exposes
        // the retained items of the currently selected tool.
        for (const auto& interaction : m_retained_interactions) {
            interaction->setPersistentVisualsVisible(true);
            interaction->draw();
        }

        if (getInteraction()) {
            getInteraction()->setPersistentVisualsVisible(true);
            getInteraction()->draw();
        }

        auto screenSize = view_size * m_opengl.get_rendering_factor();
        m_opengl.preDraw(screenSize.x,screenSize.y);
        m_menu.pre_draw_gl();
        m_opengl.doDraw();
        m_menu.post_draw_gl();
        m_opengl.postDraw();
        const bool overlayCapturedMouse = m_viewportOverlay && m_viewportOverlay(m_opengl);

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

        // A newly selected object starts in translation mode. Afterwards
        // Ctrl+T/R/S changes the mode only for this viewer. Choosing
        // SofaSpring/another interaction suspends the gizmo and leaves its
        // own controls intact.
        auto* move = dynamic_cast<MoveObjectInteraction*>(getInteraction());
        auto* selected = GLContext::getGlContext()->selectedModel();
        if (selected != m_lastTransformSelection) {
            m_lastTransformSelection = selected;
            if (selected && move && !m_translateGizmo.dragging())
                move->setMode(VisualTool::Mode::Translate);
        }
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
        const bool toolCapturedMouse = !overlayCapturedMouse &&
            m_translateGizmo.drawAndHandle(m_opengl);

        ImGui::EndChild();

        // Reserve the entire modified left gesture for picking, including its
        // release. Ctrl is convenient with Move Object; Alt remains supported.
        if (m_opengl.isHovered() &&
            (ImGui::GetIO().KeyAlt || ImGui::GetIO().KeyCtrl) &&
            ImGui::IsMouseClicked(ImGuiMouseButton_Left))
            m_selectionGesture = true;
        if (!m_selectionGesture && !toolCapturedMouse && !overlayCapturedMouse)
            handleMouseEvents(ImGui::GetMousePos()-m_viewportTopLeft);
        if (ImGui::IsMouseReleased(ImGuiMouseButton_Left)) m_selectionGesture = false;
    }

    void handleMouseEvents(const ImVec2 & mouse_pos) {
        // ImGui windows can cover the GL image. A gesture belongs to the
        // viewport only when its press started there; floating controls must
        // never move the camera or an interaction behind them.
        const bool overViewport = m_opengl.isHovered();
        if (overViewport && (ImGui::IsMouseClicked(ImGuiMouseButton_Left) ||
            ImGui::IsMouseClicked(ImGuiMouseButton_Right) ||
            ImGui::IsMouseClicked(ImGuiMouseButton_Middle)))
            m_viewportGesture = true;
        if (!overViewport && !m_viewportGesture) return;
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
        if(overViewport && MW != 0.0) m_opengl.wheelEvent(MW);
        if (!ImGui::IsMouseDown(ImGuiMouseButton_Left) &&
            !ImGui::IsMouseDown(ImGuiMouseButton_Right) &&
            !ImGui::IsMouseDown(ImGuiMouseButton_Middle))
            m_viewportGesture = false;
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
        retainCurrentInteraction();
        m_local_interaction = NULL;
        m_opengl.setInteraction(NULL);
    }

    void setDynamicInteraction(std::shared_ptr<BaseInteraction> li) {
        if (li && m_local_interaction &&
            li->getClassName() == m_local_interaction->getClassName())
            return;

        // Selecting a persistent tool again reactivates the existing instance
        // and its list instead of creating a second, disconnected list.
        if (li) {
            auto retained = std::find_if(
                m_retained_interactions.begin(), m_retained_interactions.end(),
                [&li](const std::shared_ptr<BaseInteraction>& interaction) {
                    return interaction &&
                           interaction->getClassName() == li->getClassName();
                });
            if (retained != m_retained_interactions.end()) {
                li = *retained;
                m_retained_interactions.erase(retained);
            }
        }
        retainCurrentInteraction(li.get());
        m_local_interaction = li;
        m_opengl.setInteraction(li.get());
    }

    void setModelInteraction(BaseInteraction * li) {
        if (li == getInteraction()) return;
        // Factory-created persistent tools are also registered in GLContext.
        // If the combo returns one of them as a raw pointer, promote its
        // retained shared_ptr back to the selected dynamic interaction.
        auto retained = std::find_if(
            m_retained_interactions.begin(), m_retained_interactions.end(),
            [li](const std::shared_ptr<BaseInteraction>& interaction) {
                return interaction.get() == li;
            });
        if (retained != m_retained_interactions.end()) {
            auto owned = *retained;
            m_retained_interactions.erase(retained);
            setDynamicInteraction(std::move(owned));
            return;
        }
        retainCurrentInteraction(li);
        m_local_interaction = NULL;
        m_opengl.setInteraction(li);
    }

    bool isDynamicCamera() { return m_local_camera != NULL; }

    bool isDynamicInteraction() { return m_local_interaction != NULL; }

    std::vector<BaseInteraction*> getPersistentInteractions() const {
        std::vector<BaseInteraction*> result;
        if (m_local_interaction && m_local_interaction->hasPersistentState())
            result.push_back(m_local_interaction.get());
        for (const auto& interaction : m_retained_interactions)
            if (interaction && interaction->hasPersistentState())
                result.push_back(interaction.get());
        return result;
    }

    GLRenderingFrame * getFrame() { return &m_opengl; }

    TranslateGizmo* getTranslateGizmo() { return &m_translateGizmo; }

    GLMenu * getMenu() { return &m_menu; }

private:
    void retainCurrentInteraction(BaseInteraction* replacement = nullptr) {
        if (!m_local_interaction || m_local_interaction.get() == replacement ||
            !m_local_interaction->hasPersistentState())
            return;
        if (std::none_of(m_retained_interactions.begin(),
                         m_retained_interactions.end(),
                [this](const std::shared_ptr<BaseInteraction>& interaction) {
                    return interaction == m_local_interaction;
                }))
            m_retained_interactions.push_back(m_local_interaction);
    }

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
    bool m_viewportGesture = false;
    ImVec2 m_viewportTopLeft;
    GLRenderingFrame m_opengl;
    GLMenu m_menu;
    std::function<bool(GLRenderingFrame&)> m_viewportOverlay;
    TranslateGizmo m_translateGizmo;
    BaseVisualModel* m_lastTransformSelection = nullptr; // comparison only

    std::shared_ptr<BaseCamera> m_absoluteCamera; // Preserves orbit when switching views
    std::shared_ptr<BaseCamera> m_local_camera; // factory-created camera owner
    std::shared_ptr<BaseInteraction> m_local_interaction; //in cast the camera was created by the factory
    std::vector<std::shared_ptr<BaseInteraction>> m_retained_interactions;

};

}

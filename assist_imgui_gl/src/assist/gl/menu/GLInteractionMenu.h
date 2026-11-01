#pragma once

#include <assist/core/helper/BackTrace.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/visual/Utils.h>
#include <assist/gl/visual/VisualModel.h>
#include <assist/gl/camera/AbsoluteCamera.h>
#include <assist/gl/GLRenderingFrame.h>
#include <assist/gl/OpenGlViewer.h>
#include <assist/gl/interaction/TransformInteraction.h>
#include <cstring>
#include <algorithm>

namespace assist::gl {

class GLInteractionMenu : public BaseMenuGL {
private:
    std::vector<std::string> m_screenSizes; //must be defined before becose it's used in list option creation

public:
    GLInteractionMenu()
    : m_selected_id_camera(0)
    , m_selected_id_interaction(0)
    {}

    void init() override {}

    const char * name() const override { return "Interaction"; }

    void selectCamera() {
        ImGui::PushItemWidth(-1.0f); // fit the Camera section

        std::vector<std::string> camera_name;// = CameraFactory::getCameraKeys();
        std::vector<BaseCamera*> camera_ptr;

        camera_name.push_back("NO CAMERA");

        for (auto it=CameraFactory::getCameraKeys().cbegin();it!=CameraFactory::getCameraKeys().cend();it++) {
            camera_name.push_back(std::string("Create ") + (*it));
        }

        auto camera = getGLViewer()->getCamera();

        unsigned id=CameraFactory::getCameraKeys().size()+1;
        for (auto it = GLContext::getGlContext()->getAvailCamera().cbegin();it!=GLContext::getGlContext()->getAvailCamera().cend(); it++) {
            camera_name.push_back((*it)->getName());
            camera_ptr.push_back((*it));
            if (camera == (*it)) m_selected_id_camera = id;
            id++;
        }

        // Keep factory-owned cameras in the selector as well: the default
        // AbsoluteCamera is not part of the scene's available-camera list.
        if (camera && getGLViewer()->isDynamicCamera()) {
            camera_name.push_back(camera->getName());
            camera_ptr.push_back(camera);
            m_selected_id_camera = id++;
        } else if (!camera) {
            m_selected_id_camera = 0;
        }
        if (m_selected_id_camera>=camera_name.size()) m_selected_id_camera = 0;
        bool hasSelected_camera = visual::comboSelection(camera_name,m_selected_id_camera,std::string("Avalaible Camera"));
        if(hasSelected_camera) {
            if (m_selected_id_camera==0) {
                getGLViewer()->clearCamera();
//                m_local_camera = NULL;
//                m_camera = NULL;
            } else if (m_selected_id_camera<=CameraFactory::getCameraKeys().size()) {
                auto local_camera = CameraFactory::createCamera(m_selected_id_camera-1);
                getGLViewer()->setDynamicCamera(local_camera);
//                m_local_camera = CameraFactory::createCamera(m_selected_id_camera-1);
//                m_camera = m_local_camera.get();
            } else {
                auto camera = camera_ptr[m_selected_id_camera-CameraFactory::getCameraKeys().size()-1];
                // Do not demote a dynamic camera to a raw scene pointer,
                // otherwise it loses its owning shared_ptr.
                if (!(camera == getGLViewer()->getCamera() &&
                      getGLViewer()->isDynamicCamera()))
                    getGLViewer()->setModelCamera(camera);
//                m_local_camera = NULL;
//                m_camera = camera_ptr[m_selected_id_camera-CameraFactory::getCameraKeys().size()-1];
            }
        }
        ImGui::PopItemWidth();
    }

    void selectInteraction() {
        ImGui::PushItemWidth(-1.0f); // full sidebar width for long interaction names

        std::vector<std::string> interaction_name;// = CameraFactory::getCameraKeys();
        std::vector<BaseInteraction*> interaction_ptr;

        interaction_name.push_back("NO INTERACTION");

        for (auto it=InteractionFactory::getRegisteredKeys().cbegin();it!=InteractionFactory::getRegisteredKeys().cend();it++) {
            std::string label = *it;
            constexpr const char* suffix = "Interaction";
            if (label.size() > std::strlen(suffix) &&
                label.compare(label.size() - std::strlen(suffix),
                              std::strlen(suffix), suffix) == 0)
                label.erase(label.size() - std::strlen(suffix));
            if (label == "MoveObject") label = "Move Object";
            interaction_name.push_back(std::string("Create ") + label);
        }

        auto interaction = getGLViewer()->getInteraction();

        unsigned id=InteractionFactory::getRegisteredKeys().size()+1;
        for (auto it = GLContext::getGlContext()->getAvailInteraction().cbegin();it!=GLContext::getGlContext()->getAvailInteraction().cend(); it++) {
            interaction_name.push_back((*it)->getName());
            interaction_ptr.push_back((*it));
            if (interaction == (*it)) m_selected_id_interaction = id;
            id++;
        }

        // A factory-created interaction is owned by OpenGlViewer and is not
        // necessarily in GLContext's scene-owned interaction list. Include it
        // explicitly so the Combo shows "Move Object" at startup rather than
        // misleadingly displaying "NO INTERACTION".
        if (interaction && getGLViewer()->isDynamicInteraction()) {
            interaction_name.push_back(interaction->getClassName());
            interaction_ptr.push_back(interaction);
            m_selected_id_interaction = id++;
        } else if (!interaction) {
            m_selected_id_interaction = 0;
        }

        if (m_selected_id_interaction>=interaction_name.size()) m_selected_id_interaction = 0;
        bool hasSelected_interaction = visual::comboSelection(interaction_name,m_selected_id_interaction,std::string("Avalaible Interaction"));
        if(hasSelected_interaction) {
            if (m_selected_id_interaction==0) {
                getGLViewer()->clearInteraction();
//                m_local_interaction = NULL;
//                m_interaction = NULL;
            } else if (m_selected_id_interaction<=InteractionFactory::getRegisteredKeys().size()) {
                auto interaction = InteractionFactory::createInteraction(m_selected_id_interaction-1);
                getGLViewer()->setDynamicInteraction(interaction);
//                m_local_interaction = InteractionFactory::createInteraction(m_selected_id_interaction-1);
//                m_interaction = m_local_interaction.get();
            } else {
                auto interaction = interaction_ptr[m_selected_id_interaction-InteractionFactory::getRegisteredKeys().size()-1];
                // Never convert the active dynamic interaction into a raw
                // model pointer: doing so drops the owner's shared_ptr and
                // leaves GLRenderingFrame with a dangling interaction.
                if (!(interaction == getGLViewer()->getInteraction() &&
                      getGLViewer()->isDynamicInteraction()))
                    getGLViewer()->setModelInteraction(interaction);
//                m_local_interaction = NULL;
//                m_interaction = interaction_ptr[m_selected_id_interaction-InteractionFactory::getRegisteredKeys().size()-1];
            }
        }
        ImGui::PopItemWidth();

    }

    void showCamera() {
        auto m_camera = getGLViewer()->getCamera();
        if (m_camera == NULL) return;
        BaseCamera * camera = m_camera;

        ImGui::BeginChild("Camera",ImVec2(0,0),ImGuiChildFlags_AutoResizeY|ImGuiChildFlags_Borders|ImGuiChildFlags_ResizeY|ImGuiChildFlags_FrameStyle);

        if (ImGui::TreeNodeEx("Camera")) { // collapsed initially; leave room for stiffness

    //        Vector3 pos = camera->getPosition();
    //        Quat ori = camera->getOrientation();

    //        ImGui::SameLine();
    //        ImGui::Text("Camera Position:");

    //        ImGui::Text("%f %f %f", pos[0],
    //                                pos[1],
    //                                pos[2]);
    //        ImGui::Text("%f %f %f %f",ori[0],
    //                                  ori[1],
    //                                  ori[2],
    //                                  ori[3]);

//            ImGui::Separator();
            if(ImGui::Button("ResetView")) camera->resetCamera();

            for (auto p : camera->getParams()) {
                ImGui::PushID(p);
                ImGui::BeginChild("##WindodgetChild",ImVec2(0,0),ImGuiChildFlags_AutoResizeY|ImGuiChildFlags_Borders|ImGuiChildFlags_ResizeY);

                ImGui::Text("%s",p->getName());
                ImGui::PushItemWidth(-1.0f);
                auto widget = visual::get_widget(p);
                if (widget) widget->draw();
                ImGui::PopItemWidth();

                ImGui::EndChild();
                ImGui::PopID();
            }
            ImGui::TreePop();
        }

        ImGui::EndChild();
    }

    void showInteraction() {
        auto m_interaction = getGLViewer()->getInteraction();
        if (m_interaction == NULL) return;

        BaseInteraction * interaction = m_interaction;

        // An auto-resizing child here used to be squeezed below the camera
        // controls. Reserve a readable, vertically resizable pane so widgets
        // such as plane-interaction stiffness are visible and scrollable.
        const float availableHeight = ImGui::GetContentRegionAvail().y;
        const bool moveObject = dynamic_cast<MoveObjectInteraction*>(interaction) != nullptr;
        const float editorHeight = moveObject ? 125.0f
            : std::max(300.0f, availableHeight > 0.0f
                                        ? availableHeight - 10.0f : 300.0f);
        ImGui::BeginChild("Interaction", ImVec2(0, editorHeight),
                          ImGuiChildFlags_Borders |
                          ImGuiChildFlags_ResizeY |
                          ImGuiChildFlags_FrameStyle);


        if (ImGui::TreeNodeEx("Interaction",ImGuiTreeNodeFlags_DefaultOpen)) {
            if (auto* move = dynamic_cast<MoveObjectInteraction*>(interaction)) {
                using Mode = MoveObjectInteraction::Mode;
                ImGui::TextUnformatted("Move Object");
                ImGui::SameLine();
                if (ImGui::SmallButton("Deactivate"))
                    move->setMode(Mode::None);
                const bool horizontal = ImGui::GetContentRegionAvail().x > 350.0f;
                if (ImGui::RadioButton("Translate", move->mode() == Mode::Translate))
                    move->setMode(Mode::Translate);
                if (horizontal) ImGui::SameLine();
                if (ImGui::RadioButton("Rotate", move->mode() == Mode::Rotate))
                    move->setMode(Mode::Rotate);
                if (horizontal) ImGui::SameLine();
                if (ImGui::RadioButton("Scale", move->mode() == Mode::Scale))
                    move->setMode(Mode::Scale);
                ImGui::TextDisabled("Ctrl+T / Ctrl+R / Ctrl+S in the OpenGL view");
                ImGui::Separator();
            }
            for (auto p : interaction->getInteractionParams()) {
                ImGui::PushID(p);
                ImGui::BeginChild("##WindodgetChild",ImVec2(0,0),ImGuiChildFlags_AutoResizeY|ImGuiChildFlags_Borders|ImGuiChildFlags_ResizeY);

                ImGui::Text("%s",p->getName());
                ImGui::PushItemWidth(-1.0f);
                auto widget = visual::get_widget(p);
                if (widget) widget->draw();
                ImGui::PopItemWidth();

                ImGui::EndChild();
                ImGui::PopID();
            }
            ImGui::TreePop();
        }

        ImGui::EndChild();
    }

    void pre_draw_gl() override {

    }

    void draw_menu() override {
        // Each section owns its selector AND its parameter widgets.
        ImGui::BeginChild("##CameraSection", ImVec2(0, 0),
            ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_Borders |
            ImGuiChildFlags_FrameStyle);
        ImGui::TextUnformatted("Camera");
        selectCamera();
        ImGui::TextDisabled("Ctrl+P: next available camera");
        showCamera();
        ImGui::EndChild();

        ImGui::Spacing();

        ImGui::BeginChild("##InteractionSection", ImVec2(0, 0),
            ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_Borders |
            ImGuiChildFlags_FrameStyle);
        ImGui::TextUnformatted("Interaction");
        selectInteraction();
        showInteraction();
        ImGui::EndChild();
    }







private:
    unsigned m_selected_id_camera;
    unsigned m_selected_id_interaction;

};

}

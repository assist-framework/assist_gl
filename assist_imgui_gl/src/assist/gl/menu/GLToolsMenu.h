#pragma once

#include <assist/gl/GLMenu.h>
#include <assist/gl/OpenGlViewer.h>
#include <assist/gl/interaction/ITranslatable.h>

namespace assist::gl {

class GLToolsMenu : public BaseMenuGL {
public:
    const char* name() const override { return "Tools"; }

    void draw_menu() override
    {
        auto* tool = getGLViewer()->getTranslateGizmo();
        bool enabled = tool->enabled();
        if (ImGui::Checkbox("Translate", &enabled))
            tool->setEnabled(enabled);

        auto* selected = GLContext::getGlContext()->selectedModel();
        auto* capability = selected ? dynamic_cast<ITranslatable*>(selected) : nullptr;
        if (enabled && (!capability || !capability->canTranslate()))
            ImGui::TextDisabled("Select an independent, translatable model.");

        if (enabled && capability && capability->canTranslate()) {
            ImGui::Text("Selected: %s", selected->getName());
            ImGui::TextDisabled("Drag an X/Y/Z arrow to translate.");
            ImGui::TextDisabled("Esc or right-click: cancel, release: commit.");
            ImGui::TextDisabled("Alt+click: change selection; elsewhere: camera.");
        }
        ImGui::Separator();
        ImGui::TextDisabled("SOFA mappings are read-only in this tool.");
        ImGui::TextDisabled("Pause the simulation while editing DOFs.");
    }
};

} // namespace assist::gl

#pragma once

#include <assist/core/helper/BackTrace.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/visual/Utils.h>
#include <assist/gl/visual/VisualModel.h>
#include <assist/gl/OpenGlViewer.h>


namespace assist::gl {

class RenderingMenu : public BaseMenuGL {
public:
    RenderingMenu()
    {}

    const char * name() const override { return "Rendering"; }

    void draw_menu() override {
        auto * frame = getGLViewer()->getFrame();
        auto * flags = frame->getVisualFlags();

        assist::gl::BoundingBox bbox = GLContext::getGlContext()->getBBox();

        Vec3f back = frame->d_backgroundColor.getValue();
        if (ImGui::ColorEdit3("Background color", back.data(),ImGuiColorEditFlags_NoInputs)) {
            frame->d_backgroundColor.setValue(back);
        }

        std::vector<std::string> screenSizes = {"Full-size", "Half-size", "Minimum-size"};

        unsigned item_current_idx_resolution = 0;
        for (unsigned i=0;i<screenSizes.size();i++) {
            if (screenSizes[i] == frame->d_resolution.getValue())
                item_current_idx_resolution = i;
        }

        ImGui::PushItemWidth(ImGui::CalcTextSize("Minimum-size").x * 1.5);
        if (visual::comboSelection(screenSizes,item_current_idx_resolution,std::string("Render size"))) {
            if (screenSizes[item_current_idx_resolution] != frame->d_resolution.getValue()) {
                frame->d_resolution.setValue(screenSizes[item_current_idx_resolution]);
            }
        }
        ImGui::PopItemWidth();

        ImGui::Separator();

        ImGui::Text("Scene BBox:");

        ImGui::Text("%f %f %f", bbox.minBBox()[0],
                                bbox.minBBox()[1],
                                bbox.minBBox()[2]);
        ImGui::Text("%f %f %f", bbox.maxBBox()[0],
                                bbox.maxBBox()[1],
                                bbox.maxBBox()[2]);

        // Keep the controls with the bounding-box coordinates, not above
        // the Rendering tabs. This is the very same Params<bool> consumed
        // by GLContext::prepareFrame (default: cached geometry).
        auto *general = flags->get<GeneralFlags>();
        bool recomputeEachFrame = general->d_recomputeBBoxEveryFrame.getValue();
        if (ImGui::Checkbox("Recompute BBox every frame", &recomputeEachFrame))
            general->d_recomputeBBoxEveryFrame.setValue(recomputeEachFrame);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("Disable to reuse cached bounds; enable to refresh all visual models each rendered frame.");

        if (ImGui::Button("Recompute BBox now"))
            GLContext::getGlContext()->requestBBoxRecompute();
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("Refresh the cached scene BBox once, before the next render. Camera framing is unchanged.");

        ImGui::Separator();

        ImGui::BeginTabBar("VisualFlagsTab",ImGuiTabBarFlags_Reorderable);
        for (auto it=flags->internalData().cbegin();it!=flags->internalData().cend();it++) {
            if (auto flag = std::dynamic_pointer_cast<DisplayFlag>(it->second)) {
                if (ImGui::BeginTabItem(flag->getName())) {
                    GLMainMenuFactory::invoke(it->second.get());
                    if (dynamic_cast<LightFlags*>(it->second.get())) {
                        const auto& error = frame->shadowError();
                        if (!error.empty())
                            ImGui::TextWrapped("Shadow renderer: %s", error.c_str());
                    }
                    ImGui::EndTabItem();
                }
            }
        }
        ImGui::EndTabBar();

    }

};

}

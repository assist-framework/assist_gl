#pragma once

#include <cstring>
#include <string>

#include <assist/core/helper/BackTrace.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/model/BaseData.h>
#include <assist/core/model/Context.h>
#include <assist/visual/Utils.h>
#include <assist/gl/visual/VisualModel.h>
#include <assist/gl/GLMenu.h>
#include <assist/visual/VisualFactory.h>
#include <assist/visual/navigation/NavigationTree.h>
#include <assist/visual/inspector/InspectorTabs.h>

namespace assist::gl {

class GLModelInsight : public BaseMenuGL, private visual::ImGuiNavigationActions {
public:
    GLModelInsight()
        : m_height(0.0f)
        , m_bottom_height(300.0f)
        , m_selected_model(nullptr)
        , m_selected_visual(nullptr)
        , m_last_gl_selection(nullptr)
    {
        memset(m_filter, 0, sizeof(m_filter));
    }

    const char * name() const override { return "Selection"; }

    static void DrawEye(ImDrawList * dl,
                        const ImVec2 & min,
                        const ImVec2 & max,
                        bool visible,
                        ImU32 color);

    void draw_menu() override;

private:
    static bool isRealVisualModel(BaseVisualModel * model);
    static bool isDisplayable(const visual::ImGuiHierarchyNode& entry, const std::string & filter);

    void syncSelectionFromOpenGL();
    void selectObject(core::BaseNode * node, BaseVisualModel * visual);

    void showNavigation();
    void showObject(const visual::ImGuiHierarchyNode& entry, const std::string & filter);
    void showSelection();

    bool navigationSelected(const visual::ImGuiHierarchyNode& node) const override;
    void navigationSelect(visual::ImGuiHierarchyNode& node) override;
    void navigationOpenInspector(visual::ImGuiHierarchyNode& node) override;


private:
    float m_height;
    float m_bottom_height;
    char m_filter[256];

    core::BaseNode * m_selected_model;
    BaseVisualModel * m_selected_visual;
    BaseVisualModel * m_last_gl_selection;
    bool m_focusNavigation = false;
    // External SOFA object selection is re-resolved during each tree render.
    // Do not retain its wrapper without verifying that the native item exists.
    const void* m_selected_external_identity = nullptr;
    visual::InspectorContext m_selected_external;
};

} // namespace assist::gl

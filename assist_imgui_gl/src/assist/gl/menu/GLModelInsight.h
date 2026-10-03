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

namespace assist::gl {

class GLModelInsight : public BaseMenuGL {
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
    static bool matchesFilter(core::BaseNode * node, const std::string & filter);
    static bool isDisplayable(core::BaseNode * node, const std::string & filter);

    void syncSelectionFromOpenGL();
    void selectObject(core::BaseNode * node, BaseVisualModel * visual);

    void showNavigation();
    void showObject(core::BaseNode * node, const std::string & filter);
    void showSelection();

    void drawModelTab();
    void drawVisualModelTab();
    void drawDataList(core::ParamsContainer * container, core::BaseData * self_data = nullptr);
    static void drawData(core::BaseData * data);
    static bool isSaved(const core::BaseData * data);
    static void toggleSaved(core::BaseData * data);

private:
    float m_height;
    float m_bottom_height;
    char m_filter[256];

    core::BaseNode * m_selected_model;
    BaseVisualModel * m_selected_visual;
    BaseVisualModel * m_last_gl_selection;
};

} // namespace assist::gl

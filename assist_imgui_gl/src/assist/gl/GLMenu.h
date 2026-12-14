#pragma once

#include <memory>
#include <map>
#include <functional>
#include <string>
#include <typeinfo>
#include <vector>
#include <assist/core/model/Base.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/visual/imgui.h>
#include <assist/core/factory/TreeFactory.h>
#include <assist/core/model/links/Params.h>
#include <assist/visual/Utils.h>

namespace assist::gl {

class OpenGlViewer;
class GLMenu;
class BaseVisualModel;

// Shared compact disclosure used by Rendering display sections and by the
// camera/interaction parameter previews.  Keeping it here prevents the same
// blue header from slowly diverging between menus.
inline bool beginBluePreviewSection(const char* id, const char* label,
                                    bool defaultOpen = false,
                                    bool* collapsePanel = nullptr) {
    ImGui::PushStyleColor(ImGuiCol_Header,
        ImVec4(0.10f, 0.32f, 0.62f, 0.90f));
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered,
        ImVec4(0.13f, 0.39f, 0.74f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_HeaderActive,
        ImVec4(0.08f, 0.27f, 0.55f, 1.00f));
    ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_Framed |
                               ImGuiTreeNodeFlags_SpanAvailWidth;
    if (defaultOpen) flags |= ImGuiTreeNodeFlags_DefaultOpen;
    if (collapsePanel) {
        // As with ImGui's collapsing-header close button, allow a trailing
        // action without adding a separate row or overlapping the label.
        flags |= ImGuiTreeNodeFlags_AllowOverlap |
                 ImGuiTreeNodeFlags_ClipLabelForTrailingButton |
                 ImGuiTreeNodeFlags_NoTreePushOnOpen;
        *collapsePanel = false;
    }
    const bool open = ImGui::TreeNodeEx(id, flags, "%s", label);
    ImGui::PopStyleColor(3);
    if (collapsePanel) {
        const ImVec2 headerMin = ImGui::GetItemRectMin();
        const ImVec2 headerMax = ImGui::GetItemRectMax();
        const ImVec2 contentPos = ImGui::GetCursorScreenPos();
        ImGui::SetCursorScreenPos(ImVec2(
            std::max(headerMin.x, headerMax.x - ImGui::GetFrameHeight()), headerMin.y));
        ImGui::PushID(id);
        *collapsePanel = ImGui::ArrowButton("##CollapsePanel", ImGuiDir_Left);
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal))
            ImGui::SetTooltip("Hide controls");
        ImGui::PopID();
        ImGui::SetCursorScreenPos(contentPos);
        if (open) ImGui::TreePush(id);
    }
    return open;
}

class BaseMenuGL : public core::ParamsContainer {
    friend class GLMenu;
public:
    typedef std::shared_ptr<BaseMenuGL> SPtr;

    //during menu draw
    virtual void draw_menu() = 0;

    virtual const char * name() const = 0;

    virtual void init() {}

    virtual void pre_draw_gl( ) {}

    virtual void post_draw_gl() {}

    virtual std::string className() const { return core::helper::NameDecoder::decodeClassName(typeid(*this)); }

    OpenGlViewer * getGLViewer();

protected:
    GLMenu * m_menu;
};

class GLMenu : public core::ParamsContainer {
public:

    core::Params<float> d_menuWidth;
    core::Params<bool> d_menuVisible;

    GLMenu(OpenGlViewer * f);

    // The OpenGL picker can change the selected model after the left pane is drawn.
    // Focus the Selection tab on the following ImGui frame.
    void focusSelectionOnNextDraw() { m_focusSelectedTab = true; }

    ImVec2 do_split_menu_draw() {
        auto size_avail = ImGui::GetContentRegionAvail();
        if (!d_menuVisible.getValue()) {
            const float collapsedWidth = ImGui::GetFrameHeight();
            ImGui::BeginChild("SelectionCollapsed", ImVec2(collapsedWidth, 0), false,
                              ImGuiWindowFlags_NoScrollbar |
                              ImGuiWindowFlags_NoScrollWithMouse);
            if (ImGui::ArrowButton("##ShowOpenGLMenu", ImGuiDir_Right))
                d_menuVisible.setValue(true);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal))
                ImGui::SetTooltip("Show OpenGL controls");
            ImGui::EndChild();
            ImGui::SameLine();
            const float rightPaneWidth = std::max(
                1.0f, size_avail.x - collapsedWidth - ImGui::GetStyle().ItemSpacing.x);
            return ImVec2(rightPaneWidth, size_avail.y);
        }

        float rightPaneWidth = size_avail.x-d_menuWidth.getValue();

        float menuW = d_menuWidth.getValue();
        visual::Splitter("##Splitter", true, 4.0f, &menuW, &rightPaneWidth, MINIMUM_SPLITTER_WIDTH, MINIMUM_SPLITTER_WIDTH);
        d_menuWidth.setValue(menuW);


        ImGui::BeginChild("Selection", ImVec2(menuW, 0), false);
        if (d_menuWidth.getValue()>MINIMUM_SPLITTER_WIDTH) {
            draw_menu();
        }

        ImGui::EndChild();
        ImGui::SameLine();

        return ImVec2(rightPaneWidth,size_avail.y);
    }

    void draw_menu();

    void pre_draw_gl();

    void post_draw_gl();

    template<class T>
    static inline int addMenu(int id = typeid(T).hash_code()) {
        return addMenu(id,[](){ return BaseMenuGL::SPtr(new T()); });
    }

    inline OpenGlViewer * getGLViewer() { return m_frame; }

    const std::map<size_t,BaseMenuGL::SPtr> & getMenu() { return m_menu; }

    double get_menu_width() { return d_menuWidth.getValue(); }

    void set_menu_width(double d) { d_menuWidth.setValue(d); }

private:
    std::map<size_t,BaseMenuGL::SPtr> m_menu;
    OpenGlViewer * m_frame;
    BaseVisualModel* m_lastSelectedVisual = nullptr; // comparison only
    bool m_focusSelectedTab = false;

    void ShowMenu();

    static int addMenu(size_t id, std::function<BaseMenuGL::SPtr()> f);

};


struct GLMainMenuTag {

    static void defaultHandler(void * /*data*/, const std::type_info & runtime_type) {
        // not found in top-level children
        ImGui::Text("[GLMainMenuTag] : Cannot find handler for type %s",core::helper::NameDecoder::decodeFullName(runtime_type).c_str());
    }
};

// Factory pour le SAVE de n’importe quel type T
using GLMainMenuFactory = assist::core::TreeFactory<
    GLMainMenuTag,    // Tag unique
    void              // RETURN
>;

// Rendering controls are discovered from the DisplayFlag instances owned by
// each view. Plugins register them in one of Rendering's tabs and may provide
// a section name; no plugin-specific top-level tab is needed.
struct RenderingMenuEntry {
    std::string tab;
    std::string section;
    int order = 1000;
};

class RenderingMenuRegistry {
public:
    template<class T>
    static int add(const char* tab, const char* section, int order,
                   void (*draw)(T*)) {
        GLMainMenuFactory::add<T>(draw);
        return registerType(typeid(T), {tab ? tab : "",
                                        section ? section : "",
                                        order});
    }

    static RenderingMenuEntry entryFor(const std::type_info& type,
                                       const char* fallbackSection);

private:
    static int registerType(const std::type_info& type,
                            RenderingMenuEntry entry);
};

// Unified visibility categories. A provider contributes persistent boolean
// controls using slash-separated paths (for example SOFA/Visual/Models).
// RenderingMenu merges identical paths and draws the complete ASSIST + plugin
// collection as one compact tree.
struct RenderingCategoryControl {
    std::string path;
    bool defaultValue = true;
    std::function<bool()> value;
    std::function<void(bool)> setValue;
};

class RenderingCategoryRegistry {
public:
    using Controls = std::vector<RenderingCategoryControl>;
    using Collector = std::function<void(void*, Controls&)>;

    template<class T>
    static int add(void (*collect)(T*, Controls&)) {
        return registerType(typeid(T),
            [collect](void* data, Controls& controls) {
                collect(static_cast<T*>(data), controls);
            });
    }

    static void collect(void* data, const std::type_info& type,
                        Controls& controls);

private:
    static int registerType(const std::type_info& type, Collector collector);
};


}

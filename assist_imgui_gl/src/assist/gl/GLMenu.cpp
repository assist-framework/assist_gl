#include <assist/gl/GLMenu.h>
#include <assist/gl/GLContext.h>
#include <assist/visual/imgui.h>
#include <assist/visual/Utils.h>
#include <assist/visual/PanelTabBar.h>

#include <typeindex>

namespace assist::gl {

static std::map<size_t,std::function<BaseMenuGL::SPtr()> > s_menu_creator;
static std::map<std::type_index, RenderingMenuEntry> s_rendering_menu_entries;
static std::map<std::type_index, RenderingCategoryRegistry::Collector>
    s_rendering_category_collectors;

int RenderingMenuRegistry::registerType(const std::type_info& type,
                                        RenderingMenuEntry entry) {
    s_rendering_menu_entries[std::type_index(type)] = std::move(entry);
    return static_cast<int>(s_rendering_menu_entries.size());
}

RenderingMenuEntry RenderingMenuRegistry::entryFor(
        const std::type_info& type, const char* fallbackSection) {
    const auto it = s_rendering_menu_entries.find(std::type_index(type));
    if (it != s_rendering_menu_entries.end()) return it->second;
    return {"Categories", fallbackSection ? fallbackSection : "", 1000};
}

int RenderingCategoryRegistry::registerType(const std::type_info& type,
                                             Collector collector) {
    s_rendering_category_collectors[std::type_index(type)] = std::move(collector);
    return static_cast<int>(s_rendering_category_collectors.size());
}

void RenderingCategoryRegistry::collect(void* data, const std::type_info& type,
                                        Controls& controls) {
    const auto it = s_rendering_category_collectors.find(std::type_index(type));
    if (it != s_rendering_category_collectors.end()) it->second(data, controls);
}


OpenGlViewer * BaseMenuGL::getGLViewer() {
    return m_menu->getGLViewer();
}

int GLMenu::addMenu(size_t id, std::function<BaseMenuGL::SPtr()> f) {
    s_menu_creator[id] = f;
    return s_menu_creator.size();
}

GLMenu::GLMenu(OpenGlViewer *f)
: d_menuWidth(_init(460.0f,"menu_width","menu width"))
, d_menuVisible(_init(true,"menu_visible","Show the OpenGL side menu"))
// , m_rendering_factor(1.0)
, m_frame(f)
{
    //sync menu with factory
    for (auto it=s_menu_creator.cbegin();it!=s_menu_creator.cend();it++) {
        auto menu = m_menu.find(it->first);
        if (menu == m_menu.cend()) {
            auto menu = it->second();
            menu->m_menu = this;
            menu->init();
            m_menu[it->first] = menu;
        }
    }
}

void GLMenu::draw_menu() {
    //sync menu with factory
    for (auto it=s_menu_creator.cbegin();it!=s_menu_creator.cend();it++) {
        auto menu = m_menu.find(it->first);
        if (menu == m_menu.cend()) {
            auto menu = it->second();
            menu->m_menu = this;
            menu->init();
            m_menu[it->first] = menu;
        }
    }

    ShowMenu();
}

void GLMenu::pre_draw_gl() {
    for (auto it=m_menu.cbegin();it!=m_menu.cend();it++) {
        it->second->pre_draw_gl();
    }
}

void GLMenu::post_draw_gl() {
    for (auto it=m_menu.cbegin();it!=m_menu.cend();it++) {
        it->second->post_draw_gl();
    }
}


void GLMenu::ShowMenu() {
    // Picking happens at the end of OpenGlViewer::draw, after this menu. On
    // the next frame open Selection so the object inspector is immediately
    // visible instead of leaving the user on Interaction or Rendering.
    BaseVisualModel* selected = GLContext::getGlContext()->selectedModel();
    if (selected != m_lastSelectedVisual) {
        m_lastSelectedVisual = selected;
        if (selected) m_focusSelectedTab = true;
    }

    bool collapse = false;
    const bool open = visual::beginPanelTabBar("GLViewMenuBar", ImGuiTabBarFlags_Reorderable,
                                              collapse, "Hide OpenGL controls");
    if (collapse) d_menuVisible.setValue(false);
    if (!open) return;
    for (auto it=m_menu.cbegin();it!=m_menu.cend();it++) {
        // Camera and interaction selectors are part of Rendering now.  Keep
        // the registered menu object alive for its state, but do not expose a
        // third top-level tab.
        if (std::string(it->second->name()) == "Interaction") continue;
        const bool focus = m_focusSelectedTab &&
                           std::string(it->second->name()) == "Selection";
        if (ImGui::BeginTabItem(it->second->name(),
                nullptr, focus ? ImGuiTabItemFlags_SetSelected
                               : ImGuiTabItemFlags_None)) {
            if (std::string(it->second->name()) == "Rendering") {
                for (const auto& candidate : m_menu) {
                    if (std::string(candidate.second->name()) == "Interaction") {
                        candidate.second->draw_menu();
                        ImGui::SeparatorText("Rendering options");
                        break;
                    }
                }
            }
            it->second->draw_menu();
            ImGui::EndTabItem();
        }
    }
    ImGui::EndTabBar();
    m_focusSelectedTab = false;
}


}

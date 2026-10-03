#include <assist/gl/GLMenu.h>
#include <assist/visual/imgui.h>
#include <assist/visual/Utils.h>

namespace assist::gl {

static std::map<size_t,std::function<BaseMenuGL::SPtr()> > s_menu_creator;


OpenGlViewer * BaseMenuGL::getGLViewer() {
    return m_menu->getGLViewer();
}

int GLMenu::addMenu(size_t id, std::function<BaseMenuGL::SPtr()> f) {
    s_menu_creator[id] = f;
    return s_menu_creator.size();
}

GLMenu::GLMenu(OpenGlViewer *f)
: d_menuWidth(_init(400.0f,"menu_width","menu width"))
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
    ImGui::BeginTabBar("GLViewMenuBar",ImGuiTabBarFlags_Reorderable);
    for (auto it=m_menu.cbegin();it!=m_menu.cend();it++) {
        if (ImGui::BeginTabItem(it->second->name())) {
            it->second->draw_menu();
            ImGui::EndTabItem();
        }
    }
    ImGui::EndTabBar();
}


}

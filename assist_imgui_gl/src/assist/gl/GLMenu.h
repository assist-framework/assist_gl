#pragma once

#include <memory>
#include <map>
#include <functional>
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

    GLMenu(OpenGlViewer * f);

    // The OpenGL picker can change the selected model after the left pane is drawn.
    // Focus the Selection tab on the following ImGui frame.
    void focusSelectionOnNextDraw() { m_focusSelectedTab = true; }

    ImVec2 do_split_menu_draw() {
        auto size_avail = ImGui::GetContentRegionAvail();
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


}

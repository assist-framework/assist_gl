#include <assist/visual/VisualFactory.h>
#include <assist/gl/GLContext.h>
#include <assist/visual/window/MainWindow.h>
#include <filesystem>

namespace assist::visual {

static void tab_view_visual(gl::OwnerVisualModel * visual) {
    visual::TabViewFactory::invoke(visual->getOwner());
}

static const bool initPluginAtLoad = []() {

    visual::TabViewFactory::add<gl::OwnerVisualModel>(&tab_view_visual);
    return true;
}();

}

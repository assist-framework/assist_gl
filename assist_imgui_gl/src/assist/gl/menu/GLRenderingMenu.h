#pragma once

#include <assist/core/helper/BackTrace.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/visual/Utils.h>
#include <assist/gl/visual/VisualModel.h>
#include <assist/gl/OpenGlViewer.h>

#include <memory>


namespace assist::gl {

class RenderingMenu : public BaseMenuGL {
public:
    RenderingMenu() = default;

    const char * name() const override { return "Rendering"; }

    void draw_menu() override;

};

}

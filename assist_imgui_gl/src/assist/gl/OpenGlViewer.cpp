#include <assist/gl/OpenGlViewer.h>
#include <assist/visual/custom_gui/CustomGUIFactory.h>

namespace assist::gl {

int OpenGlViewerInt = visual::CustomGUIFactory::RegisterClass()
.add<OpenGlViewer>("GLRenderingFrame");

}

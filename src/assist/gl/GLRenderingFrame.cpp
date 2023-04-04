#include <assist/gl/GLRenderingFrame.h>
#include <assist/core/visual/custom_gui/CustomGUIFactory.h>

namespace assist::gl
{
	int GLRenderingFrameInt = visual::CustomGUIFactory::RegisterClass()
			.add<GLRenderingFrame>("GLRenderingFrame");
};

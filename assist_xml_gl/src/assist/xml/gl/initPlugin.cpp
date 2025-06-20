#include <assist/xml/gl/GLContext.h>
#include <assist/xml/gl/VisualModel.h>

#include <assist/xml/gl/DisplayFlag.h>

namespace assist::xml {

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {

    xml::XMLFactory::add<gl::GLContext>(&save, &load);
    xml::XMLFactory::add<gl::BaseVisualModel>(&save, &load);
    // xml::XMLFactory::add<gl::DisplayFlag>(&save,&load);

}

} 

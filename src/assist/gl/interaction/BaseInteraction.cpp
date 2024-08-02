#include <assist/gl/interaction/BaseInteraction.h>
#include <assist/gl/GLContext.h>

namespace assist::gl {

BaseInteraction::BaseInteraction()
: m_dynamic(false) {
    GLContext::getGlContext()->m_avail_interaction.insert(this);
}

BaseInteraction::~BaseInteraction() {
    GLContext::getGlContext()->m_avail_interaction.erase(this);
}

}

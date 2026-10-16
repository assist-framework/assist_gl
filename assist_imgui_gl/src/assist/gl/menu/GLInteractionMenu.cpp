#include <assist/gl/menu/GLInteractionMenu.h>
#include <assist/gl/GLMenu.h>
#include <assist/gl/interaction/TransformInteraction.h>
#include <assist/gl/interaction/InteractionFactory.h>

namespace assist::gl {

// One Move Object entry alongside SofaSpring. Translate/Rotate/Scale are
// local radio modes, not three factory-registered interactions.
int MoveObjectInteractionRegistration = InteractionFactory::RegisterClass::add<MoveObjectInteraction>();

int GLInteractionMenuInt = GLMenu::addMenu<GLInteractionMenu>(2);

} // namespace assist::gl

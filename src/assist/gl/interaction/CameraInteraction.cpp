#include <assist/gl/interaction/InteractionFactory.h>
#include <assist/gl/interaction/CameraInteraction.h>

namespace assist::gl {

int CameraInteractionClass = InteractionFactory::RegisterClass()
.add<CameraInteraction>("CameraInteraction");

}

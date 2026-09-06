#include <assist/gl/visual/OpenglFactory.h>

namespace assist::gl {

Iterable<BaseVisualModel> OwnerVisualModel::getChilds() {
    if (auto * context = dynamic_cast<core::ContainerContext *>(getOwner())) {
        return core::makeFilterIterable<BaseVisualModel>(context->getNodes(), [](auto * node) {
            return to_gl(node);
        });
    }
    return core::makeEmptyIterable<BaseVisualModel>();
}

}

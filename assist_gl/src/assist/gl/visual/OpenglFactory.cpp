#include <assist/gl/visual/OpenglFactory.h>
#include <assist/core/model/nodes/GroupNode.h>
#include <assist/core/model/nodes/BlockNode.h>

namespace assist::gl {


    class GroupGLDrawer : public gl::VisualModel<core::GroupNode> {
    public:

        GroupGLDrawer(core::GroupNode * p)
        : gl::VisualModel<core::GroupNode>(p)
        {}

        Iterable<BaseVisualModel> getChilds() override {
            return core::makeFilterIterable<BaseVisualModel>(m_object->getNodes(),[](auto n) -> BaseVisualModel * { return assist::gl::to_gl(n); });
        }
    };

    class BlockGLDrawer : public gl::VisualModel<core::BlockNode> {
    public:

        BlockGLDrawer(core::BlockNode * p)
        : gl::VisualModel<core::BlockNode>(p)
        {}

        Iterable<BaseVisualModel> getChilds() override {
            return core::makeFilterIterable<BaseVisualModel>(m_object->getNodes(),[](auto n) -> BaseVisualModel * { return assist::gl::to_gl(n); });
        }
    };

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        assist::gl::OpenglFactory::RegisterGL()
                .add<GroupGLDrawer>()//"GL Model for drawing internal nodes in groups");
                .add<BlockGLDrawer>();//"GL Model for drawing internal nodes in blocks");
    }

}

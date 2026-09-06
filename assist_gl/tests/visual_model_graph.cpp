#include <assist/gl/visual/OpenglFactory.h>
#include <assist/core/model/nodes/BlockNode.h>
#include <assist/core/model/nodes/GroupNode.h>
#include <cassert>

using namespace assist;

class RenderedBlock : public core::BlockNode {};
class RenderedBlockGL : public gl::VisualModel<RenderedBlock> {
public:
    using VisualModel::VisualModel;
};

int main() {
    gl::OpenglFactory::RegisterGL().add<RenderedBlockGL>();
    auto root = std::make_shared<core::BlockNode>();
    auto * group = root->create_node<core::GroupNode>("group");
    auto rendered = std::make_shared<RenderedBlock>();
    group->moveNode(rendered);
    rendered->setName("rendered");
    auto * leaf = rendered->create_node<core::BlockNode>("leaf");

    auto * rootGL = gl::to_gl(root);
    assert(rootGL && rootGL == gl::to_gl(root.get()));
    assert(rootGL->isEmpty() && rootGL->hasChild());
    auto * groupGL = rootGL->getChild(group->getClassName(), "group");
    assert(groupGL && groupGL->isEmpty() && groupGL->hasChild());
    auto * renderedGL = groupGL->getChild(rendered->getClassName(), "rendered");
    assert(dynamic_cast<RenderedBlockGL *>(renderedGL));
    assert(!renderedGL->isEmpty() && renderedGL->hasChild());
    auto * leafGL = renderedGL->getChild(leaf->getClassName(), "leaf");
    assert(leafGL && leafGL->isEmpty() && !leafGL->hasChild());
    assert(leafGL == gl::to_gl(leaf));
    rootGL->d_show.setValue(false);
    assert(!leafGL->d_show.getValue());
    rootGL->d_show.setValue(true);
    assert(leafGL->d_show.getValue());
    leaf->create_node<core::BlockNode>("new child");
    assert(leafGL->hasChild());
    assert(gl::to_gl(static_cast<core::InternalDataOwner *>(nullptr)) == nullptr);
    assert(gl::to_gl(std::shared_ptr<core::BlockNode>()) == nullptr);
}

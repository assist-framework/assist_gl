#include <assist/core/model/Base.h>
#include <assist/ast/AstFactory.h>
#include <assist/gl/GLContext.h>
#include <assist/gl/menu/GLRenderingMenu.h>
#include <assist/ast/binding/AST_Container.h>
#include <assist/ast/binding/AST_InternalDataContainer.h>

namespace assist::ast {

namespace AST_GLRenderingFrame {

    bool save(gl::RenderingMenu * menu, AstElement * elmt) {
        auto e = elmt->as<AstInternalDataElement>();
        if (! e) return false;

        AST_ParamsContainer::save(menu,e);

        auto flag = AstInternalDataElement::create("VisualFlags");
        if (AstSaveFactory::invoke(&menu->getGLViewer()->getFrame()->getVisualFlags()->internalData(),flag.get()))
            e->addChild(flag);

        return true;
    }


    bool load(gl::RenderingMenu * menu, AstElement * elmt) {
        auto e = elmt->as<AstInternalDataElement>();
        if (! e) return false;

        AST_ParamsContainer::load(menu,e);

        for (auto child : e->getChilds()) {
            if (child->getClassName() == "VisualFlags") {
                AstLoadFactory::invoke(&menu->getGLViewer()->getFrame()->getVisualFlags()->internalData(),child.get());
            } else {
                std::cerr << "GLRenderingFrame cannot load " << child->getClassName() << std::endl;
            }
        }

        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstSaveFactory::add<gl::RenderingMenu>(&save);
        AstLoadFactory::add<gl::RenderingMenu>(&load);
    }

}

}

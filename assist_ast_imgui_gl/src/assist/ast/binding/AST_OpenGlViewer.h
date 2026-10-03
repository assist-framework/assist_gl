#pragma once

#include <assist/core/model/Base.h>
#include <assist/ast/AstFactory.h>
#include <assist/gl/GLContext.h>
#include <assist/gl/OpenGlViewer.h>
#include <assist/ast/binding/AST_Container.h>

namespace assist::ast {

namespace AST_OpenGlViewer {

    bool save(gl::OpenGlViewer * gl, AstElement * elmt) {
        auto e = elmt->as<AstInternalDataElement>();
        if (! e) return false;

        AST_ParamsContainer::save(gl,e);

        auto frame = AstInternalDataElement::create("GLRenderingFrame");
        if (AstSaveFactory::invoke(gl->getFrame(),frame.get()))
            e->addChild(frame);

        auto menu = AstInternalDataElement::create("GLMenu");
        if (AstSaveFactory::invoke(gl->getMenu(),menu.get()))
            e->addChild(menu);

        return true;
    }

    bool load(gl::OpenGlViewer * gl, AstElement * elmt) {
        auto parent = elmt->as<AstInternalDataElement>();
        if (! parent) return false;

        for (auto attr : parent->getAttributes()) {
            if (auto p = gl->getParam(attr.first)) {
                AstLoadFactory::invoke(p,parent);
            } else {
                std::cerr << "[AST Loader] OpenGlViewer has no attribute '" << attr.first << "'" << std::endl;
            }
        }

        for (auto child : parent->getChilds()) {
           if (child->getClassName() == "GLRenderingFrame") {
                AstLoadFactory::invoke(gl->getFrame(),child.get());
           } else if (child->getClassName() == "GLMenu") {
               AstLoadFactory::invoke(gl->getMenu(),child.get());
           } else {
               std::cerr << "OpenGlViewer cannot load child " << child->getClassName() << std::endl;
           }
        }

        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstSaveFactory::add<gl::OpenGlViewer>(&save);
        AstLoadFactory::add<gl::OpenGlViewer>(&load);
    }

}

}

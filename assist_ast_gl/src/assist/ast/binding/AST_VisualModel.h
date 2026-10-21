#pragma once

#include <assist/gl/visual/VisualModel.h>
#include <assist/ast/AstFactory.h>
#include <assist/ast/binding/AST_Container.h>

namespace assist::ast {

namespace AST_BaseVisualModel {

    bool save(assist::gl::BaseVisualModel * bvm, AstElement * elmt) {
        auto currElem = elmt->as<AstInternalDataElement>();
        if (! currElem) return false;

        auto attr = AstAttribute::create("name");
        attr->setValue(bvm->getName());
        currElem->addAttribute(attr);
        attr->bind(bvm);

        AST_ParamsContainer::save(bvm,currElem);

        for (auto vm : bvm->getChilds()) {
            auto child = AstInternalDataElement::create(vm->getClassName());
            currElem->addChild(child);
            AstSaveFactory::invoke(vm, child.get());  // Call the non-member function
        }

        return true;
    }

    bool load(assist::gl::BaseVisualModel * bvm, AstElement * elmt) {
        auto currElem = elmt->as<AstInternalDataElement>();
        if (! currElem) return false;

        AST_ParamsContainer::load(bvm,currElem);

        for (auto c : currElem->getChilds()) {
            auto attr_name = c->getAttribute("name");
            if (! attr_name || ! attr_name->hasValue()) {
                std::cerr << "[AST Loader] Cannot load a visual model without name classname : " << c->getClassName() << std::endl;
                continue;
            }

            std::string name = attr_name->getValue();
            // c->delAttribute("name");
            c->bind(bvm);

            // std::cerr << "[AST DEBUG][View] lookup child parent='" << bvm->getName()
            //           << "' class='" << c->getClassName() << "' name='" << name << "'" << std::endl;
            auto vm = bvm->getChild(c->getClassName(),name);
            if (vm == NULL) {
                // std::cerr << "[Ast Loader] Cannot find visual model with className " << c->getClassName() << " and name " << name << std::endl;
                // std::cerr << "[AST DEBUG][View] available children of '" << bvm->getName() << "':";
                for(auto * available:bvm->getChilds())
                    std::cerr << " [" << available->getClassName() << ":" << available->getName() << "]";
                std::cerr << std::endl;
                continue;
            }

            AstLoadFactory::invoke(vm, c.get());  // Call the non-member function
        }

        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstSaveFactory::add<gl::BaseVisualModel>(&save);
        AstLoadFactory::add<gl::BaseVisualModel>(&load);
    }


}

} 

#pragma once

#include <GL/glew.h>
#include <GL/gl.h>
#include <GL/glu.h>

#include <assist/core/type/Vec.h>
#include <assist/gl/visual/OpenglFactory.h>
#include <assist/core/model/Context.h>
#include <assist/gl/camera/CameraFactory.h>
#include <assist/gl/interaction/BaseInteraction.h>
#include <assist/gl/interaction/InteractionFactory.h>
#include <assist/ast/AstFactory.h>
#include <assist/gl/GLContext.h>

namespace assist::ast {

namespace AST_GLContext {
    // Forward declaration of the AST functions for BaseVisualModel
    // void loadFromAst(BaseVisualModel* vm, core::helper::AstElement::SPtr elem);
    // void saveToAst(BaseVisualModel* vm, core::helper::AstElement::SPtr elem);

    bool load(assist::gl::GLContext * glc, AstElement * elmt) {
        auto loadedInternalData = elmt->as<AstInternalDataElement>();
        if (! loadedInternalData) return false;

        for (auto attr : loadedInternalData->getAttributes()) {
            if (attr.second->hasValue())
                glc->setParam(attr.second->getName(), attr.second->getValue());
        }

        for (auto c : loadedInternalData->getChilds()) {
            auto attr_name  = c->getAttribute("name");
            if (! attr_name || ! attr_name->hasValue()) {
                std::cerr << "[AST Loader] Cannot load a visual model without name : className = " << c->getClassName() << std::endl;
                continue;
            }

            std::string name = attr_name->getValue();
            // c->delAttribute("name");
            c->bind(glc);

            // std::cerr << "[AST DEBUG][View] lookup root visual class='" << c->getClassName()
            //           << "' name='" << name << "'" << std::endl;
            auto vm = glc->getChild(c->getClassName(),name);
            if (vm == NULL) {
                std::cerr << "[AST Loader] Cannot find visual model with className " << c->getClassName() << " and name " << name << std::endl;
                // std::cerr << "[AST DEBUG][View] available root visuals:";
                for(auto * available:glc->getChilds())
                    std::cerr << " [" << available->getClassName() << ":" << available->getName() << "]";
                std::cerr << std::endl;
                continue;
            }

            AstLoadFactory::invoke(vm, c.get());  // Call the non-member function
        }

        return true;
    }

    bool save(assist::gl::GLContext * glc, AstElement * elmt) {
        auto currElem = elmt->as<AstInternalDataElement>();
        if (! currElem) return false;

        for (auto p : glc->getParams()) {
            auto attr = AstAttribute::create(p->getName());
            attr->setValue(p->getValueString());
            currElem->addAttribute(attr);
            attr->bind(p);
        }

        for (auto c : glc->getChilds()) {
            gl::BaseVisualModel * vm = c;

            auto child = AstInternalDataElement::create(vm->getClassName());
            currElem->addChild(child);
            AstSaveFactory::invoke(vm, child.get());  // Call the non-member function

            // if (std::dynamic_pointer_cast<core::BaseDataNode>(*it)) {
            //     AstElement * _elem = currElem->createChild("DataNode");
            //     _elem->setAttribute("className", (*it)->getClassName());

            //     _elem->setAttribute("name", (*it)->getName());
            //     if (! std::string((*it)->getTemplateName()).empty()) _elem->setAttribute("template", (*it)->getTemplateName());

            //     AstSaveFactory::invoke(vm, _elem);  // Call the non-member function
            // } else {
            //     AstElement * _elem = currElem->createChild((*it)->getClassName());
            //     _elem->setAttribute("name", (*it)->getName());
            //     if (! std::string((*it)->getTemplateName()).empty()) _elem->setAttribute("template", (*it)->getTemplateName());

            //     AstSaveFactory::invoke(vm, _elem);  // Call the non-member function
            // }
        }

        // currElem->insertEndChild(internalData);

        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstLoadFactory::add<gl::GLContext>(&load);
        AstSaveFactory::add<gl::GLContext>(&save);
    }

}

}

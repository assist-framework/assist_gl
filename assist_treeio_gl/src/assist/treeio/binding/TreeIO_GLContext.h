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
#include <assist/treeio/TreeIOFactory.h>
#include <assist/gl/GLContext.h>

namespace assist::treeio {

namespace TreeIO_GLContext {
    // Forward declaration of the TreeIO functions for BaseVisualModel
    // void loadFromTreeIO(BaseVisualModel* vm, core::helper::TreeElement::SPtr elem);
    // void saveToTreeIO(BaseVisualModel* vm, core::helper::TreeElement::SPtr elem);

    bool load(assist::gl::GLContext * glc, TreeElement * loadedInternalData) {
        for (auto attr : loadedInternalData->attributes()) {
            glc->setParam(attr->Value(), attr->get());
        }

        for (auto c : loadedInternalData->childs()) {
            if (! c->Attribute("name")) {
                std::cerr << "Cannot load a visual model without name" << std::endl;
                continue;
            }

            std::string name = c->Attribute("name")->get();
            // c->delAttribute("name");
            c->bind(glc);

            auto vm = glc->getChild(c->Value(),name);
            if (vm == NULL) {
                std::cerr << "Cannot find visual model with className " << c->Value() << " and name " << name << std::endl;
                continue;
            }

            TreeIOLoadFactory::invoke(vm, c);  // Call the non-member function
        }

        return true;
    }

    bool save(assist::gl::GLContext * glc, TreeElement * currElem) {
        // TreeElement::SPtr internalData = TreeElement::create(glc->getClassName());

        for (auto p : glc->getParams())
            currElem->writeAttribute(p->getName(), p->getValueString());

        for (auto c : glc->getChilds()) {
            gl::BaseVisualModel * vm = c;
            auto child = currElem->addChild(vm->getClassName());
            TreeIOSaveFactory::invoke(vm, child);  // Call the non-member function

            // if (std::dynamic_pointer_cast<core::BaseDataNode>(*it)) {
            //     TreeElement * _elem = currElem->createChild("DataNode");
            //     _elem->setAttribute("className", (*it)->getClassName());

            //     _elem->setAttribute("name", (*it)->getName());
            //     if (! std::string((*it)->getTemplateName()).empty()) _elem->setAttribute("template", (*it)->getTemplateName());

            //     TreeIOSaveFactory::invoke(vm, _elem);  // Call the non-member function
            // } else {
            //     TreeElement * _elem = currElem->createChild((*it)->getClassName());
            //     _elem->setAttribute("name", (*it)->getName());
            //     if (! std::string((*it)->getTemplateName()).empty()) _elem->setAttribute("template", (*it)->getTemplateName());

            //     TreeIOSaveFactory::invoke(vm, _elem);  // Call the non-member function
            // }
        }

        // currElem->insertEndChild(internalData);

        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        TreeIOLoadFactory::add<gl::GLContext>(&load);
        TreeIOSaveFactory::add<gl::GLContext>(&save);
    }

}

}

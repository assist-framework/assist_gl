#pragma once

#include <assist/gl/visual/VisualModel.h>
#include <assist/treeio/TreeIOFactory.h>
#include <assist/treeio/binding/TreeIO_Container.h>

namespace assist::treeio {

namespace TreeIO_BaseVisualModel {

    bool save(assist::gl::BaseVisualModel * bvm, TreeElement * currElem) {
        currElem->writeAttribute("name",bvm->getName());
        TreeIO_ParamsContainer::save(bvm,currElem);


        for (auto vm : bvm->getChilds()) {
            auto child = currElem->addChild(vm->getClassName());
            TreeIOSaveFactory::invoke(vm, child);  // Call the non-member function
        }

        return true;
    }

    bool load(assist::gl::BaseVisualModel * bvm, TreeElement * currElem) {
        TreeIO_ParamsContainer::load(bvm,currElem);

        for (auto c : currElem->childs()) {
            if (! c->Attribute("name")) {
                std::cerr << "Cannot load a visual model without name" << std::endl;
                continue;
            }

            std::string name = c->Attribute("name")->get();
            // c->delAttribute("name");
            c->bind(bvm);

            auto vm = bvm->getChild(c->Value(),name);
            if (vm == NULL) {
                std::cerr << "Cannot find visual model with className " << c->Value() << " and name " << name << std::endl;
                continue;
            }

            TreeIOLoadFactory::invoke(vm, c);  // Call the non-member function
        }

        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        TreeIOSaveFactory::add<gl::BaseVisualModel>(&save);
        TreeIOLoadFactory::add<gl::BaseVisualModel>(&load);
    }


}

} 

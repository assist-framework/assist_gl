#pragma once

#include <assist/gl/visual/VisualModel.h>
#include <assist/xml/XMLFactory.h>
#include <assist/xml/XML_Container.h>

namespace assist::xml {


namespace XML_BaseVisualModel {

    bool save(assist::gl::BaseVisualModel * bvm, TreeElement * currXmlElem) {
        currXmlElem->writeAttribute("name",bvm->getName());
        XML_ParamsContainer::save(bvm,currXmlElem);


        for (auto it=bvm->getChilds().cbegin();it!=bvm->getChilds().cend();it++) {
            gl::BaseVisualModel * vm = *it;
            auto child = currXmlElem->addChild(vm->getClassName());
            xml::XMLSaveFactory::invoke(vm, child);  // Call the non-member function
        }

        return true;
    }

    bool load(assist::gl::BaseVisualModel * bvm, TreeElement * currXmlElem) {
        XML_ParamsContainer::load(bvm,currXmlElem);

        for (auto c : currXmlElem->childs()) {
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

            xml::XMLLoadFactory::invoke(vm, c);  // Call the non-member function
        }

        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        xml::XMLSaveFactory::add<gl::BaseVisualModel>(&save);
        xml::XMLLoadFactory::add<gl::BaseVisualModel>(&load);
    }


}

} 

#pragma once

#include <assist/gl/visual/VisualModel.h>
#include <assist/xml/XMLFactory.h>
#include <assist/xml/core/Container.h>

namespace assist::xml {


namespace XML_BaseVisualModel {

    bool save(assist::gl::BaseVisualModel * bvm, TreeElement * currXmlElem) {
        currXmlElem->setAttribute("name",bvm->getName());
        XML_ParamsContainer::save(bvm,currXmlElem);


        for (auto it=bvm->getChilds().cbegin();it!=bvm->getChilds().cend();it++) {
            gl::BaseVisualModel * vm = *it;
            auto child = currXmlElem->createChild(vm->getClassName());
            xml::XMLSaveFactory::invoke(vm, child);  // Call the non-member function
        }

        return true;
    }

    bool load(assist::gl::BaseVisualModel * bvm, TreeElement * currXmlElem) {
        XML_ParamsContainer::load(bvm,currXmlElem);

        for (auto it=currXmlElem->childs().cbegin();it!=currXmlElem->childs().cend();it++) {
            if (! (*it)->Attribute("name")) {
                std::cerr << "Cannot load a visual model without name" << std::endl;
                continue;
            }

            std::string name = (*it)->Attribute("name")->get();
            (*it)->delAttribute("name");
            auto vm = bvm->getChild((*it)->Value(),name);
            if (vm == NULL) {
                std::cerr << "Cannot find visual model with className " << (*it)->Value() << " and name " << name << std::endl;
                continue;
            }

            xml::XMLLoadFactory::invoke(vm, *it);  // Call the non-member function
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

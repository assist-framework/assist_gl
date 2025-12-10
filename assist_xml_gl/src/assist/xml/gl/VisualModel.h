#pragma once

#include <assist/gl/visual/VisualModel.h>
#include <assist/xml/XMLFactory.h>
#include <assist/xml/core/Container.h>

namespace assist::xml {


namespace XML_BaseVisualModel {

    bool save(assist::gl::BaseVisualModel * bvm, TreeElement * currXmlElem) {
        XML_ParamsContainer::save(bvm,currXmlElem);

        for (auto it=bvm->getChilds().cbegin();it!=bvm->getChilds().cend();it++) {
            gl::BaseVisualModel * vm = *it;
            auto child = currXmlElem->createChild(vm->getClassName());
            xml::XMLSaveFactory::invoke(vm, child);  // Call the non-member function
        }

        return true;
    }

    bool load(assist::gl::BaseVisualModel * bvm, TreeElement * currXmlElem) {
        return XML_ParamsContainer::load(bvm,currXmlElem);
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        xml::XMLSaveFactory::add<gl::BaseVisualModel>(&save);
        xml::XMLLoadFactory::add<gl::BaseVisualModel>(&load);
    }


}

} 

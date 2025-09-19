#pragma once

#include <assist/gl/visual/VisualModel.h>
#include <assist/xml/XMLFactory.h>

namespace assist::xml {

bool save(assist::gl::BaseVisualModel * bvm, TreeElement::SPtr currXmlElem) {
    for (auto itdp = bvm->getParams().cbegin(); itdp != bvm->getParams().cend(); itdp++)
        currXmlElem->setAttribute((*itdp)->getName(), (*itdp)->getValueString());

    return true;
}

bool load(assist::gl::BaseVisualModel * /*bvm*/, TreeElement::SPtr /*currXmlElem*/) {
    // // for each attribute in xmlElem, find corresponding parameter and set its value
    //     // for (auto& attr : xmlElem->attributes()) {
    //     //     // find parameter with matching name and update it
    //     //     for (auto param : model->getParams()) {
    //     //         if (param->getName() == attr.first) {
    //     //             param->setValueFromString(attr.second);
    //     //             break;
    //     //         }
    //     //     }
    //     // }

    return true;
}

} 

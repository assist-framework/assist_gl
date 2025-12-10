#pragma once

#include <GL/glew.h>
#include <GL/gl.h>
#include <GL/glu.h>

#include <assist/core/type/Vec.h>
#include <assist/gl/visual/VisualFactory.h>
#include <assist/core/Context.h>
#include <assist/gl/camera/BaseCamera.h>
#include <assist/gl/camera/CameraFactory.h>
#include <assist/gl/interaction/BaseInteraction.h>
#include <assist/gl/interaction/InteractionFactory.h>
#include <assist/xml/XMLFactory.h>
#include <assist/gl/GLContext.h>


namespace assist::xml {


namespace XML_GLContext {
    // Forward declaration of the XML functions for BaseVisualModel
    // void loadFromXml(BaseVisualModel* vm, core::helper::TreeElement::SPtr elem);
    // void saveToXml(BaseVisualModel* vm, core::helper::TreeElement::SPtr elem);

    bool load(assist::gl::GLContext * glc, TreeElement * loadedInternalData) {
        for (auto it=loadedInternalData->attributes().cbegin(); it!=loadedInternalData->attributes().cend(); it++) {
            glc->setParam(it->first, it->second);
        }

        for (auto it=loadedInternalData->childs().cbegin();it!=loadedInternalData->childs().cend();it++) {
            if (! (*it)->Attribute("name")) {
                std::cerr << "Cannot load a visual model without id" << std::endl;
                continue;
            }

            std::string id = (*it)->Attribute("name");
            auto node = core::Context::getRootContext()->getNode(id);
            if (node == NULL) {
                std::cerr << "Cannot create visual model with id " << id << std::endl;
                continue;
            }

            gl::BaseVisualModel * vm = gl::get_gl(node,glc);
            if (vm == NULL) {
                std::cerr << "Cannot create visual for type " << node->getClassName() << std::endl;
                continue;
            }

            xml::XMLLoadFactory::invoke(vm, *it);  // Call the non-member function
        }

        return true;
    }

    bool save(assist::gl::GLContext * glc, TreeElement * currXmlElem) {
        // TreeElement::SPtr internalDataXml = TreeElement::create(glc->getClassName());

        for (auto itdp = glc->getParams().cbegin(); itdp != glc->getParams().cend(); itdp++)
            currXmlElem->setAttribute((*itdp)->getName(), (*itdp)->getValueString());

        for (auto it=core::Context::getRootContext()->getNodes().cbegin();it!=core::Context::getRootContext()->getNodes().cend();it++) {
            gl::BaseVisualModel * vm = gl::get_gl(*it,glc);
            if (vm == NULL) continue;

            auto child = currXmlElem->createChild(vm->getClassName());
            xml::XMLSaveFactory::invoke(vm, child);  // Call the non-member function

            // if (std::dynamic_pointer_cast<core::BaseDataNode>(*it)) {
            //     TreeElement * _elem = currXmlElem->createChild("DataNode");
            //     _elem->setAttribute("className", (*it)->getClassName());

            //     _elem->setAttribute("name", (*it)->getName());
            //     if (! std::string((*it)->getTemplateName()).empty()) _elem->setAttribute("template", (*it)->getTemplateName());

            //     xml::XMLSaveFactory::invoke(vm, _elem);  // Call the non-member function
            // } else {
            //     TreeElement * _elem = currXmlElem->createChild((*it)->getClassName());
            //     _elem->setAttribute("name", (*it)->getName());
            //     if (! std::string((*it)->getTemplateName()).empty()) _elem->setAttribute("template", (*it)->getTemplateName());

            //     xml::XMLSaveFactory::invoke(vm, _elem);  // Call the non-member function
            // }
        }

        // currXmlElem->insertEndChild(internalDataXml);

        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        xml::XMLLoadFactory::add<gl::GLContext>(&load);
        xml::XMLSaveFactory::add<gl::GLContext>(&save);
    }

}

}

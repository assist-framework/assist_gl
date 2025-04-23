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


namespace assist::gl {

class GLContext : public core::InternalDataContainer::InternalData {
    friend class BaseCamera;
    friend class BaseInteraction;
    friend class GLContextUpdate;
public:

    GLContext()
    {}

    typedef std::shared_ptr<GLContext> SPtr;

    static GLContext::SPtr getGlContext() {
        return core::Context::getRootContext()->internalData().get_or_create<GLContext>();
    }

    static const std::vector<BaseVisualModel::WPtr> & getVisualModelFromContext() {
        return getGlContext()->m_models;
    }

    void clear() {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glClearDepth(1.0);
//        glEnableClientState(GL_VERTEX_ARRAY);
    }

    void draw(DisplayFlag * flag) {
        for(auto it = m_models.cbegin(); it!=m_models.cend(); ++it) {
            BaseVisualModel::SPtr model = (*it).lock();
            if (! model) continue;
            if (! model->d_show.getValue()) continue;

            model->preDraw(flag);
        }

        for(auto it = m_models.cbegin(); it!=m_models.cend(); ++it) {
            BaseVisualModel::SPtr model = (*it).lock();
            if (! model) continue;
            if (! model->d_show.getValue()) continue;

//            activateGlOptions();
            model->draw(flag);
        }

        for(auto it = m_models.cbegin(); it!=m_models.cend(); ++it) {
            BaseVisualModel::SPtr model = (*it).lock();
            if (! model) continue;
            if (! model->d_show.getValue()) continue;

//            activateGlOptions();
            model->drawTransparent(flag);
        }

        for(auto it = m_models.cbegin(); it!=m_models.cend(); ++it) {
            BaseVisualModel::SPtr model = (*it).lock();
            if (! model) continue;
            if (! model->d_show.getValue()) continue;

//            activateGlOptions();
            model->postDraw(flag);
        }
    }

    double getSimulationSize() const { return m_simulation_bbox.norm(); }

    inline assist::gl::BoundingBox & getBBox() { return m_simulation_bbox; }

    const std::set<BaseCamera*> & getAvailCamera() { return m_avail_camera; }

    const std::set<BaseInteraction*> & getAvailInteraction() { return m_avail_interaction; }

    // void loadFromXml(core::helper::TreeElement::SPtr loadedInternalData) override {
    //     for (auto it=loadedInternalData->attributes().cbegin(); it!=loadedInternalData->attributes().cend(); it++) {
    //         this->setAttribute(it->first, it->second);
    //     }

    //     for (auto it=loadedInternalData->childs().cbegin();it!=loadedInternalData->childs().cend();it++) {
    //         if (! (*it)->Attribute("name")) {
    //             std::cerr << "Cannot load a visual model without id" << std::endl;
    //             continue;
    //         }

    //         std::string id = (*it)->Attribute("name");
    //         auto node = core::Context::getRootContext()->getNode(id).lock();
    //         if (node == NULL) {
    //             std::cerr << "Cannot create visual model with id " << id << std::endl;
    //             continue;
    //         }

    //         BaseVisualModel::SPtr vm = VisualFactory::create(node);
    //         if (vm == NULL) {
    //             std::cerr << "Cannot create visual for type " << node->getClassName() << std::endl;
    //             continue;
    //         }

    //         vm->loadFromXml(*it);

    //         node->internalData().set<BaseVisualModel>(vm);
    //     }
    // }

    // void saveToXml(core::helper::TreeElement::SPtr currXmlElem) override {
    //     core::helper::TreeElement::SPtr internalDataXml = core::helper::TreeElement::create(this->getClassName());

    //     for (auto itdp = this->getParams().cbegin(); itdp != this->getParams().cend(); itdp++)
    //         internalDataXml->setAttribute((*itdp)->getName(), (*itdp)->getValueString());

    //     for (auto it=core::Context::getRootContext()->getNodes().cbegin();it!=core::Context::getRootContext()->getNodes().cend();it++) {
    //         auto vm = (*it)->internalData().get<BaseVisualModel>();
    //         if (vm == NULL) continue;

    //         core::helper::TreeElement::SPtr _elem;

    //         if (std::dynamic_pointer_cast<core::BaseDataNode>(*it)) {
    //             _elem = core::helper::TreeElement::create("DataNode");
    //             _elem->setAttribute("className", (*it)->getClassName());
    //         } else {
    //             _elem = core::helper::TreeElement::create((*it)->getClassName());
    //         }

    //         _elem->setAttribute("name", (*it)->getName());
    //         if (!(*it)->getTemplateName().empty()) _elem->setAttribute("template", (*it)->getTemplateName());

    //         vm->saveToXml(_elem);

    //         internalDataXml->insertEndChild(_elem);
    //     }

    //     currXmlElem->insertEndChild(internalDataXml);
    // }

private:
    std::vector<BaseVisualModel::WPtr> m_models;
    std::set<BaseCamera*> m_avail_camera;
    std::set<BaseInteraction*> m_avail_interaction;

    assist::gl::BoundingBox m_simulation_bbox;


};

}


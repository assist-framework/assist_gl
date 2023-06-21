#pragma once

#include <GL/glew.h>
#include <GL/gl.h>
#include <GL/glu.h>

#include <assist/core/type/Vec.h>
#include <assist/gl/visual/VisualFactory.h>
#include <assist/core/Context.h>
#include <assist/gl/camera/BaseCamera.h>
#include <assist/gl/camera/CameraFactory.h>

namespace assist::gl {

class GLContext : public core::InternalDataContainer::InternalData {
public:

    GLContext(assist::core::Context * m_context)
    : m_context(m_context) {}


    const std::set<BaseVisualModel*> & getVisualModelFromContext() {
        return m_models;
    }

    void update() {
        m_models.clear();
        for(auto it = m_context->getData().begin(); it!=m_context->getData().end(); ++it) {
            if(BaseVisualModel* visuModelCont = (*it)->internalData().get<BaseVisualModel>()) {
                m_models.insert(visuModelCont);
            } else if (BaseVisualModel* visuModel = assist::gl::VisualFactory::getFactory()->create(*it) ) {
                (*it)->internalData().set<BaseVisualModel>(visuModel);
                m_models.insert(visuModel);
            }
        }

        for(auto it_task = m_context->getTasks().begin(); it_task!=m_context->getTasks().end(); ++it_task) {
            //Shouldn't we try to draw tasks as well ?
            if(BaseVisualModel* visuModelCont = (*it_task)->internalData().get<BaseVisualModel>()) {
                m_models.insert(visuModelCont);
            } else if (BaseVisualModel* visuModel = assist::gl::VisualFactory::getFactory()->create(*it_task)) {
                m_models.insert(visuModel);
            }

            for (auto it=(*it_task)->getOutputData().cbegin();it!=(*it_task)->getOutputData().cend();it++) {
                if(BaseVisualModel* visuModelCont = (*it)->internalData().get<BaseVisualModel>()) {
                    m_models.insert(visuModelCont);
                } else if (BaseVisualModel* visuModel = assist::gl::VisualFactory::getFactory()->create(*it) ) {
                    (*it)->internalData().set<BaseVisualModel>(visuModel);
                    m_models.insert(visuModel);
                }
            }
        }
    }

private:
    assist::core::Context * m_context;
    std::set<BaseVisualModel*> m_models;
};

}


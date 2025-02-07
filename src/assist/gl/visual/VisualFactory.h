#pragma once

#include <assist/gl/visual/VisualModel.h>
//#include <assist/core/data/Data.h>
#include <assist/core/ObjectFactory.h>
#include <assist/core/model/nodes/TaskNode.h>

namespace assist::gl {

class VisualFactory {
public:

    class BaseCreator {
    public:
        typedef std::shared_ptr<BaseCreator> SPtr;

        virtual bool canCreate(core::BaseNode::WPtr ) = 0;

        virtual BaseVisualModel::SPtr create(core::BaseNode::WPtr ) = 0;
    };

    template<class OBJECT,class VISUAL_OBJECT>
    class Creator : public BaseCreator {
    public:

        bool canCreate(core::BaseNode::WPtr d) override {
            auto node = d.lock();
            if (!node) return false;

            return node->canCast(typeid(OBJECT));
        }

        BaseVisualModel::SPtr create(core::BaseNode::WPtr t) override {
            auto node = t.lock();
            if (!node) return NULL;

            OBJECT * obj = core::helper::AbiCast::abi_dynamic_cast<OBJECT>(node->toBase(),typeid(assist::core::Base));
            if (!obj) return NULL;

            VISUAL_OBJECT * res = new VISUAL_OBJECT();
            res->m_node = t;
            res->m_object = obj;

            res->init();

            return BaseVisualModel::SPtr(res);
        }
    };

    static VisualFactory * getFactory();

    class RegisterClass {
    public:

        template<class OBJECT,class VISUAL_OBJECT>
        static RegisterClass add_gl() {
            getFactory()->m_creators.push_back(BaseCreator::SPtr(new Creator<OBJECT,VISUAL_OBJECT>()));
            return RegisterClass();
        }

        operator int() { return 0; }
    };

    static BaseVisualModel::SPtr create(core::BaseNode::WPtr d) {
        for (unsigned i=0;i<getFactory()->m_creators.size();i++) {
            if (getFactory()->m_creators[i]->canCreate(d)) {
                return getFactory()->m_creators[i]->create(d);
            }
        }

        return NULL;
    }

private:
    std::vector<BaseCreator::SPtr> m_creators;

    VisualFactory() {}
};

}

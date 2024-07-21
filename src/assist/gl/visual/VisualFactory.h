#pragma once

#include <assist/gl/visual/VisualModel.h>
//#include <assist/core/data/Data.h>
#include <assist/core/ObjectFactory.h>
#include <assist/core/model/TaskNode.h>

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

        Creator()
        : m_cast(core::helper::CanCast::create(typeid(OBJECT))) {}

        bool canCreate(core::BaseNode::WPtr d) override {
            auto task = d.lock();
            if (!task) return false;

            return m_cast->canCast(task->getTypeInfo());
        }

        BaseVisualModel::SPtr create(core::BaseNode::WPtr t) override {
            auto task = t.lock();
            if (!task) return NULL;

            OBJECT * obj = dynamic_cast<OBJECT*>(task.get());
            //m_cast->doCast(task->getTypeInfo(),(void**) &obj,task.get());
            if (!obj) return NULL;

            VISUAL_OBJECT * res = new VISUAL_OBJECT();
            res->initObject(t,obj);
            res->init();
            return BaseVisualModel::SPtr(res);
        }

    private:
        core::helper::CanCast::UPtr m_cast;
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

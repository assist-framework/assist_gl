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

        virtual bool canCreate(core::TaskNode *) = 0;

        virtual BaseVisualModel * create(core::TaskNode * ) = 0;
    };

    template<class OBJECT,class VISUAL_OBJECT>
    class Creator : public BaseCreator {
    public:

        bool canCreate(core::TaskNode * d) override {
            core::CanCast::UPtr cast = core::CanCast::create(d->getTypeInfo());
            return cast->canCast(typeid(OBJECT));
        }

        BaseVisualModel* create(core::TaskNode * d) override {
            VISUAL_OBJECT * res = new VISUAL_OBJECT();
            res->setObject(dynamic_cast<OBJECT *>(d));
            res->setName(d->getName());
            return res;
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

    static BaseVisualModel * create(core::TaskNode * d) {
        for (unsigned i=0;i<getFactory()->m_creators.size();i++) {
            if (getFactory()->m_creators[i]->canCreate(d))
                return getFactory()->m_creators[i]->create(d);
        }

        return NULL;
    }

private:
    std::vector<BaseCreator::SPtr> m_creators;

    VisualFactory() {}
};

}

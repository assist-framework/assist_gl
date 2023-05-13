#pragma once

#include <assist/gl/visual/VisualModel.h>
//#include <assist/core/data/Data.h>
#include <assist/core/ObjectFactory.h>

namespace assist::gl {

class VisualFactory {
public:

    class Creator {
    public:

        typedef std::function<bool(core::InternalDataOwner * )> CAST_FUNCT;
        typedef std::function<BaseVisualModel *(core::InternalDataOwner * )> CREATE_FUNCT;

        Creator(CAST_FUNCT ca,CREATE_FUNCT cr)
        : cast(ca)
        , create(cr) {}

        CAST_FUNCT cast;
        CREATE_FUNCT create;
    };

    static VisualFactory * getFactory();

    class RegisterClass {
    public:
        template<class OBJECT>
        static bool canCreate(core::InternalDataOwner * obj) {
            return typeid(OBJECT) == obj->getTypeInfo();
        }

        template<class VISUAL_OBJECT>
        static BaseVisualModel* create(core::InternalDataOwner * obj) {
            return new VISUAL_OBJECT(obj);
        }

        template<class OBJECT,class VISUAL_OBJECT>
        static RegisterClass add() {
            getFactory()->m_creators.push_back(Creator(std::bind(&RegisterClass::canCreate<OBJECT>,std::placeholders::_1),
                                                       std::bind(&RegisterClass::create<VISUAL_OBJECT>,std::placeholders::_1)));
            return RegisterClass();
        }

        operator int() { return 0; }
    };

    static BaseVisualModel * create(core::InternalDataOwner * obj) {
        if (dynamic_cast<BaseVisualModel*>(obj)) //if the obect is already a visual model
            return new VisualModelContainer(dynamic_cast<BaseVisualModel*>(obj));

        for (unsigned i=0;i<getFactory()->m_creators.size();i++) {
            if (getFactory()->m_creators[i].cast(obj))
                return getFactory()->m_creators[i].create(obj);
        }

        return NULL;
    }

private:
    std::vector<Creator> m_creators;

    VisualFactory() {}
};

}

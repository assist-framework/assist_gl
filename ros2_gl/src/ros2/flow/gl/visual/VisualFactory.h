#pragma once

#include <ros2/flow/gl/visual/VisualModel.h>
//#include <ros2/flow/data/Data.h>
#include <ros2/flow/ObjectFactory.h>

namespace ros2::flow::gl {

class VisualFactory {
public:

    class Creator {
    public:

        typedef std::function<bool(BaseDataContainer * )> CAST_FUNCT;
        typedef std::function<BaseVisualModel *(BaseDataContainer * )> CREATE_FUNCT;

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
        static bool canCreate(BaseDataContainer * obj) {
            return utils::canCast<OBJECT>(obj->getTypeInfo());
        }

        template<class VISUAL_OBJECT>
        static BaseVisualModel* create(BaseDataContainer * obj) {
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

    static BaseVisualModel * create(BaseDataContainer * obj) {
        if (utils::canCast<BaseVisualModel*>(obj->getTypeInfo())) return new VisualModelContainer(reinterpret_cast<BaseVisualModel*>(obj->getValueVoid()));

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

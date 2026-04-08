#pragma once

#include <assist/gl/visual/VisualModel.h>
#include <assist/core/ObjectFactory.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/factory/TreeFactory.h>
#include <assist/core/model/nodes/BaseNode.h>

namespace assist::gl {

struct OpenglFactoryTag {

    static BaseVisualModel* defaultHandler(void * /*data*/, const std::type_info & /*runtime_type*/) {
        return NULL;
    }


    // Factory pour le SAVE de n’importe quel type T
    class Factory : public assist::core::TreeFactory<
        OpenglFactoryTag,    // Tag unique
        BaseVisualModel*           // RETURN
    > {
    public:

        class RegisterGL {
        public:

            RegisterGL() {}

            template<class INTERNAL_OBJECT,class WIDGET>
            static BaseVisualModel* create_gl(INTERNAL_OBJECT * d) {
                auto w = new WIDGET(d);
                return w;
            }

            template<class WIDGET>
            RegisterGL add() {
                typedef typename WIDGET::INTERNAL_OBJECT INTERNAL_OBJECT;
                Factory::add<INTERNAL_OBJECT>(&create_gl<INTERNAL_OBJECT,WIDGET>);
                return RegisterGL();
            }

            operator int() { return 0; }
        };
    };
};

using OpenglFactory = OpenglFactoryTag::Factory;

inline BaseVisualModel * to_gl(core::InternalDataOwner * d) {
   auto w = d->internalData().template get<BaseVisualModel>();
   if (w!=NULL) return w.get();

   auto widget = OpenglFactory::invoke(d);
   if (widget == NULL) return NULL;

   BaseVisualModel::SPtr sptr(widget);
   d->internalData().set<BaseVisualModel>(sptr);

   return sptr.get();
}

template<class T>
inline BaseVisualModel * to_gl(std::shared_ptr<T> d) { return get_gl(d.get()); }



}
